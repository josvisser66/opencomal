/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* OpenComal -> OCB1 bytecode compiler */

#include "pdcglob.h"
#include "pdcexec.h"
#include "pdcprog.h"
#include "pdclist.h"
#include "pdclexs.h"
#include "pdcmisc.h"
#include "pdcenv.h"
#include "pdcid.h"
#include "pdcsym.h"
#include "pdcstr.h"
#include "pdcexp.h"
#include "pdcval.h"
#include "pdcbyte.h"
#include "pdcmod.h"
#include "pdcseg.h"
#include "pdcsqash.h"
#include "pdcext.h"
#include "pdcscan.h"

#include <errno.h>
#include <limits.h>
#include <math.h>
#ifndef OS_MSDOS
#include <unistd.h>
#endif

#ifdef HAS_ROUND
extern double round(double x);
#define BC_ROUND round
#else
#define BC_ROUND my_round
#endif

PUBLIC struct bc_run_stats *bytecode_stats;

#define BC_NONE_IDX        0xFFFFFFFFUL

/* OCB1 section kinds */
#define BC_SEC_STRINGS     1
#define BC_SEC_IDS         2
#define BC_SEC_CONST       3
#define BC_SEC_PARAMS      4
#define BC_SEC_ROUTINES    5
#define BC_SEC_CODE        6
#define BC_SEC_DATA        7
#define BC_SEC_LINEMAP     9
#define BC_SEC_SRCLINES    10

/* OCB1 opcodes */
#define BC_OP_NOP          0x00
#define BC_OP_LINE         0x01
#define BC_OP_HALT         0x02
#define BC_OP_JMP          0x03
#define BC_OP_JMP_T        0x04
#define BC_OP_JMP_F        0x05
#define BC_OP_PUSH_CONST   0x10
#define BC_OP_PUSH_RCONST  0x11
#define BC_OP_POP          0x12
#define BC_OP_DUP          0x13
#define BC_OP_LOAD_SYM     0x20
#define BC_OP_STORE_SYM    0x21
#define BC_OP_LOAD_ELEM    0x22
#define BC_OP_STORE_ELEM   0x23
#define BC_OP_ADD          0x30
#define BC_OP_SUB          0x31
#define BC_OP_MUL          0x32
#define BC_OP_DIV          0x33
#define BC_OP_MOD          0x34
#define BC_OP_NEG          0x35
#define BC_OP_UNARY_FUNC   0x36
#define BC_OP_EQ           0x37
#define BC_OP_NE           0x38
#define BC_OP_LT           0x39
#define BC_OP_LE           0x3A
#define BC_OP_GT           0x3B
#define BC_OP_GE           0x3C
#define BC_OP_NOT          0x3D
#define BC_OP_AND          0x3E
#define BC_OP_OR           0x3F
#define BC_OP_EOR          0x40
#define BC_OP_POW          0x41
#define BC_OP_IN           0x42
#define BC_OP_IDIV         0x43
#define BC_OP_RND          0x44
#define BC_OP_GETS         0x45
#define BC_OP_SUBSTR       0x46
#define BC_OP_STORE_SUBSTR 0x47
#define BC_OP_RUN          0x48
#define BC_OP_PRINT        0x50
#define BC_OP_SYS_STAT     0x51
#define BC_OP_DIM          0x52
#define BC_OP_OPEN         0x53
#define BC_OP_CLOSE        0x54
#define BC_OP_SELECT_IN    0x55
#define BC_OP_SELECT_OUT   0x56
#define BC_OP_INPUT        0x57
#define BC_OP_READ         0x58
#define BC_OP_WRITE        0x59
#define BC_OP_USING        0x5A
#define BC_OP_RESTORE      0x5B
#define BC_OP_PAGE         0x5C
#define BC_OP_COPY         0x5D
#define BC_OP_CURSOR       0x5E
#define BC_OP_SYS_FILE     0x5F
#define BC_OP_TRACE        0x60
#define BC_OP_STOP         0x75
#define BC_OP_TRAP_ENTER   0x76
#define BC_OP_TRAP_ARM     0x77
#define BC_OP_TRAP_DISARM  0x78
#define BC_OP_TRAP_END     0x79
#define BC_OP_RETRY        0x7A
#define BC_OP_LINK         0x7B
#define BC_OP_IMPORT       0x7D
#define BC_OP_SYS_VALUE    0x7E
#define BC_OP_CALL         0x80
#define BC_OP_RET          0x81
#define BC_OP_RET_VALUE    0x82
#define BC_OP_ASSERT       0x83
#define BC_OP_FOR_LIMIT    0x84
#define BC_OP_FOR_STEP     0x85
#define BC_OP_LOAD_TEMP    0x86
#define BC_OP_TRAP_ESC     0x87
#define BC_OP_CHECK_RUN    0x88
#define BC_OP_ENV_CHANGED  0x89
#define BC_OP_END          0x8A
#define BC_OP_FOR_VAR      0x8B
#define BC_OP_RESOLVE      0x8C
#define BC_OP_ARG          0x8D
#define BC_OP_ARG_END      0x8E
#define BC_OP_DATA_VALUE   0x8F
#define BC_OP_DATA_NEXT    0x90
#define BC_OP_CHECK_OPEN   0x91
#define BC_OP_FILE_BEGIN   0x92
#define BC_OP_POSITION     0x93
#define BC_OP_INPUT_BEGIN  0x94
#define BC_OP_IO_END       0x95
#define BC_OP_FORMAT       0x96
#define BC_OP_SHORT        0x97

/* RESOLVE flags distinguish whole-array syntax from a bare identifier. */
#define BC_WHOLE_ARRAY     4
#define BC_ARG_STRING      1
#define BC_ARG_LVALUE      2
#define BC_ARG_SLICE       4
#define BC_FILE_SLICE      8

#define BC_MAIN            0
#define BC_PROC            1
#define BC_FUNC            2
#define BC_MODULE          3
#define BC_STATIC_LINK     1
#define BC_DYNAMIC_LINK    2
#define BC_ROUTINE_SIZE    44UL

#define BC_CONST_INT       1
#define BC_CONST_FLOAT     2
#define BC_CONST_STRING    3

#define BC_HEADER_SIZE     48UL
#define BC_SECTION_SIZE    32UL
#define BC_INSTR_SIZE      16UL
#define BC_CLIST_DETAIL_SIZE 256U

struct bc_buf {
    unsigned char *data;
    unsigned long size;
    unsigned long cap;
};

struct bc_line {
    struct comal_line *line;
    unsigned long lineno;
    int cmd;
    unsigned long lineptr_idx;
    unsigned long src_str_idx;
    unsigned long routine_idx;  /* zero for non-declarations */
    char *text;
};

struct bc_section {
    unsigned long kind;
    unsigned long flags;
    unsigned long align;
    unsigned long offset;
    struct bc_buf buf;
};

struct bc_instr {
    unsigned int opcode;
    unsigned int arity;
    unsigned int flags;
    unsigned long op0;
    unsigned long op1;
    unsigned long op2;
};

struct bc_const {
    unsigned char kind;
    unsigned long str_idx;
};

struct bc_iddef {
    struct id_rec *id;
    unsigned long str_idx;
    unsigned char declared_type;
    unsigned char flags;
};

struct bc_loop_scope {
    unsigned long trap_depth;
    unsigned long *exit_jmps;
    unsigned long nr_exit_jmps;
    unsigned long cap_exit_jmps;
};

struct bc_routine {
    unsigned long id;
    unsigned int kind;
    unsigned int closed;
    unsigned long parent;
    unsigned long nr_temps;
    unsigned long first_param;
    unsigned long param_count;
    unsigned long start;
    unsigned long end;          /* exclusive */
    unsigned long decl_line;
    unsigned long exported, link;
    /* Decoded metadata owned by the code unit, never by the parser. */
    struct bc_unit *unit, *cached;
    struct comal_line decl;
};

enum bc_param_mode { BC_VALUE, BC_REF, BC_NAME, BC_PROC_PARAM, BC_FUNC_PARAM };

struct bc_param {
    unsigned long id;
    unsigned int mode;
    unsigned int array;
};

struct bc_routine_table {
    struct bc_routine *items;
    unsigned long count;
    struct bc_param *params;
    unsigned long nr_params;
};

struct bc_ctx {
    struct bc_routine_table routines;
    struct bc_line *lines;
    unsigned long nr_lines;
    struct bc_instr *code;
    unsigned long nr_code;
    unsigned long cap_code;
    char **strings;
    unsigned long nr_strings;
    unsigned long cap_strings;
    struct bc_const *consts;
    unsigned long nr_consts;
    unsigned long cap_consts;
    struct bc_iddef *ids;
    unsigned long nr_ids;
    unsigned long cap_ids;
    struct comal_line *declaration;
    struct bc_routine *current;
    int late_binding;
    unsigned long trap_depth;
    struct bc_loop_scope *loop_scopes;
    unsigned long nr_loop_scopes;
    unsigned long cap_loop_scopes;
    unsigned long *retry_arm_pcs;
    unsigned long nr_retry_scopes;
    unsigned long cap_retry_scopes;
};

struct bc_value {
    enum VAL_TYPE type;
    int owns_string;
    union {
        long i;
        double f;
        struct string *s;
        struct var_item *a;
    } v;
};

PRIVATE const char *bc_opcode_name(unsigned int opcode);

PUBLIC void bytecode_invalidate(struct comal_env *env) {
    /* Edits at the prompt invalidate CON. A running SYS obfuscate may
     * discard the saved bytes safely: the driver owns its decoded unit. */
    if (env && env->vm && env->running != RUNNING) {
        clean_runenv(env);
        env->running = CMDLOOP;
    }

    if (env && env->bytecode_data)
        free(env->bytecode_data);

    if (env) {
        env->bytecode_data = NULL;
        env->bytecode_size = 0;
    }
}

PRIVATE void bc_buf_init(struct bc_buf *buf) {
    buf->data = NULL;
    buf->size = 0;
    buf->cap = 0;
}

PRIVATE void bc_buf_free(struct bc_buf *buf) {
    if (buf->data)
        free(buf->data);

    bc_buf_init(buf);
}

PRIVATE void bc_buf_reserve(struct bc_buf *buf, unsigned long add) {
    unsigned long needed;
    unsigned long newcap;
    unsigned char *newdata;

    if (add > ULONG_MAX - buf->size)
        run_error(COMPILE_ERR, "Bytecode buffer overflow");

    needed = buf->size + add;

    if (needed <= buf->cap)
        return;

    newcap = buf->cap ? buf->cap : 128;

    while (newcap < needed) {
        if (newcap > ULONG_MAX / 2) {
            newcap = needed;
            break;
        }

        newcap *= 2;
    }

    newdata = (unsigned char *) realloc(buf->data, newcap);

    if (!newdata)
        run_error(COMPILE_ERR, "Out of memory while compiling bytecode");

    buf->data = newdata;
    buf->cap = newcap;
}

PRIVATE void bc_buf_put(struct bc_buf *buf, const void *data, unsigned long n) {
    bc_buf_reserve(buf, n);
    memcpy(buf->data + buf->size, data, n);
    buf->size += n;
}

PRIVATE void bc_buf_put_u8(struct bc_buf *buf, unsigned int value) {
    unsigned char b = (unsigned char) (value & 0xFF);
    bc_buf_put(buf, &b, 1);
}

PRIVATE void bc_buf_put_u16(struct bc_buf *buf, unsigned int value) {
    unsigned char b[2];

    b[0] = (unsigned char) (value & 0xFF);
    b[1] = (unsigned char) ((value >> 8) & 0xFF);
    bc_buf_put(buf, b, 2);
}

PRIVATE void bc_buf_put_u32(struct bc_buf *buf, unsigned long value) {
    unsigned char b[4];

    b[0] = (unsigned char) (value & 0xFF);
    b[1] = (unsigned char) ((value >> 8) & 0xFF);
    b[2] = (unsigned char) ((value >> 16) & 0xFF);
    b[3] = (unsigned char) ((value >> 24) & 0xFF);
    bc_buf_put(buf, b, 4);
}

PRIVATE void bc_buf_put_u64_u32(struct bc_buf *buf, unsigned long value) {
    bc_buf_put_u32(buf, value);
    bc_buf_put_u32(buf, 0);
}

PRIVATE unsigned long bc_u32_checked(unsigned long value, const char *what) {
    if (value > 0xFFFFFFFFUL)
        run_error(COMPILE_ERR, "Bytecode value out of range for %s", what);

    return value;
}

PRIVATE void bc_buf_put_u32_checked(struct bc_buf *buf, unsigned long value,
                                    const char *what) {
    bc_buf_put_u32(buf, bc_u32_checked(value, what));
}

PRIVATE unsigned long bc_align_up(unsigned long value, unsigned long align) {
    unsigned long rem;

    if (align <= 1)
        return value;

    rem = value % align;

    if (rem == 0)
        return value;

    if (value > ULONG_MAX - (align - rem))
        run_error(COMPILE_ERR, "Bytecode alignment overflow");

    return value + (align - rem);
}

PRIVATE void bc_section_init(struct bc_section *sec, unsigned long kind) {
    sec->kind = kind;
    sec->flags = 0;
    sec->align = 4;
    sec->offset = 0;
    bc_buf_init(&sec->buf);
}

PRIVATE void bc_section_free(struct bc_section *sec) {
    bc_buf_free(&sec->buf);
}

PRIVATE char *bc_strdup(const char *s) {
    unsigned long len = (unsigned long) strlen(s);
    char *copy = (char *) malloc(len + 1);

    if (!copy)
        run_error(COMPILE_ERR, "Out of memory while compiling bytecode");

    memcpy(copy, s, len + 1);
    return copy;
}

PRIVATE unsigned long bc_find_line_index(struct bc_line *lines,
                                         unsigned long nr_lines,
                                         struct comal_line *line) {
    unsigned long i;

    if (!line)
        return BC_NONE_IDX;

    for (i = 0; i < nr_lines; i++)
        if (lines[i].line == line)
            return i;

    return BC_NONE_IDX;
}

PRIVATE struct bc_line *bc_collect_lines(struct comal_line *root, unsigned long *nr_lines) {
    struct comal_line *work;
    struct bc_line *lines;
    unsigned long i;
    unsigned long count = 0;
    char textbuf[MAX_LINELEN];
    char *bufptr;

    for (work = root; work; work = work->ld->next)
        count++;

    *nr_lines = count;

    if (count == 0)
        return NULL;

    lines = (struct bc_line *) calloc(count, sizeof(struct bc_line));

    if (!lines)
        run_error(COMPILE_ERR, "Out of memory while compiling bytecode");

    i = 0;

    for (work = root; work; work = work->ld->next) {
        bufptr = textbuf;
        line_list(&bufptr, work);

        lines[i].line = work;
        lines[i].lineno = (unsigned long) work->ld->lineno;
        lines[i].cmd = work->cmd;
        lines[i].lineptr_idx = BC_NONE_IDX;
        lines[i].text = bc_strdup(textbuf);
        i++;
    }

    for (i = 0; i < count; i++)
        lines[i].lineptr_idx = bc_find_line_index(lines, count,
                                                  lines[i].line->lineptr);

    return lines;
}

PRIVATE void bc_free_lines(struct bc_line *lines, unsigned long nr_lines) {
    unsigned long i;

    if (!lines)
        return;

    for (i = 0; i < nr_lines; i++)
        if (lines[i].text)
            free(lines[i].text);

    free(lines);
}

PRIVATE void bc_emit_instruction(struct bc_buf *buf, struct bc_instr *instr) {
    bc_buf_put_u8(buf, instr->opcode);
    bc_buf_put_u8(buf, instr->arity);
    bc_buf_put_u16(buf, instr->flags);
    bc_buf_put_u32_checked(buf, instr->op0, "instruction operand");
    bc_buf_put_u32_checked(buf, instr->op1, "instruction operand");
    bc_buf_put_u32_checked(buf, instr->op2, "instruction operand");
}

PRIVATE void bc_ctx_init(struct bc_ctx *ctx, struct bc_line *lines,
                         unsigned long nr_lines) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->lines = lines;
    ctx->nr_lines = nr_lines;
}

PRIVATE void bc_ctx_free(struct bc_ctx *ctx) {
    unsigned long i;

    free(ctx->routines.items);
    free(ctx->routines.params);

    if (ctx->strings) {
        for (i = 0; i < ctx->nr_strings; i++)
            if (ctx->strings[i])
                free(ctx->strings[i]);

        free(ctx->strings);
    }

    if (ctx->code)
        free(ctx->code);

    if (ctx->consts)
        free(ctx->consts);

    if (ctx->ids)
        free(ctx->ids);

    if (ctx->loop_scopes) {
        for (i = 0; i < ctx->nr_loop_scopes; i++)
            if (ctx->loop_scopes[i].exit_jmps)
                free(ctx->loop_scopes[i].exit_jmps);

        free(ctx->loop_scopes);
    }

    if (ctx->retry_arm_pcs)
        free(ctx->retry_arm_pcs);

    memset(ctx, 0, sizeof(*ctx));
}

PRIVATE void bc_ctx_reserve_code(struct bc_ctx *ctx, unsigned long add) {
    unsigned long need;
    unsigned long cap;
    struct bc_instr *newcode;

    if (ctx->nr_code > ULONG_MAX - add)
        run_error(COMPILE_ERR, "Bytecode instruction overflow");

    need = ctx->nr_code + add;

    if (need <= ctx->cap_code)
        return;

    cap = ctx->cap_code ? ctx->cap_code : 64;

    while (cap < need) {
        if (cap > ULONG_MAX / 2) {
            cap = need;
            break;
        }

        cap *= 2;
    }

    newcode = (struct bc_instr *) realloc(ctx->code,
                                          cap * sizeof(struct bc_instr));

    if (!newcode)
        run_error(COMPILE_ERR, "Out of memory while compiling bytecode");

    ctx->code = newcode;
    ctx->cap_code = cap;
}

PRIVATE void bc_ctx_reserve_strings(struct bc_ctx *ctx, unsigned long add) {
    unsigned long need;
    unsigned long cap;
    char **newstrings;

    if (ctx->nr_strings > ULONG_MAX - add)
        run_error(COMPILE_ERR, "Bytecode string pool overflow");

    need = ctx->nr_strings + add;

    if (need <= ctx->cap_strings)
        return;

    cap = ctx->cap_strings ? ctx->cap_strings : 64;

    while (cap < need) {
        if (cap > ULONG_MAX / 2) {
            cap = need;
            break;
        }

        cap *= 2;
    }

    newstrings = (char **) realloc(ctx->strings, cap * sizeof(char *));

    if (!newstrings)
        run_error(COMPILE_ERR, "Out of memory while compiling bytecode");

    ctx->strings = newstrings;
    ctx->cap_strings = cap;
}

PRIVATE void bc_ctx_reserve_consts(struct bc_ctx *ctx, unsigned long add) {
    unsigned long need;
    unsigned long cap;
    struct bc_const *newconsts;

    if (ctx->nr_consts > ULONG_MAX - add)
        run_error(COMPILE_ERR, "Bytecode const pool overflow");

    need = ctx->nr_consts + add;

    if (need <= ctx->cap_consts)
        return;

    cap = ctx->cap_consts ? ctx->cap_consts : 64;

    while (cap < need) {
        if (cap > ULONG_MAX / 2) {
            cap = need;
            break;
        }

        cap *= 2;
    }

    newconsts = (struct bc_const *) realloc(ctx->consts,
                                            cap * sizeof(struct bc_const));

    if (!newconsts)
        run_error(COMPILE_ERR, "Out of memory while compiling bytecode");

    ctx->consts = newconsts;
    ctx->cap_consts = cap;
}

PRIVATE void bc_ctx_reserve_ids(struct bc_ctx *ctx, unsigned long add) {
    unsigned long need;
    unsigned long cap;
    struct bc_iddef *newids;

    if (ctx->nr_ids > ULONG_MAX - add)
        run_error(COMPILE_ERR, "Bytecode id pool overflow");

    need = ctx->nr_ids + add;

    if (need <= ctx->cap_ids)
        return;

    cap = ctx->cap_ids ? ctx->cap_ids : 64;

    while (cap < need) {
        if (cap > ULONG_MAX / 2) {
            cap = need;
            break;
        }

        cap *= 2;
    }

    newids = (struct bc_iddef *) realloc(ctx->ids, cap * sizeof(struct bc_iddef));

    if (!newids)
        run_error(COMPILE_ERR, "Out of memory while compiling bytecode");

    ctx->ids = newids;
    ctx->cap_ids = cap;
}

PRIVATE unsigned long bc_string_index(struct bc_ctx *ctx, const char *s) {
    unsigned long i;

    for (i = 0; i < ctx->nr_strings; i++)
        if (strcmp(ctx->strings[i], s) == 0)
            return i;

    bc_ctx_reserve_strings(ctx, 1);
    ctx->strings[ctx->nr_strings] = bc_strdup(s);

    return ctx->nr_strings++;
}

PRIVATE unsigned long bc_id_index(struct bc_ctx *ctx, struct id_rec *id) {
    unsigned long i;
    unsigned char dtype;
    unsigned char flags = 0;
    unsigned long str_idx;

    for (i = 0; i < ctx->nr_ids; i++)
        if (ctx->ids[i].id == id)
            return i;

    if (id->type == V_INT) {
        dtype = 1;
        flags |= 1;
    } else if (id->type == V_STRING) {
        dtype = 3;
        flags |= 2;
    } else
        dtype = 2;

    str_idx = bc_string_index(ctx, id->id_name);
    bc_ctx_reserve_ids(ctx, 1);
    ctx->ids[ctx->nr_ids].id = id;
    ctx->ids[ctx->nr_ids].str_idx = str_idx;
    ctx->ids[ctx->nr_ids].declared_type = dtype;
    ctx->ids[ctx->nr_ids].flags = flags;

    return ctx->nr_ids++;
}

PRIVATE unsigned long bc_const_index(struct bc_ctx *ctx, unsigned int kind,
                                     const char *text) {
    unsigned long i;
    unsigned long str_idx = bc_string_index(ctx, text);

    for (i = 0; i < ctx->nr_consts; i++)
        if (ctx->consts[i].kind == kind && ctx->consts[i].str_idx == str_idx)
            return i;

    bc_ctx_reserve_consts(ctx, 1);
    ctx->consts[ctx->nr_consts].kind = (unsigned char) kind;
    ctx->consts[ctx->nr_consts].str_idx = str_idx;
    return ctx->nr_consts++;
}

PRIVATE unsigned long bc_const_index_int(struct bc_ctx *ctx, long value) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%ld", value);
    return bc_const_index(ctx, BC_CONST_INT, buf);
}

PRIVATE unsigned long bc_const_index_float(struct bc_ctx *ctx, double value) {
    char buf[96];
    snprintf(buf, sizeof(buf), "%.17g", value);
    return bc_const_index(ctx, BC_CONST_FLOAT, buf);
}

PRIVATE unsigned long bc_const_index_string(struct bc_ctx *ctx,
                                            struct string *value) {
    return bc_const_index(ctx, BC_CONST_STRING, value ? value->s : "");
}

PRIVATE unsigned long bc_code_emit(struct bc_ctx *ctx, unsigned int opcode,
                                   unsigned int arity, unsigned int flags,
                                   unsigned long op0, unsigned long op1,
                                   unsigned long op2) {
    unsigned long pc = ctx->nr_code;

    bc_ctx_reserve_code(ctx, 1);
    ctx->code[pc].opcode = opcode;
    ctx->code[pc].arity = arity;
    ctx->code[pc].flags = flags;
    ctx->code[pc].op0 = op0;
    ctx->code[pc].op1 = op1;
    ctx->code[pc].op2 = op2;
    ctx->nr_code++;

    return pc;
}

PRIVATE void bc_code_patch_target(struct bc_ctx *ctx, unsigned long pc,
                                  unsigned long target) {
    if (pc >= ctx->nr_code)
        run_error(COMPILE_ERR, "Internal bytecode patch out of range");

    ctx->code[pc].op0 = target;
}

PRIVATE void bc_ctx_push_loop_scope(struct bc_ctx *ctx) {
    struct bc_loop_scope *newscopes;
    unsigned long cap;

    if (ctx->nr_loop_scopes == ctx->cap_loop_scopes) {
        cap = ctx->cap_loop_scopes ? ctx->cap_loop_scopes * 2 : 8;
        newscopes = (struct bc_loop_scope *) realloc(
                ctx->loop_scopes, cap * sizeof(struct bc_loop_scope));

        if (!newscopes)
            run_error(COMPILE_ERR,
                      "Out of memory while compiling LOOP block");

        ctx->loop_scopes = newscopes;
        ctx->cap_loop_scopes = cap;
    }

    memset(&ctx->loop_scopes[ctx->nr_loop_scopes], 0, sizeof(struct bc_loop_scope));
    ctx->loop_scopes[ctx->nr_loop_scopes++].trap_depth = ctx->trap_depth;
}

PRIVATE void bc_ctx_add_loop_exit(struct bc_ctx *ctx, unsigned long pc) {
    struct bc_loop_scope *scope;
    unsigned long *newjmps;
    unsigned long cap;

    if (ctx->nr_loop_scopes == 0)
        run_error(COMPILE_ERR, "EXIT without active LOOP scope");

    scope = &ctx->loop_scopes[ctx->nr_loop_scopes - 1];

    if (scope->nr_exit_jmps == scope->cap_exit_jmps) {
        cap = scope->cap_exit_jmps ? scope->cap_exit_jmps * 2 : 4;
        newjmps = (unsigned long *) realloc(scope->exit_jmps,
                                            cap * sizeof(unsigned long));

        if (!newjmps)
            run_error(COMPILE_ERR,
                      "Out of memory while compiling LOOP exits");

        scope->exit_jmps = newjmps;
        scope->cap_exit_jmps = cap;
    }

    scope->exit_jmps[scope->nr_exit_jmps++] = pc;
}

PRIVATE void bc_ctx_pop_loop_scope(struct bc_ctx *ctx, unsigned long target) {
    struct bc_loop_scope *scope;
    unsigned long i;

    if (ctx->nr_loop_scopes == 0)
        run_error(COMPILE_ERR,
                  "Internal compiler error: LOOP scope stack underflow");

    scope = &ctx->loop_scopes[ctx->nr_loop_scopes - 1];

    for (i = 0; i < scope->nr_exit_jmps; i++)
        bc_code_patch_target(ctx, scope->exit_jmps[i], target);

    if (scope->exit_jmps)
        free(scope->exit_jmps);

    memset(scope, 0, sizeof(*scope));
    ctx->nr_loop_scopes--;
}

PRIVATE void bc_ctx_push_retry_scope(struct bc_ctx *ctx, unsigned long arm_pc) {
    unsigned long *newpcs;
    unsigned long cap;

    if (ctx->nr_retry_scopes == ctx->cap_retry_scopes) {
        cap = ctx->cap_retry_scopes ? ctx->cap_retry_scopes * 2 : 8;
        newpcs = (unsigned long *) realloc(ctx->retry_arm_pcs,
                                           cap * sizeof(unsigned long));

        if (!newpcs)
            run_error(COMPILE_ERR,
                      "Out of memory while compiling TRAP handler");

        ctx->retry_arm_pcs = newpcs;
        ctx->cap_retry_scopes = cap;
    }

    ctx->retry_arm_pcs[ctx->nr_retry_scopes++] = arm_pc;
}

PRIVATE void bc_ctx_pop_retry_scope(struct bc_ctx *ctx) {
    if (ctx->nr_retry_scopes == 0)
        run_error(COMPILE_ERR,
                  "Internal compiler error: RETRY scope stack underflow");

    ctx->nr_retry_scopes--;
}

PRIVATE void bc_emit_line_instr(struct bc_ctx *ctx, unsigned long line_idx) {
    if (line_idx >= ctx->nr_lines)
        run_error(COMPILE_ERR, "Internal bytecode line index out of range");

    bc_code_emit(ctx, BC_OP_LINE, 3, 0,
                 ctx->lines[line_idx].lineno,
                 ctx->lines[line_idx].src_str_idx, line_idx);
}

PRIVATE void bc_compile_expression(struct bc_ctx *ctx, struct expression *exp);

PRIVATE unsigned long bc_const_index_one_for_type(struct bc_ctx *ctx,
                                                  enum VAL_TYPE type) {
    if (type == V_INT)
        return bc_const_index_int(ctx, 1);

    return bc_const_index_float(ctx, 1.0);
}

PRIVATE unsigned long bc_const_index_zero_for_type(struct bc_ctx *ctx,
                                                   enum VAL_TYPE type) {
    if (type == V_INT)
        return bc_const_index_int(ctx, 0);

    return bc_const_index_float(ctx, 0.0);
}

PRIVATE struct id_rec *bc_lval_simple_id(struct expression *exp) {
    struct id_rec *id = NULL;

    if (!exp)
        run_error(COMPILE_ERR, "Missing lvalue");

    if (exp->optype == T_EXP_IS_NUM || exp->optype == T_EXP_IS_STRING)
        exp = exp->e.exp;

    if (exp->optype == T_ID) {
        if (exp->e.expid.exproot)
            run_error(COMPILE_ERR, "Array/function lvalue not yet supported");

        id = exp->e.expid.id;
    } else if (exp->optype == T_SID) {
        if (exp->e.expsid.exproot || exp->e.expsid.twoexp)
            run_error(COMPILE_ERR, "String slice lvalue not allowed here");

        id = exp->e.expsid.id;
    } else
        run_error(COMPILE_ERR, "Unsupported lvalue in bytecode compiler");

    return id;
}

PRIVATE struct expression *bc_strip_exp_wrapper(struct expression *exp) {
    while (exp
           && (exp->optype == T_EXP_IS_NUM || exp->optype == T_EXP_IS_STRING))
        exp = exp->e.exp;

    return exp;
}

PRIVATE int bc_substr_onechar_same_expr(struct expression *exp1,
                                        struct expression *exp2) {
    exp1 = bc_strip_exp_wrapper(exp1);
    exp2 = bc_strip_exp_wrapper(exp2);

    if (!exp1 || !exp2)
        return 0;

    if (exp1 == exp2)
        return 1;

    if (exp1->optype != exp2->optype)
        return 0;

    switch (exp1->optype) {
        case T_INTNUM:
            return exp1->e.num == exp2->e.num;

        case T_FLOAT:
            return exp1->e.fnum.val == exp2->e.fnum.val;

        case T_STRING:
            if (!exp1->e.str || !exp2->e.str)
                return exp1->e.str == exp2->e.str;

            return str_cmp(exp1->e.str, exp2->e.str) == 0;

        case T_ID:
            return exp1->e.expid.id == exp2->e.expid.id
                   && !exp1->e.expid.exproot
                   && !exp2->e.expid.exproot;

        default:
            return 0;
    }
}

PRIVATE unsigned int bc_compile_substr_bounds(struct bc_ctx *ctx,
                                              struct two_exp *twoexp) {
    unsigned int flags = 0;

    if (!twoexp)
        return 0;

    if (twoexp->exp1) {
        bc_compile_expression(ctx, twoexp->exp1);
        flags |= 1;
    }

    if (twoexp->exp2) {
        flags |= 2;

        if (twoexp->exp1
            && bc_substr_onechar_same_expr(twoexp->exp1, twoexp->exp2))
            flags |= 4;
        else
            bc_compile_expression(ctx, twoexp->exp2);
    }

    return flags;
}

PRIVATE unsigned long bc_compile_explist(struct bc_ctx *ctx,
                                         struct exp_list *exproot) {
    unsigned long nr = 0;
    struct exp_list *walk;

    for (walk = exproot; walk; walk = walk->next) {
        bc_compile_expression(ctx, walk->exp);
        nr++;
    }

    return nr;
}

PRIVATE void bc_compile_store_lval(struct bc_ctx *ctx, struct expression *lval) {
    unsigned long id_idx;
    unsigned long nr_indices;
    unsigned int sflags;

    if (!lval)
        run_error(COMPILE_ERR, "Missing assignment target");

    if (lval->optype == T_EXP_IS_NUM || lval->optype == T_EXP_IS_STRING)
        lval = lval->e.exp;

    if (lval->optype == T_ID || lval->optype == T_ARRAY) {
        id_idx = bc_id_index(ctx, lval->e.expid.id);

        if (lval->e.expid.exproot) {
            nr_indices = bc_compile_explist(ctx, lval->e.expid.exproot);
            bc_code_emit(ctx, BC_OP_STORE_ELEM, 2, 0, id_idx, nr_indices, 0);
        } else
            bc_code_emit(ctx, BC_OP_STORE_SYM, 1, 0, id_idx, 0, 0);

        return;
    }

    if (lval->optype == T_SID) {
        id_idx = bc_id_index(ctx, lval->e.expsid.id);

        if (lval->e.expsid.twoexp) {
            nr_indices = 0;
            sflags = bc_compile_substr_bounds(ctx, lval->e.expsid.twoexp);

            if (lval->e.expsid.exproot)
                nr_indices = bc_compile_explist(ctx, lval->e.expsid.exproot);

            bc_code_emit(ctx, BC_OP_STORE_SUBSTR, 2, sflags, id_idx,
                         nr_indices, 0);
        } else if (lval->e.expsid.exproot) {
            nr_indices = bc_compile_explist(ctx, lval->e.expsid.exproot);
            bc_code_emit(ctx, BC_OP_STORE_ELEM, 2, 0, id_idx, nr_indices, 0);
        } else
            bc_code_emit(ctx, BC_OP_STORE_SYM, 1, 0, id_idx, 0, 0);

        return;
    }

    if (lval->optype == T_SARRAY) {
        id_idx = bc_id_index(ctx, lval->e.expid.id);

        if (lval->e.expid.exproot) {
            nr_indices = bc_compile_explist(ctx, lval->e.expid.exproot);
            bc_code_emit(ctx, BC_OP_STORE_ELEM, 2, 0, id_idx, nr_indices, 0);
        } else
            bc_code_emit(ctx, BC_OP_STORE_SYM, 1, 0, id_idx, 0, 0);

        return;
    }

    run_error(COMPILE_ERR, "Unsupported assignment target in bytecode compiler");
}

PRIVATE void bc_compile_load_lval(struct bc_ctx *ctx, struct expression *lval) {
    unsigned long id_idx;
    unsigned long nr_indices;
    unsigned int sflags;

    if (!lval)
        run_error(COMPILE_ERR, "Missing assignment target");

    if (lval->optype == T_EXP_IS_NUM || lval->optype == T_EXP_IS_STRING)
        lval = lval->e.exp;

    if (lval->optype == T_ID || lval->optype == T_ARRAY) {
        id_idx = bc_id_index(ctx, lval->e.expid.id);

        if (lval->e.expid.exproot) {
            nr_indices = bc_compile_explist(ctx, lval->e.expid.exproot);
            bc_code_emit(ctx, BC_OP_LOAD_ELEM, 2, 0, id_idx, nr_indices, 0);
        } else
            bc_code_emit(ctx, BC_OP_LOAD_SYM, 1, 0, id_idx, 0, 0);

        return;
    }

    if (lval->optype == T_SID) {
        id_idx = bc_id_index(ctx, lval->e.expsid.id);

        if (lval->e.expsid.exproot) {
            nr_indices = bc_compile_explist(ctx, lval->e.expsid.exproot);
            bc_code_emit(ctx, BC_OP_LOAD_ELEM, 2, 0, id_idx, nr_indices, 0);
        } else
            bc_code_emit(ctx, BC_OP_LOAD_SYM, 1, 0, id_idx, 0, 0);

        if (lval->e.expsid.twoexp) {
            sflags = bc_compile_substr_bounds(ctx, lval->e.expsid.twoexp);
            bc_code_emit(ctx, BC_OP_SUBSTR, 1, sflags, 0, 0, 0);
        }

        return;
    }

    if (lval->optype == T_SARRAY) {
        id_idx = bc_id_index(ctx, lval->e.expid.id);

        if (lval->e.expid.exproot) {
            nr_indices = bc_compile_explist(ctx, lval->e.expid.exproot);
            bc_code_emit(ctx, BC_OP_LOAD_ELEM, 2, 0, id_idx, nr_indices, 0);
        } else
            bc_code_emit(ctx, BC_OP_LOAD_SYM, 1, 0, id_idx, 0, 0);

        return;
    }

    run_error(COMPILE_ERR, "Unsupported assignment target in bytecode compiler");
}

PRIVATE unsigned int bc_binary_opcode(int op) {
    switch (op) {
        case plusSYM:
            return BC_OP_ADD;
        case minusSYM:
            return BC_OP_SUB;
        case timesSYM:
            return BC_OP_MUL;
        case divideSYM:
            return BC_OP_DIV;
        case divSYM:
            return BC_OP_IDIV;
        case modSYM:
            return BC_OP_MOD;
        case powerSYM:
            return BC_OP_POW;
        case eqlSYM:
            return BC_OP_EQ;
        case neqSYM:
            return BC_OP_NE;
        case lssSYM:
            return BC_OP_LT;
        case leqSYM:
            return BC_OP_LE;
        case gtrSYM:
            return BC_OP_GT;
        case geqSYM:
            return BC_OP_GE;
        case andSYM:
            return BC_OP_AND;
        case orSYM:
            return BC_OP_OR;
        case eorSYM:
            return BC_OP_EOR;
        case inSYM:
            return BC_OP_IN;
        default:
            return 0;
    }
}

PRIVATE int bc_sys_stmt_cmd_supported(struct expression *exp) {
    struct id_rec *cmd = exp ? exp_of_id(exp) : NULL;

    return cmd != NULL;
}

PRIVATE int bc_expr_supported(struct expression *exp);

PRIVATE int bc_explist_supported(struct exp_list *root) {
    while (root) {
        if (!bc_expr_supported(root->exp))
            return 0;

        root = root->next;
    }

    return 1;
}

PRIVATE int bc_substr_bounds_supported(struct two_exp *twoexp) {
    if (!twoexp)
        return 1;

    if (twoexp->exp1 && !bc_expr_supported(twoexp->exp1))
        return 0;

    if (twoexp->exp2 && twoexp->exp2 != twoexp->exp1
        && !bc_expr_supported(twoexp->exp2))
        return 0;

    return 1;
}

PRIVATE int bc_lval_supported(struct expression *lval, int allow_substr) {
    if (!lval)
        return 0;

    if (lval->optype == T_EXP_IS_NUM || lval->optype == T_EXP_IS_STRING)
        lval = lval->e.exp;

    /* The storage can be a formal or an import with no local DIM. */
    if (lval->optype == T_ID || lval->optype == T_ARRAY || lval->optype == T_SARRAY)
        return bc_explist_supported(lval->e.expid.exproot);

    return lval->optype == T_SID && bc_explist_supported(lval->e.expsid.exproot)
           && (!lval->e.expsid.twoexp ||
               (allow_substr && bc_substr_bounds_supported(lval->e.expsid.twoexp)));
}

PRIVATE int bc_expr_supported(struct expression *exp) {
    if (!exp)
        return 0;

    switch (exp->optype) {
        case T_EXP_IS_NUM:
        case T_EXP_IS_STRING:
            return bc_expr_supported(exp->e.exp);

        case T_INTNUM:
        case T_FLOAT:
        case T_STRING:
            return 1;

        case T_CONST:
            return exp->op == _TRUE || exp->op == _FALSE || exp->op == _PI
                   || exp->op == _EOD || exp->op == _ERR || exp->op == _ERRLINE
                   || exp->op == _ERRTEXT || exp->op == _DIR || exp->op == _UNIT
                   || exp->op == _KEY;

        case T_ID:
            if (exp->e.expid.exproot)
                return bc_explist_supported(exp->e.expid.exproot);

            return 1;

        case T_SID:
            if (exp->e.expsid.exproot
                && !bc_explist_supported(exp->e.expsid.exproot))
                return 0;

            return bc_substr_bounds_supported(exp->e.expsid.twoexp);

        case T_ARRAY:
        case T_SARRAY:
            if (exp->e.expid.exproot
                && !bc_explist_supported(exp->e.expid.exproot))
                return 0;

            return 1;

        case T_SYS:
        case T_SYSS:
            return exp->e.exproot && bc_explist_supported(exp->e.exproot);

        case T_UNARY:
            if (exp->op == _INKEY)
                return !exp->e.exp || bc_expr_supported(exp->e.exp);

            if (exp->op == plusSYM || exp->op == minusSYM || exp->op == lparenSYM
                || exp->op == _NOT || exp->op == _VAL || exp->op == _ORD
                || exp->op == _COMAL_LOWER || exp->op == _COMAL_UPPER
                || exp->op == _LEN || exp->op == _CHR || exp->op == _SPC
                || exp->op == _STR || exp->op == _SGN || exp->op == _EOF
                || exp->op == _RAD || exp->op == _DEG || exp->op == _FRAC
                || exp->op == _ROUND || exp->op == _ABS || exp->op == _ACS
                || exp->op == _ASN || exp->op == _ATN || exp->op == _COS
                || exp->op == _EXP || exp->op == _INT || exp->op == _LN
                || exp->op == _LOG || exp->op == _SIN || exp->op == _SQR
                || exp->op == _TAN)
                return exp->e.exp && bc_expr_supported(exp->e.exp);

            return 0;

        case T_BINARY:
            if (exp->op == _RND) {
                if (!exp->e.twoexp.exp1 && !exp->e.twoexp.exp2)
                    return 1;

                if (!exp->e.twoexp.exp1 && exp->e.twoexp.exp2)
                    return bc_expr_supported(exp->e.twoexp.exp2);

                if (exp->e.twoexp.exp1 && exp->e.twoexp.exp2)
                    return bc_expr_supported(exp->e.twoexp.exp1)
                           && bc_expr_supported(exp->e.twoexp.exp2);

                return 0;
            }

            if (!bc_expr_supported(exp->e.twoexp.exp1)
                || !bc_expr_supported(exp->e.twoexp.exp2))
                return 0;

            if (exp->op == andthenSYM || exp->op == orthenSYM || exp->op == getSYM)
                return 1;

            return bc_binary_opcode(exp->op) != 0;

        case T_SUBSTR:
            return bc_expr_supported(exp->e.expsubstr.exp)
                   && bc_substr_bounds_supported(&exp->e.expsubstr.twoexp);

        default:
            return 0;
    }
}

PRIVATE int bc_dim_decl_supported(struct dim_list *dimroot, int require_dims) {
    struct dim_list *dim;
    struct dim_ension *d;

    for (dim = dimroot; dim; dim = dim->next) {
        if (!dim->id)
            return 0;

        if (require_dims && dim->id->type != V_STRING && !dim->dimensionroot)
            return 0;

        if (dim->strlen && !bc_expr_supported(dim->strlen))
            return 0;

        for (d = dim->dimensionroot; d; d = d->next) {
            if ((d->bottom && !bc_expr_supported(d->bottom))
                || !bc_expr_supported(d->top))
                return 0;
        }
    }

    return 1;
}

PRIVATE int bc_stmt_supported(struct comal_line *line, int short_form) {
    struct assign_list *a;
    struct print_list *p;
    struct print_modifier *pm;
    struct exp_list *x;
    struct expression *cond;

    if (!line)
        return 0;

    switch (line->cmd) {
        case 0:
        case idSYM:
        case dataSYM:
        case nullSYM:
        case useSYM:
        case exportSYM:
            return 1;

        case dimSYM:
            return bc_dim_decl_supported(line->lc.dimroot, 1);

        case localSYM:
        case staticSYM:
            return bc_dim_decl_supported(line->lc.dimroot, 0);

        case printSYM:
            pm = line->lc.printrec.modifier;

            if (pm) {
                if (pm->type == usingSYM) {
                    if (!pm->data.str || !bc_expr_supported(pm->data.str))
                        return 0;
                } else if (pm->type == fileSYM) {
                    if (!pm->data.twoexp.exp1
                        || !bc_expr_supported(pm->data.twoexp.exp1))
                        return 0;

                    if (pm->data.twoexp.exp2
                        && !bc_expr_supported(pm->data.twoexp.exp2))
                        return 0;
                } else
                    return 0;
            }

            for (p = line->lc.printrec.printroot; p; p = p->next)
                if (!bc_expr_supported(p->exp))
                    return 0;

            return 1;

        case sysSYM:
            x = line->lc.exproot;

            if (!x || !bc_sys_stmt_cmd_supported(x->exp))
                return 0;

            return 1;

        case becomesSYM:
            for (a = line->lc.assignroot; a; a = a->next) {
                if (!bc_expr_supported(a->exp))
                    return 0;

                if (a->op == becomesSYM) {
                    if (!bc_lval_supported(a->lval, 1))
                        return 0;
                } else if (a->op == becplusSYM) {
                    if (!bc_lval_supported(a->lval, 1))
                        return 0;
                } else if (a->op == becminusSYM) {
                    if (!bc_lval_supported(a->lval, 0))
                        return 0;
                } else
                    return 0;
            }

            return 1;

        case endSYM:
            return 1;

        case runSYM:
            return line->lc.exp && bc_expr_supported(line->lc.exp);

        case stopSYM:
            return !line->lc.exp || bc_expr_supported(line->lc.exp);

        case ifSYM:
            cond = line->lc.ifwhilerec.exp;

            if (!cond || !bc_expr_supported(cond))
                return 0;

            if (!line->lc.ifwhilerec.stat)
                return !short_form;

            return bc_stmt_supported(line->lc.ifwhilerec.stat, 1);

        case whileSYM:
            cond = line->lc.ifwhilerec.exp;

            if (!cond || !bc_expr_supported(cond))
                return 0;

            if (!line->lc.ifwhilerec.stat)
                return !short_form;

            return bc_stmt_supported(line->lc.ifwhilerec.stat, 1);

        case repeatSYM:
            if (line->lc.ifwhilerec.stat) {
                if (!line->lc.ifwhilerec.exp
                    || !bc_expr_supported(line->lc.ifwhilerec.exp))
                    return 0;

                return bc_stmt_supported(line->lc.ifwhilerec.stat, 1);
            }

            return !short_form;

        case forSYM:
            if (!bc_lval_supported(line->lc.forrec.lval, 0)
                || bc_strip_exp_wrapper(line->lc.forrec.lval)->optype != T_ID
                || bc_strip_exp_wrapper(line->lc.forrec.lval)->e.expid.exproot
                || !bc_expr_supported(line->lc.forrec.from)
                || !bc_expr_supported(line->lc.forrec.to))
                return 0;

            if (line->lc.forrec.step && !bc_expr_supported(line->lc.forrec.step))
                return 0;

            if (!line->lc.forrec.stat)
                return !short_form;

            return bc_stmt_supported(line->lc.forrec.stat, 1);

        case exitSYM:
            return !line->lc.exp || bc_expr_supported(line->lc.exp);

        case trapSYM:
            return line->lc.traprec.esc != 0;

        case retrySYM:
            return 1;

        case execSYM:
            return line->lc.exp != NULL;

        case returnSYM:
            return !line->lc.exp || bc_expr_supported(line->lc.exp);

        case importSYM:
            return !short_form;

        case procSYM:
        case funcSYM:
            return !short_form && line->lc.pfrec.external != NULL;

        case moduleSYM:
        case endmoduleSYM:
        case endprocSYM:
        case endfuncSYM:
            return !short_form;

        case openSYM:
        case closeSYM:
        case select_inputSYM:
        case select_outputSYM:
        case inputSYM:
        case readSYM:
        case writeSYM:
            return 1;

        case restoreSYM:
            return 1;

        case osSYM:
        case delSYM:
        case chdirSYM:
        case mkdirSYM:
        case rmdirSYM:
        case unitSYM:
            return line->lc.exp && bc_expr_supported(line->lc.exp);

        case dirSYM:
            return !line->lc.exp || bc_expr_supported(line->lc.exp);

        case traceSYM:
            return line->lc.exp != NULL;

        case pageSYM:
            return 1;

        case copySYM:
        case cursorSYM:
            return line->lc.twoexp.exp1 && line->lc.twoexp.exp2
                   && bc_expr_supported(line->lc.twoexp.exp1)
                   && bc_expr_supported(line->lc.twoexp.exp2);

        default:
            return 0;
    }
}

PRIVATE unsigned long bc_routine_index(struct bc_ctx *ctx, struct comal_line *decl) {
    unsigned long i = bc_find_line_index(ctx->lines, ctx->nr_lines, decl);
    return i == BC_NONE_IDX ? 0 : ctx->lines[i].routine_idx;
}

/* A routine parameter hides a declaration, including in nested OPEN bodies. */
PRIVATE int bc_indirect(struct bc_ctx *ctx, struct id_rec *id, int kind) {
    struct comal_line *scope = ctx->declaration;
    while (scope) {
        struct parm_list *p;
        for (p = scope->lc.pfrec.parmroot; p; p = p->next)
            if (p->id == id && p->ref == kind)
                return 1;
        if (scope->lc.pfrec.closed)
            break;
        scope = scope->lc.pfrec.fatherproc;
    }
    return 0;
}

/* Each actual has a single expression range. ARG can evaluate it now, save
 * its entry for NAME, or select the identifier/index part for a reference.
 * The same code works when only the runtime target knows the signature. */
PRIVATE void bc_compile_call(struct bc_ctx *ctx, struct expression *exp, int kind) {
    struct id_rec *id = exp->e.expid.id;
    unsigned long target = ctx->late_binding || bc_indirect(ctx, id, kind) ? 0
            : bc_routine_index(ctx, scan_find_routine(id, kind, ctx->declaration));
    struct exp_list *arg = exp->e.expid.exproot;
    unsigned long argc = nr_items((struct my_list *) arg);
    unsigned int flags = kind == procSYM ? BC_PROC : BC_FUNC;

    if (exp->optype == T_ARRAY || exp->optype == T_SARRAY)
        flags |= BC_WHOLE_ARRAY;
    bc_code_emit(ctx, BC_OP_RESOLVE, 3, flags, bc_id_index(ctx, id), target, argc);

    for (; arg; arg = arg->next) {
        struct expression *actual = bc_strip_exp_wrapper(arg->exp);
        unsigned long proc = 0, start;
        unsigned int aflags = arg->exp->optype == T_EXP_IS_STRING ? BC_ARG_STRING : 0;

        if (actual->optype == T_ID || actual->optype == T_SID
            || actual->optype == T_ARRAY || actual->optype == T_SARRAY) {
            aflags |= BC_ARG_LVALUE;
            if (actual->optype == T_SID && actual->e.expsid.twoexp)
                aflags |= BC_ARG_SLICE;
            if (!ctx->late_binding && actual->optype == T_ID && !actual->e.expid.exproot)
                proc = bc_routine_index(ctx, scan_find_routine(actual->e.expid.id,
                                                              procSYM, ctx->declaration));
        }

        start = bc_code_emit(ctx, BC_OP_ARG, 2, aflags, 0, proc, 0);
        bc_compile_expression(ctx, arg->exp);
        bc_code_emit(ctx, BC_OP_ARG_END, 0, 0, 0, 0, 0);
        bc_code_patch_target(ctx, start, ctx->nr_code);
    }
    if (argc)
        bc_code_emit(ctx, BC_OP_CALL, 0, 0, 0, 0, 0);
}

PRIVATE void bc_compile_expression(struct bc_ctx *ctx, struct expression *exp) {
    unsigned long idx;
    unsigned long mode = 0;
    unsigned int opcode;
    unsigned int sflags;

    if (!exp)
        run_error(COMPILE_ERR, "Internal compiler error: null expression");

    switch (exp->optype) {
        case T_EXP_IS_NUM:
        case T_EXP_IS_STRING:
            bc_compile_expression(ctx, exp->e.exp);
            return;

        case T_INTNUM:
            idx = bc_const_index_int(ctx, exp->e.num);
            bc_code_emit(ctx, BC_OP_PUSH_CONST, 1, 0, idx, 0, 0);
            return;

        case T_FLOAT:
            idx = bc_const_index_float(ctx, exp->e.fnum.val);
            bc_code_emit(ctx, BC_OP_PUSH_CONST, 1, 0, idx, 0, 0);
            return;

        case T_STRING:
            idx = bc_const_index_string(ctx, exp->e.str);
            bc_code_emit(ctx, BC_OP_PUSH_CONST, 1, 0, idx, 0, 0);
            return;

        case T_CONST:
            switch (exp->op) {
                case _TRUE:
                    idx = bc_const_index_int(ctx, 1);
                    bc_code_emit(ctx, BC_OP_PUSH_CONST, 1, 0, idx, 0, 0);
                    return;
                case _FALSE:
                    idx = bc_const_index_int(ctx, 0);
                    bc_code_emit(ctx, BC_OP_PUSH_CONST, 1, 0, idx, 0, 0);
                    return;
                case _PI:
                    idx = bc_const_index_float(ctx, SYS_PI);
                    bc_code_emit(ctx, BC_OP_PUSH_CONST, 1, 0, idx, 0, 0);
                    return;
                case _EOD:
                case _ERR:
                case _ERRLINE:
                case _ERRTEXT:
                case _DIR:
                case _UNIT:
                case _KEY:
                    bc_code_emit(ctx, BC_OP_PUSH_RCONST, 1, 0,
                                 (unsigned long) exp->op, 0, 0);
                    return;
                default:
                    run_error(COMPILE_ERR,
                              "Unsupported built-in constant in bytecode compiler");
            }

        case T_ID:
        case T_SID:
        case T_ARRAY:
        case T_SARRAY:
            bc_compile_call(ctx, exp, funcSYM);
            if (exp->optype == T_SID && exp->e.expsid.twoexp) {
                sflags = bc_compile_substr_bounds(ctx, exp->e.expsid.twoexp);
                bc_code_emit(ctx, BC_OP_SUBSTR, 1, sflags, 0, 0, 0);
            }
            return;

        case T_SYS:
        case T_SYSS:
            bc_code_emit(ctx, BC_OP_SYS_VALUE, 2, exp->optype == T_SYSS,
                         bc_id_index(ctx, exp_of_id(exp->e.exproot->exp)),
                         exp->e.exproot->next != NULL, 0);
            return;

        case T_UNARY:
            if (exp->op == plusSYM || exp->op == lparenSYM) {
                if (!exp->e.exp)
                    run_error(COMPILE_ERR, "Malformed unary expression");

                bc_compile_expression(ctx, exp->e.exp);
                return;
            }

            if (exp->e.exp)
                bc_compile_expression(ctx, exp->e.exp);

            if (exp->op == minusSYM) {
                bc_code_emit(ctx, BC_OP_NEG, 0, 0, 0, 0, 0);
                return;
            }

            if (exp->op == _NOT) {
                bc_code_emit(ctx, BC_OP_NOT, 0, 0, 0, 0, 0);
                return;
            }

            bc_code_emit(ctx, BC_OP_UNARY_FUNC, 2, 0, (unsigned long) exp->op,
                         exp->e.exp ? 1 : 0, 0);
            return;

        case T_BINARY:
            if (exp->op == andthenSYM || exp->op == orthenSYM ||
                exp->op == andSYM || exp->op == orSYM) {
                int is_or = exp->op == orthenSYM || exp->op == orSYM;
                int always = exp->op == orthenSYM || exp->op == andthenSYM;
                unsigned long branch;
                bc_compile_expression(ctx, exp->e.twoexp.exp1);
                branch = bc_code_emit(ctx, BC_OP_SHORT, 2, always, 0, is_or, 0);
                bc_compile_expression(ctx, exp->e.twoexp.exp2);
                bc_code_emit(ctx, is_or ? BC_OP_OR : BC_OP_AND, 0, 0, 0, 0, 0);
                bc_code_patch_target(ctx, branch, ctx->nr_code);
                return;
            }

            if (exp->op == _RND) {
                if (!exp->e.twoexp.exp1 && !exp->e.twoexp.exp2)
                    mode = 0;
                else if (!exp->e.twoexp.exp1 && exp->e.twoexp.exp2) {
                    bc_compile_expression(ctx, exp->e.twoexp.exp2);
                    mode = 1;
                } else if (exp->e.twoexp.exp1 && exp->e.twoexp.exp2) {
                    bc_compile_expression(ctx, exp->e.twoexp.exp1);
                    bc_compile_expression(ctx, exp->e.twoexp.exp2);
                    mode = 2;
                } else
                    run_error(COMPILE_ERR,
                              "Malformed RND expression in bytecode compiler");

                bc_code_emit(ctx, BC_OP_RND, 1, 0, mode, 0, 0);
                return;
            }

            if (exp->op == getSYM) {
                bc_compile_expression(ctx, exp->e.twoexp.exp1);
                bc_compile_expression(ctx, exp->e.twoexp.exp2);
                bc_code_emit(ctx, BC_OP_GETS, 0, 0, 0, 0, 0);
                return;
            }

            bc_compile_expression(ctx, exp->e.twoexp.exp1);
            bc_compile_expression(ctx, exp->e.twoexp.exp2);
            opcode = bc_binary_opcode(exp->op);

            if (!opcode)
                run_error(COMPILE_ERR,
                          "Unsupported binary operator in bytecode compiler");

            bc_code_emit(ctx, opcode, 0, 0, 0, 0, 0);
            return;

        case T_SUBSTR:
            bc_compile_expression(ctx, exp->e.expsubstr.exp);
            sflags = bc_compile_substr_bounds(ctx, &exp->e.expsubstr.twoexp);
            bc_code_emit(ctx, BC_OP_SUBSTR, 1, sflags, 0, 0, 0);
            return;

        default:
            run_error(COMPILE_ERR,
                      "Unsupported expression form in bytecode compiler");
    }
}

PRIVATE void bc_compile_inline_stmt(struct bc_ctx *ctx, struct comal_line *line,
                                    unsigned long parent_line_idx);

PRIVATE void bc_compile_assign_line(struct bc_ctx *ctx, struct comal_line *line) {
    struct assign_list *work = line->lc.assignroot;

    while (work) {
        if (work->op == becomesSYM) {
            bc_compile_expression(ctx, work->exp);
            bc_compile_store_lval(ctx, work->lval);
        } else if (work->op == becplusSYM || work->op == becminusSYM) {
            bc_compile_load_lval(ctx, work->lval);
            bc_compile_expression(ctx, work->exp);
            bc_code_emit(ctx, work->op == becplusSYM ? BC_OP_ADD : BC_OP_SUB,
                         0, 0, 0, 0, 0);
            bc_compile_store_lval(ctx, work->lval);
        } else
            run_error(COMPILE_ERR,
                      "Unsupported assignment operator in bytecode compiler");

        work = work->next;
    }
}

/* Check the file before evaluating a record number. A sequential file
 * ignores that expression entirely. The frame also tracks record size. */
PRIVATE void bc_compile_file(struct bc_ctx *ctx, struct two_exp *file, int writing) {
    unsigned long start;
    bc_compile_expression(ctx, file->exp1);
    start = bc_code_emit(ctx, BC_OP_FILE_BEGIN, 1, writing, 0, 0, 0);
    if (file->exp2)
        bc_compile_expression(ctx, file->exp2);
    bc_code_emit(ctx, BC_OP_POSITION, 0, file->exp2 != NULL, 0, 0, 0);
    bc_code_patch_target(ctx, start, ctx->nr_code);
}

PRIVATE void bc_compile_print_line(struct bc_ctx *ctx, struct comal_line *line) {
    struct print_rec *p = &line->lc.printrec;
    struct print_modifier *mod = p->modifier;
    struct print_list *work;
    int file = mod && mod->type == fileSYM;

    if (file)
        bc_compile_file(ctx, &mod->data.twoexp, 1);
    else if (mod) {
        bc_compile_expression(ctx, mod->data.str);
        bc_code_emit(ctx, BC_OP_USING, 0, 0, 0, 0, 0);
    }
    for (work = p->printroot; work; work = work->next) {
        bc_compile_expression(ctx, work->exp);
        if (mod)
            bc_code_emit(ctx, file ? BC_OP_WRITE : BC_OP_FORMAT, 0, 0, 0, 0, 0);
        else
            bc_code_emit(ctx, BC_OP_PRINT, 2, 0, 1, !work->next && !p->pr_sep, 0);
    }
    if (mod)
        bc_code_emit(ctx, BC_OP_IO_END, 0, 0, 0, 0, 0);
    if (!file && (mod || !p->printroot) && !p->pr_sep)
        bc_code_emit(ctx, BC_OP_PRINT, 2, 0, 0, 1, 0);
}

PRIVATE void bc_compile_input(struct bc_ctx *ctx, struct comal_line *line) {
    struct input_modifier *mod = line->lc.inputrec.modifier;
    struct exp_list *dst;
    int file = mod && mod->type == fileSYM;
    if (file)
        bc_compile_file(ctx, &mod->data.twoexp, 0);
    else
        bc_code_emit(ctx, BC_OP_INPUT_BEGIN, 1, 0,
                     bc_string_index(ctx, mod ? mod->data.str->s : "? "), 0, 0);
    for (dst = line->lc.inputrec.lvalroot; dst; dst = dst->next) {
        struct expression *e = bc_strip_exp_wrapper(dst->exp);
        bc_code_emit(ctx, BC_OP_INPUT, 1, dst->next == NULL, bc_id_index(ctx, e->e.expid.id), 0, 0);
        bc_compile_store_lval(ctx, dst->exp);
    }
    bc_code_emit(ctx, BC_OP_IO_END, 0, 0, 0, 0, 0);
}

PRIVATE void bc_compile_read(struct bc_ctx *ctx, struct comal_line *line) {
    struct exp_list *dst;
    struct two_exp *file = line->lc.readrec.modifier;
    if (file)
        bc_compile_file(ctx, file, 0);
    for (dst = line->lc.readrec.lvalroot; dst; dst = dst->next) {
        struct expression *e = bc_strip_exp_wrapper(dst->exp);
        if (!file) {
            bc_code_emit(ctx, BC_OP_DATA_VALUE, 0, 0, 0, 0, 0);
            bc_compile_store_lval(ctx, dst->exp);
            bc_code_emit(ctx, BC_OP_DATA_NEXT, 0, 0, 0, 0, 0);
        } else {
            unsigned long id = bc_id_index(ctx, e->e.expid.id);
            unsigned long n = bc_compile_explist(ctx, e->e.expid.exproot);
            int slice = e->optype == T_SID && e->e.expsid.twoexp;
            /* READ resolves storage before consuming a value. Bounds can
               themselves call routines that read from the same file. */
            bc_code_emit(ctx, BC_OP_READ, 2, slice ? BC_FILE_SLICE : 0, id, n, 0);
            if (slice) {
                unsigned int flags = bc_compile_substr_bounds(ctx, e->e.expsid.twoexp);
                bc_code_emit(ctx, BC_OP_STORE_SUBSTR, 2, flags | BC_FILE_SLICE, id, 0, 0);
            }
        }
    }
    if (file)
        bc_code_emit(ctx, BC_OP_IO_END, 0, 0, 0, 0, 0);
}

PRIVATE void bc_compile_sys_stat_line(struct bc_ctx *ctx,
                                      struct comal_line *line) {
    struct exp_list *arg = line->lc.exproot;
    struct id_rec *cmd;

    if (!arg)
        run_error(COMPILE_ERR, "SYS statement without command");

    cmd = exp_of_id(arg->exp);

    if (!cmd)
        run_error(COMPILE_ERR,
                  "SYS command must be a static identifier for bytecode");

    if (strcmp(cmd->id_name, "assert") == 0) {
        for (arg = arg->next; arg; arg = arg->next) {
            bc_compile_expression(ctx, arg->exp);
            bc_code_emit(ctx, BC_OP_ASSERT, 0, 0, 0, 0, 0);
        }
        return;
    }

    if (strcmp(cmd->id_name, "env_changed") == 0 && arg->next && !arg->next->next) {
        bc_compile_expression(ctx, arg->next->exp);
        bc_code_emit(ctx, BC_OP_ENV_CHANGED, 0, 0, 0, 0, 0);
        return;
    }

    {
        unsigned long count = nr_items((struct my_list *)arg->next);
        unsigned long option = BC_NONE_IDX;
        int value = ext_string_command(cmd->id_name) || !strcmp(cmd->id_name, "memdump");
        if (value && count == 1)
            bc_compile_expression(ctx, arg->next->exp);
        else if (count) {
            struct expression *e = bc_strip_exp_wrapper(arg->next->exp);
            if (e->optype == T_ID && !e->e.expid.exproot)
                option = bc_id_index(ctx, e->e.expid.id);
        }
        bc_code_emit(ctx, BC_OP_SYS_STAT, 3, 0, bc_id_index(ctx, cmd), count, option);
    }
}

PRIVATE void bc_compile_dim_line(struct bc_ctx *ctx, struct comal_line *line) {
    struct dim_list *dim;
    struct dim_ension *d;
    unsigned long id_idx;
    unsigned long nr_dims;
    unsigned long dimbottom_idx = bc_const_index_int(ctx, DEFAULT_DIMBOTTOM);
    unsigned long strlen_idx = bc_const_index_int(ctx, DEFAULT_STRLEN);

    for (dim = line->lc.dimroot; dim; dim = dim->next) {
        id_idx = bc_id_index(ctx, dim->id);
        nr_dims = 0;

        for (d = dim->dimensionroot; d; d = d->next) {
            if (d->bottom)
                bc_compile_expression(ctx, d->bottom);
            else
                bc_code_emit(ctx, BC_OP_PUSH_CONST, 1, 0, dimbottom_idx, 0, 0);

            bc_compile_expression(ctx, d->top);
            nr_dims++;
        }

        if (dim->strlen)
            bc_compile_expression(ctx, dim->strlen);
        else
            bc_code_emit(ctx, BC_OP_PUSH_CONST, 1, 0, strlen_idx, 0, 0);

        bc_code_emit(ctx, BC_OP_DIM, 3, 0, id_idx, nr_dims,
                     (unsigned long) line->cmd);
    }
}

PRIVATE void bc_compile_range(struct bc_ctx *ctx, unsigned long start,
                              unsigned long end);

PRIVATE void bc_compile_for(struct bc_ctx *ctx, struct comal_line *line,
                            unsigned long line_idx) {
    struct for_rec *f = &line->lc.forrec;
    struct id_rec *loop_id;
    enum VAL_TYPE ltype;
    unsigned long loop_idx;
    unsigned long to_idx;
    unsigned long step_idx;
    unsigned long one_idx;
    unsigned long zero_idx;
    unsigned long loop_pc;
    unsigned long jpos;
    unsigned long jend_neg;
    unsigned long jskip_neg;
    unsigned long jend_pos;
    unsigned long body_pc;
    unsigned long end_pc;
    unsigned long end_idx = ctx->lines[line_idx].lineptr_idx;

    if (!f->stat && (end_idx == BC_NONE_IDX || ctx->lines[end_idx].cmd != endforSYM))
        run_error(COMPILE_ERR, "Malformed FOR block in program");

    loop_id = bc_lval_simple_id(f->lval);
    ltype = loop_id->type;

    if (ltype == V_STRING)
        run_error(COMPILE_ERR, "FOR loop variable must be numeric");

    loop_idx = bc_id_index(ctx, loop_id);
    to_idx = ctx->current->nr_temps++;
    step_idx = ctx->current->nr_temps++;
    one_idx = bc_const_index_one_for_type(ctx, ltype);
    zero_idx = bc_const_index_zero_for_type(ctx, ltype);

    bc_code_emit(ctx, BC_OP_FOR_VAR, 1, 0, loop_idx, 0, 0);
    bc_compile_expression(ctx, f->from);
    bc_code_emit(ctx, BC_OP_STORE_SYM, 1, 0, loop_idx, 0, 0);
    bc_compile_expression(ctx, f->to);
    bc_code_emit(ctx, BC_OP_FOR_LIMIT, 2, 0, to_idx, loop_idx, 0);

    if (f->step)
        bc_compile_expression(ctx, f->step);
    else
        bc_code_emit(ctx, BC_OP_PUSH_CONST, 1, 0, one_idx, 0, 0);

    if (f->mode == downtoSYM)
        bc_code_emit(ctx, BC_OP_NEG, 0, 0, 0, 0, 0);

    bc_code_emit(ctx, BC_OP_FOR_STEP, 2, 0, step_idx, loop_idx, 0);

    loop_pc = ctx->nr_code;
    bc_code_emit(ctx, BC_OP_LOAD_TEMP, 1, 0, step_idx, 0, 0);
    bc_code_emit(ctx, BC_OP_PUSH_CONST, 1, 0, zero_idx, 0, 0);
    bc_code_emit(ctx, BC_OP_GT, 0, 0, 0, 0, 0);
    jpos = bc_code_emit(ctx, BC_OP_JMP_T, 1, 0, 0, 0, 0);

    bc_code_emit(ctx, BC_OP_LOAD_SYM, 1, 0, loop_idx, 0, 0);
    bc_code_emit(ctx, BC_OP_LOAD_TEMP, 1, 0, to_idx, 0, 0);
    bc_code_emit(ctx, BC_OP_LT, 0, 0, 0, 0, 0);
    jend_neg = bc_code_emit(ctx, BC_OP_JMP_T, 1, 0, 0, 0, 0);
    jskip_neg = bc_code_emit(ctx, BC_OP_JMP, 1, 0, 0, 0, 0);

    bc_code_patch_target(ctx, jpos, ctx->nr_code);
    bc_code_emit(ctx, BC_OP_LOAD_SYM, 1, 0, loop_idx, 0, 0);
    bc_code_emit(ctx, BC_OP_LOAD_TEMP, 1, 0, to_idx, 0, 0);
    bc_code_emit(ctx, BC_OP_GT, 0, 0, 0, 0, 0);
    jend_pos = bc_code_emit(ctx, BC_OP_JMP_T, 1, 0, 0, 0, 0);

    body_pc = ctx->nr_code;
    bc_code_patch_target(ctx, jskip_neg, body_pc);
    if (f->stat)
        bc_compile_inline_stmt(ctx, f->stat, line_idx);
    else
        bc_compile_range(ctx, line_idx + 1, end_idx);
    bc_code_emit(ctx, BC_OP_LOAD_SYM, 1, 0, loop_idx, 0, 0);
    bc_code_emit(ctx, BC_OP_LOAD_TEMP, 1, 0, step_idx, 0, 0);
    bc_code_emit(ctx, BC_OP_ADD, 0, 0, 0, 0, 0);
    bc_code_emit(ctx, BC_OP_STORE_SYM, 1, 0, loop_idx, 0, 0);
    bc_code_emit(ctx, BC_OP_JMP, 1, 0, loop_pc, 0, 0);

    end_pc = ctx->nr_code;
    bc_code_patch_target(ctx, jend_neg, end_pc);
    bc_code_patch_target(ctx, jend_pos, end_pc);
}

PRIVATE void bc_compile_simple_stmt(struct bc_ctx *ctx, struct comal_line *line,
                                    unsigned long line_idx, int emit_line) {
    unsigned long jfalse;
    unsigned long loop_pc;
    unsigned long depth;

    if (!bc_stmt_supported(line, line->ld == NULL)) {
        if (line->ld)
            run_error(COMPILE_ERR,
                      "Bytecode compiler does not yet support %s at line %ld",
                      lex_sym(line->cmd), line->ld->lineno);
        else
            run_error(COMPILE_ERR,
                      "Bytecode compiler does not yet support short-form %s",
                      lex_sym(line->cmd));
    }

    switch (line->cmd) {
        case 0:
        case idSYM:
        case dataSYM:
        case nullSYM:
        case useSYM:
        case exportSYM:
        case elifSYM:
        case elseSYM:
        case endifSYM:
        case endwhileSYM:
        case untilSYM:
        case endforSYM:
        case whenSYM:
        case otherwiseSYM:
        case endcaseSYM:
        case handlerSYM:
        case endtrapSYM:
        case moduleSYM:
        case endmoduleSYM:
        case procSYM:
        case funcSYM:
        case endprocSYM:
        case endfuncSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            return;

        case dimSYM:
        case localSYM:
        case staticSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_compile_dim_line(ctx, line);
            return;

        case printSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_compile_print_line(ctx, line);
            return;

        case sysSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_compile_sys_stat_line(ctx, line);
            return;

        case becomesSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_compile_assign_line(ctx, line);
            return;

        case endSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_code_emit(ctx, BC_OP_END, 0, 0, 0, 0, 0);
            return;

        case stopSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            if (line->lc.exp) {
                bc_compile_expression(ctx, line->lc.exp);
                bc_code_emit(ctx, BC_OP_STOP, 1, 0, 1, 0, 0);
            } else
                bc_code_emit(ctx, BC_OP_STOP, 1, 0, 0, 0, 0);

            return;

        case runSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_code_emit(ctx, BC_OP_CHECK_RUN, 0, 0, 0, 0, 0);
            bc_compile_expression(ctx, line->lc.exp);
            bc_code_emit(ctx, BC_OP_RUN, 0, 0, 0, 0, 0);
            return;

        case ifSYM:
            if (!line->lc.ifwhilerec.stat)
                run_error(COMPILE_ERR,
                          "Malformed IF statement for bytecode lowering");

            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_compile_expression(ctx, line->lc.ifwhilerec.exp);
            jfalse = bc_code_emit(ctx, BC_OP_JMP_F, 1, 0, 0, 0, 0);
            bc_compile_inline_stmt(ctx, line->lc.ifwhilerec.stat, line_idx);
            bc_code_patch_target(ctx, jfalse, ctx->nr_code);
            return;

        case whileSYM:
            if (!line->lc.ifwhilerec.stat)
                run_error(COMPILE_ERR,
                          "Malformed WHILE statement for bytecode lowering");

            loop_pc = ctx->nr_code;

            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_compile_expression(ctx, line->lc.ifwhilerec.exp);
            jfalse = bc_code_emit(ctx, BC_OP_JMP_F, 1, 0, 0, 0, 0);
            bc_compile_inline_stmt(ctx, line->lc.ifwhilerec.stat, line_idx);
            bc_code_emit(ctx, BC_OP_JMP, 1, 0, loop_pc, 0, 0);
            bc_code_patch_target(ctx, jfalse, ctx->nr_code);
            return;

        case repeatSYM:
            if (!line->lc.ifwhilerec.exp || !line->lc.ifwhilerec.stat)
                run_error(COMPILE_ERR,
                          "Malformed REPEAT/UNTIL statement for bytecode lowering");

            loop_pc = ctx->nr_code;

            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_compile_inline_stmt(ctx, line->lc.ifwhilerec.stat, line_idx);
            bc_compile_expression(ctx, line->lc.ifwhilerec.exp);
            bc_code_emit(ctx, BC_OP_JMP_F, 1, 0, loop_pc, 0, 0);
            return;

        case forSYM:
            if (!line->lc.forrec.stat)
                run_error(COMPILE_ERR,
                          "Malformed FOR statement for bytecode lowering");

            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_compile_for(ctx, line, line_idx);
            return;

        case exitSYM:
            if (!ctx->nr_loop_scopes)
                run_error(COMPILE_ERR, "EXIT outside LOOP");

            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            if (line->lc.exp) {
                bc_compile_expression(ctx, line->lc.exp);
                jfalse = bc_code_emit(ctx, BC_OP_JMP_F, 1, 0, 0, 0, 0);
            }
            /* EXIT crosses the lexical ENDTRAPs inside this LOOP only. */
            for (depth = ctx->trap_depth;
                 depth > ctx->loop_scopes[ctx->nr_loop_scopes - 1].trap_depth;
                 depth--)
                bc_code_emit(ctx, BC_OP_TRAP_END, 0, 0, 0, 0, 0);
            loop_pc = bc_code_emit(ctx, BC_OP_JMP, 1, 0, 0, 0, 0);
            bc_ctx_add_loop_exit(ctx, loop_pc);
            if (line->lc.exp)
                bc_code_patch_target(ctx, jfalse, ctx->nr_code);

            return;

        case trapSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);
            bc_code_emit(ctx, BC_OP_TRAP_ESC, 1, 0, line->lc.traprec.esc == plusSYM, 0, 0);
            return;

        case retrySYM:
            if (!ctx->nr_retry_scopes)
                run_error(COMPILE_ERR, "RETRY outside HANDLER");

            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_code_emit(ctx, BC_OP_RETRY, 1, 0,
                         ctx->retry_arm_pcs[ctx->nr_retry_scopes - 1], 0, 0);
            return;

        case execSYM: {
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_compile_call(ctx, line->lc.exp, procSYM);
            return;
        }

        case returnSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            if (line->lc.exp)
                bc_compile_expression(ctx, line->lc.exp);
            bc_code_emit(ctx, line->lc.exp ? BC_OP_RET_VALUE : BC_OP_RET,
                         0, 0, 0, 0, 0);
            return;

        case importSYM: {
            struct import_list *item;
            struct id_rec *source = line->lc.importrec.id;
            unsigned long from = source ? bc_id_index(ctx, source) : BC_NONE_IDX;

            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);
            for (item = line->lc.importrec.importroot; item; item = item->next)
                bc_code_emit(ctx, BC_OP_IMPORT, 2, item->array != 0,
                             bc_id_index(ctx, item->id), from, 0);
            return;
        }

        case openSYM: {
            struct open_rec *o = &line->lc.openrec;
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);
            bc_compile_expression(ctx, o->filename);
            bc_compile_expression(ctx, o->filenum);
            bc_code_emit(ctx, BC_OP_CHECK_OPEN, 0, 0, 0, 0, 0);
            if (o->type == randomSYM)
                bc_compile_expression(ctx, o->reclen);
            bc_code_emit(ctx, BC_OP_OPEN, 1, o->type == randomSYM && o->read_only, o->type, 0, 0);
            return;
        }
        case closeSYM: {
            struct exp_list *item = line->lc.exproot;
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);
            if (!item)
                bc_code_emit(ctx, BC_OP_CLOSE, 0, 1, 0, 0, 0);
            for (; item; item = item->next) {
                bc_compile_expression(ctx, item->exp);
                bc_code_emit(ctx, BC_OP_CLOSE, 0, 0, 0, 0, 0);
            }
            return;
        }
        case select_inputSYM:
        case select_outputSYM: {
            unsigned int op = line->cmd == select_inputSYM ? BC_OP_SELECT_IN : BC_OP_SELECT_OUT;
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);
            bc_code_emit(ctx, op, 0, 0, 0, 0, 0);
            bc_compile_expression(ctx, line->lc.exp);
            bc_code_emit(ctx, op, 0, 1, 0, 0, 0);
            return;
        }
        case inputSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);
            bc_compile_input(ctx, line);
            return;

        case readSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);
            bc_compile_read(ctx, line);
            return;

        case writeSYM: {
            struct exp_list *item;
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);
            bc_compile_file(ctx, &line->lc.writerec.twoexp, 1);
            for (item = line->lc.writerec.exproot; item; item = item->next) {
                bc_compile_expression(ctx, item->exp);
                bc_code_emit(ctx, BC_OP_WRITE, 0, 0, 0, 0, 0);
            }
            bc_code_emit(ctx, BC_OP_IO_END, 0, 0, 0, 0, 0);
            return;
        }
        case restoreSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);
            bc_code_emit(ctx, BC_OP_RESTORE, 1, 0,
                         line->lineptr ? line->lineptr->ld->lineno : 0, 0, 0);
            return;

        case osSYM:
        case delSYM:
        case chdirSYM:
        case mkdirSYM:
        case rmdirSYM:
        case unitSYM:
        case dirSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            if (line->lc.exp)
                bc_compile_expression(ctx, line->lc.exp);
            bc_code_emit(ctx, BC_OP_SYS_FILE, 1, line->lc.exp != NULL, line->cmd, 0, 0);
            return;

        case traceSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_code_emit(ctx, BC_OP_TRACE, 0, 0,
                         (unsigned long) (strcmp(exp_cmd(line->lc.exp), "on") == 0),
                         0, 0);
            return;

        case pageSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_code_emit(ctx, BC_OP_PAGE, 0, 0, 0, 0, 0);
            return;

        case copySYM:
        case cursorSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);
            bc_compile_expression(ctx, line->lc.twoexp.exp1);
            bc_compile_expression(ctx, line->lc.twoexp.exp2);
            bc_code_emit(ctx, line->cmd == copySYM ? BC_OP_COPY : BC_OP_CURSOR, 0, 0, 0, 0, 0);
            return;

        default:
            if (line->ld)
                run_error(COMPILE_ERR,
                          "Bytecode compiler does not yet support %s at line %ld",
                          lex_sym(line->cmd), line->ld->lineno);
            else
                run_error(COMPILE_ERR,
                          "Bytecode compiler does not yet support short-form %s",
                          lex_sym(line->cmd));
    }
}

PRIVATE void bc_compile_inline_stmt(struct bc_ctx *ctx, struct comal_line *line,
                                    unsigned long parent_line_idx) {
    bc_compile_simple_stmt(ctx, line, parent_line_idx, 0);
}

PRIVATE void bc_compile_if_block(struct bc_ctx *ctx, unsigned long if_idx,
                                 unsigned long end, unsigned long *next_idx) {
    unsigned long tmp;
    unsigned long cond_count = 1;
    unsigned long else_idx = BC_NONE_IDX;
    unsigned long endif_idx;
    unsigned long *conds;
    unsigned long *test_pcs;
    unsigned long *false_jmps;
    unsigned long *end_jmps;
    unsigned long k;
    unsigned long body_start;
    unsigned long body_end;
    unsigned long else_body_pc = BC_NONE_IDX;
    unsigned long end_pc;

    (void) end;

    tmp = ctx->lines[if_idx].lineptr_idx;

    if (tmp == BC_NONE_IDX)
        run_error(COMPILE_ERR, "Malformed IF block in program");

    while (tmp != BC_NONE_IDX && ctx->lines[tmp].cmd == elifSYM) {
        cond_count++;
        tmp = ctx->lines[tmp].lineptr_idx;
    }

    if (tmp == BC_NONE_IDX)
        run_error(COMPILE_ERR, "Malformed IF/ELIF chain in program");

    if (ctx->lines[tmp].cmd == elseSYM) {
        else_idx = tmp;
        endif_idx = ctx->lines[tmp].lineptr_idx;
    } else
        endif_idx = tmp;

    if (endif_idx == BC_NONE_IDX || ctx->lines[endif_idx].cmd != endifSYM)
        run_error(COMPILE_ERR, "Malformed IF block terminator in program");

    conds = (unsigned long *) calloc(cond_count, sizeof(unsigned long));
    test_pcs = (unsigned long *) calloc(cond_count, sizeof(unsigned long));
    false_jmps = (unsigned long *) calloc(cond_count, sizeof(unsigned long));
    end_jmps = (unsigned long *) calloc(cond_count, sizeof(unsigned long));

    if (!conds || !test_pcs || !false_jmps || !end_jmps)
        run_error(COMPILE_ERR, "Out of memory while compiling IF block");

    conds[0] = if_idx;
    tmp = ctx->lines[if_idx].lineptr_idx;

    for (k = 1; k < cond_count; k++) {
        conds[k] = tmp;
        tmp = ctx->lines[tmp].lineptr_idx;
    }

    for (k = 0; k < cond_count; k++) {
        struct comal_line *line = ctx->lines[conds[k]].line;
        struct expression *cond_exp = (k == 0) ? line->lc.ifwhilerec.exp : line->lc.exp;

        test_pcs[k] = ctx->nr_code;
        bc_emit_line_instr(ctx, conds[k]);
        bc_compile_expression(ctx, cond_exp);
        false_jmps[k] = bc_code_emit(ctx, BC_OP_JMP_F, 1, 0, 0, 0, 0);

        body_start = conds[k] + 1;

        if (k + 1 < cond_count)
            body_end = conds[k + 1];
        else if (else_idx != BC_NONE_IDX)
            body_end = else_idx;
        else
            body_end = endif_idx;

        bc_compile_range(ctx, body_start, body_end);
        end_jmps[k] = bc_code_emit(ctx, BC_OP_JMP, 1, 0, 0, 0, 0);
    }

    if (else_idx != BC_NONE_IDX) {
        else_body_pc = ctx->nr_code;
        bc_compile_range(ctx, else_idx + 1, endif_idx);
    }

    end_pc = ctx->nr_code;

    for (k = 0; k + 1 < cond_count; k++)
        bc_code_patch_target(ctx, false_jmps[k], test_pcs[k + 1]);

    bc_code_patch_target(ctx, false_jmps[cond_count - 1],
                         else_idx != BC_NONE_IDX ? else_body_pc : end_pc);

    for (k = 0; k < cond_count; k++)
        bc_code_patch_target(ctx, end_jmps[k], end_pc);

    free(conds);
    free(test_pcs);
    free(false_jmps);
    free(end_jmps);
    *next_idx = endif_idx + 1;
}

PRIVATE void bc_compile_while_block(struct bc_ctx *ctx, unsigned long while_idx,
                                    unsigned long *next_idx) {
    unsigned long end_idx = ctx->lines[while_idx].lineptr_idx;
    unsigned long loop_pc;
    unsigned long jfalse;

    if (end_idx == BC_NONE_IDX || ctx->lines[end_idx].cmd != endwhileSYM)
        run_error(COMPILE_ERR, "Malformed WHILE block in program");

    loop_pc = ctx->nr_code;
    bc_emit_line_instr(ctx, while_idx);
    bc_compile_expression(ctx, ctx->lines[while_idx].line->lc.ifwhilerec.exp);
    jfalse = bc_code_emit(ctx, BC_OP_JMP_F, 1, 0, 0, 0, 0);
    bc_compile_range(ctx, while_idx + 1, end_idx);
    bc_code_emit(ctx, BC_OP_JMP, 1, 0, loop_pc, 0, 0);
    bc_code_patch_target(ctx, jfalse, ctx->nr_code);
    *next_idx = end_idx + 1;
}

PRIVATE void bc_compile_repeat_block(struct bc_ctx *ctx, unsigned long rep_idx,
                                     unsigned long *next_idx) {
    unsigned long until_idx = ctx->lines[rep_idx].lineptr_idx;
    unsigned long loop_pc = ctx->nr_code;

    if (until_idx == BC_NONE_IDX || ctx->lines[until_idx].cmd != untilSYM)
        run_error(COMPILE_ERR, "Malformed REPEAT block in program");

    bc_emit_line_instr(ctx, rep_idx);
    bc_compile_range(ctx, rep_idx + 1, until_idx);
    bc_emit_line_instr(ctx, until_idx);
    bc_compile_expression(ctx, ctx->lines[until_idx].line->lc.exp);
    bc_code_emit(ctx, BC_OP_JMP_F, 1, 0, loop_pc, 0, 0);
    *next_idx = until_idx + 1;
}

PRIVATE void bc_compile_loop_block(struct bc_ctx *ctx, unsigned long loop_idx,
                                   unsigned long *next_idx) {
    unsigned long end_idx = ctx->lines[loop_idx].lineptr_idx;
    unsigned long loop_pc;
    unsigned long end_pc;

    if (end_idx == BC_NONE_IDX || ctx->lines[end_idx].cmd != endloopSYM)
        run_error(COMPILE_ERR, "Malformed LOOP block in program");

    bc_emit_line_instr(ctx, loop_idx);
    loop_pc = ctx->nr_code;
    bc_ctx_push_loop_scope(ctx);
    bc_compile_range(ctx, loop_idx + 1, end_idx);
    bc_code_emit(ctx, BC_OP_JMP, 1, 0, loop_pc, 0, 0);
    end_pc = ctx->nr_code;
    bc_ctx_pop_loop_scope(ctx, end_pc);
    *next_idx = end_idx + 1;
}

PRIVATE void bc_compile_procfunc_block(struct bc_ctx *ctx,
                                       unsigned long pf_idx,
                                       unsigned long *next_idx) {
    struct comal_line *line = ctx->lines[pf_idx].line;
    unsigned long end_idx;
    int end_cmd;

    if (line->lc.pfrec.external) {
        bc_emit_line_instr(ctx, pf_idx);
        *next_idx = pf_idx + 1;
        return;
    }

    end_cmd = (line->cmd == procSYM) ? endprocSYM : endfuncSYM;
    end_idx = ctx->lines[pf_idx].lineptr_idx;

    if (end_idx == BC_NONE_IDX || ctx->lines[end_idx].cmd != end_cmd)
        run_error(COMPILE_ERR, "Malformed %s block in program",
                  line->cmd == procSYM ? "PROC" : "FUNC");

    bc_emit_line_instr(ctx, pf_idx);
    *next_idx = end_idx + 1;
}

PRIVATE void bc_compile_trap_block(struct bc_ctx *ctx, unsigned long trap_idx,
                                   unsigned long *next_idx) {
    unsigned long close_idx = ctx->lines[trap_idx].lineptr_idx;
    unsigned long handler_idx = BC_NONE_IDX;
    unsigned long end_idx;
    unsigned long enter_pc;
    unsigned long arm_pc;
    unsigned long jskip_handler = BC_NONE_IDX;
    unsigned long handler_pc = BC_NONE_IDX;
    unsigned long trap_end_pc;

    if (close_idx == BC_NONE_IDX)
        run_error(COMPILE_ERR, "Malformed TRAP block in program");

    if (ctx->lines[close_idx].cmd == handlerSYM) {
        handler_idx = close_idx;
        end_idx = ctx->lines[handler_idx].lineptr_idx;
    } else
        end_idx = close_idx;

    if (end_idx == BC_NONE_IDX || ctx->lines[end_idx].cmd != endtrapSYM)
        run_error(COMPILE_ERR, "Malformed TRAP block terminator in program");

    bc_emit_line_instr(ctx, trap_idx);
    enter_pc = bc_code_emit(ctx, BC_OP_TRAP_ENTER, 3, 0,
                            BC_NONE_IDX, BC_NONE_IDX, BC_NONE_IDX);
    arm_pc = bc_code_emit(ctx, BC_OP_TRAP_ARM, 0, 0, 0, 0, 0);
    ctx->trap_depth++;
    bc_compile_range(ctx, trap_idx + 1, handler_idx != BC_NONE_IDX ? handler_idx : end_idx);
    bc_code_emit(ctx, BC_OP_TRAP_DISARM, 0, 0, 0, 0, 0);

    if (handler_idx != BC_NONE_IDX)
        jskip_handler = bc_code_emit(ctx, BC_OP_JMP, 1, 0, 0, 0, 0);

    if (handler_idx != BC_NONE_IDX) {
        handler_pc = ctx->nr_code;
        bc_ctx_push_retry_scope(ctx, arm_pc);
        bc_compile_range(ctx, handler_idx + 1, end_idx);
        bc_ctx_pop_retry_scope(ctx);
    }

    ctx->trap_depth--;
    trap_end_pc = ctx->nr_code;
    bc_code_emit(ctx, BC_OP_TRAP_END, 0, 0, 0, 0, 0);

    if (jskip_handler != BC_NONE_IDX)
        bc_code_patch_target(ctx, jskip_handler, trap_end_pc);

    if (enter_pc >= ctx->nr_code)
        run_error(COMPILE_ERR, "Internal compiler error: TRAP patch out of range");

    ctx->code[enter_pc].op0 = handler_pc;
    ctx->code[enter_pc].op1 = trap_end_pc;
    ctx->code[enter_pc].op2 = arm_pc;
    *next_idx = end_idx + 1;
}

PRIVATE int bc_if_long_supported(struct bc_ctx *ctx, unsigned long if_idx) {
    unsigned long walk = ctx->lines[if_idx].lineptr_idx;

    if (!bc_expr_supported(ctx->lines[if_idx].line->lc.ifwhilerec.exp))
        return 0;

    if (walk == BC_NONE_IDX)
        return 0;

    while (walk != BC_NONE_IDX && ctx->lines[walk].cmd == elifSYM) {
        if (!bc_expr_supported(ctx->lines[walk].line->lc.exp))
            return 0;

        walk = ctx->lines[walk].lineptr_idx;
    }

    if (walk == BC_NONE_IDX)
        return 0;

    if (ctx->lines[walk].cmd == elseSYM)
        walk = ctx->lines[walk].lineptr_idx;

    return walk != BC_NONE_IDX && ctx->lines[walk].cmd == endifSYM;
}

PRIVATE int bc_while_long_supported(struct bc_ctx *ctx, unsigned long while_idx) {
    unsigned long end_idx = ctx->lines[while_idx].lineptr_idx;

    if (!bc_expr_supported(ctx->lines[while_idx].line->lc.ifwhilerec.exp))
        return 0;

    return end_idx != BC_NONE_IDX && ctx->lines[end_idx].cmd == endwhileSYM;
}

PRIVATE int bc_repeat_long_supported(struct bc_ctx *ctx, unsigned long rep_idx) {
    unsigned long until_idx = ctx->lines[rep_idx].lineptr_idx;

    if (until_idx == BC_NONE_IDX || ctx->lines[until_idx].cmd != untilSYM)
        return 0;

    return bc_expr_supported(ctx->lines[until_idx].line->lc.exp);
}

PRIVATE int bc_loop_long_supported(struct bc_ctx *ctx, unsigned long loop_idx) {
    unsigned long end_idx = ctx->lines[loop_idx].lineptr_idx;

    return end_idx != BC_NONE_IDX && ctx->lines[end_idx].cmd == endloopSYM;
}

PRIVATE int bc_procfunc_long_supported(struct bc_ctx *ctx,
                                       unsigned long pf_idx) {
    struct comal_line *line = ctx->lines[pf_idx].line;
    unsigned long end_idx;
    int end_cmd;

    if (line->lc.pfrec.external)
        return 1;

    end_cmd = (line->cmd == procSYM) ? endprocSYM : endfuncSYM;
    end_idx = ctx->lines[pf_idx].lineptr_idx;

    return end_idx != BC_NONE_IDX && ctx->lines[end_idx].cmd == end_cmd;
}

PRIVATE int bc_module_long_supported(struct bc_ctx *ctx,
                                     unsigned long module_idx) {
    unsigned long end_idx = ctx->lines[module_idx].lineptr_idx;

    return end_idx != BC_NONE_IDX && ctx->lines[end_idx].cmd == endmoduleSYM;
}

PRIVATE void bc_compile_module_block(struct bc_ctx *ctx,
                                     unsigned long module_idx,
                                     unsigned long *next_idx) {
    unsigned long end_idx = ctx->lines[module_idx].lineptr_idx;

    if (end_idx == BC_NONE_IDX || ctx->lines[end_idx].cmd != endmoduleSYM)
        run_error(COMPILE_ERR, "Malformed MODULE block in program");

    bc_emit_line_instr(ctx, module_idx);
    *next_idx = end_idx + 1;
}

PRIVATE int bc_trap_long_supported(struct bc_ctx *ctx, unsigned long trap_idx) {
    unsigned long close_idx;
    unsigned long end_idx;
    struct comal_line *line = ctx->lines[trap_idx].line;

    if (line->lc.traprec.esc)
        return 0;

    close_idx = ctx->lines[trap_idx].lineptr_idx;

    if (close_idx == BC_NONE_IDX)
        return 0;

    if (ctx->lines[close_idx].cmd == handlerSYM)
        end_idx = ctx->lines[close_idx].lineptr_idx;
    else
        end_idx = close_idx;

    return end_idx != BC_NONE_IDX && ctx->lines[end_idx].cmd == endtrapSYM;
}

PRIVATE int bc_case_when_op_supported(int op) {
    return bc_binary_opcode(op) != 0;
}

PRIVATE int bc_case_long_supported(struct bc_ctx *ctx, unsigned long case_idx) {
    unsigned long walk = ctx->lines[case_idx].lineptr_idx;
    struct comal_line *line = ctx->lines[case_idx].line;

    if (!line->lc.exp || !bc_expr_supported(line->lc.exp))
        return 0;

    if (walk == BC_NONE_IDX || ctx->lines[walk].cmd != whenSYM)
        return 0;

    while (walk != BC_NONE_IDX && ctx->lines[walk].cmd == whenSYM) {
        struct when_list *when = ctx->lines[walk].line->lc.whenroot;

        if (!when)
            return 0;

        while (when) {
            if (!bc_case_when_op_supported(when->op)
                || !bc_expr_supported(when->exp))
                return 0;

            when = when->next;
        }

        walk = ctx->lines[walk].lineptr_idx;
    }

    if (walk == BC_NONE_IDX)
        return 0;

    if (ctx->lines[walk].cmd == otherwiseSYM)
        walk = ctx->lines[walk].lineptr_idx;

    return walk != BC_NONE_IDX && ctx->lines[walk].cmd == endcaseSYM;
}

PRIVATE void bc_compile_case_block(struct bc_ctx *ctx, unsigned long case_idx,
                                   unsigned long *next_idx) {
    unsigned long walk;
    unsigned long end_idx;
    unsigned long otherwise_idx = BC_NONE_IDX;
    unsigned long *end_jmps = NULL;
    unsigned long nr_end_jmps = 0;
    unsigned long cap_end_jmps = 0;
    unsigned long k;

    walk = ctx->lines[case_idx].lineptr_idx;

    while (walk != BC_NONE_IDX && ctx->lines[walk].cmd == whenSYM)
        walk = ctx->lines[walk].lineptr_idx;

    if (walk == BC_NONE_IDX)
        run_error(COMPILE_ERR, "Malformed CASE block in program");

    if (ctx->lines[walk].cmd == otherwiseSYM) {
        otherwise_idx = walk;
        end_idx = ctx->lines[walk].lineptr_idx;
    } else
        end_idx = walk;

    if (end_idx == BC_NONE_IDX || ctx->lines[end_idx].cmd != endcaseSYM)
        run_error(COMPILE_ERR, "Malformed CASE block terminator in program");

    bc_emit_line_instr(ctx, case_idx);
    bc_compile_expression(ctx, ctx->lines[case_idx].line->lc.exp);

    walk = ctx->lines[case_idx].lineptr_idx;

    while (walk != BC_NONE_IDX && ctx->lines[walk].cmd == whenSYM) {
        struct when_list *when = ctx->lines[walk].line->lc.whenroot;
        unsigned long clause_end = ctx->lines[walk].lineptr_idx;
        unsigned long jnext;
        unsigned long *true_jmps = NULL;
        unsigned long nr_true_jmps = 0;
        unsigned long cap_true_jmps = 0;
        unsigned long body_pc;
        unsigned long jend;

        bc_emit_line_instr(ctx, walk);

        while (when) {
            if (nr_true_jmps == cap_true_jmps) {
                unsigned long ncap = cap_true_jmps ? cap_true_jmps * 2 : 4;
                unsigned long *nj = (unsigned long *) realloc(true_jmps,
                                                              ncap * sizeof(unsigned long));

                if (!nj)
                    run_error(COMPILE_ERR, "Out of memory while compiling CASE block");

                true_jmps = nj;
                cap_true_jmps = ncap;
            }

            bc_code_emit(ctx, BC_OP_DUP, 0, 0, 0, 0, 0);
            bc_compile_expression(ctx, when->exp);
            bc_code_emit(ctx, bc_binary_opcode(when->op), 0, 0, 0, 0, 0);
            true_jmps[nr_true_jmps++] =
                    bc_code_emit(ctx, BC_OP_JMP_T, 1, 0, 0, 0, 0);
            when = when->next;
        }

        jnext = bc_code_emit(ctx, BC_OP_JMP, 1, 0, 0, 0, 0);
        body_pc = ctx->nr_code;

        for (k = 0; k < nr_true_jmps; k++)
            bc_code_patch_target(ctx, true_jmps[k], body_pc);

        free(true_jmps);
        true_jmps = NULL;

        bc_code_emit(ctx, BC_OP_POP, 0, 0, 0, 0, 0);
        bc_compile_range(ctx, walk + 1, clause_end);
        jend = bc_code_emit(ctx, BC_OP_JMP, 1, 0, 0, 0, 0);

        if (nr_end_jmps == cap_end_jmps) {
            unsigned long ncap = cap_end_jmps ? cap_end_jmps * 2 : 4;
            unsigned long *nj = (unsigned long *) realloc(end_jmps,
                                                          ncap * sizeof(unsigned long));

            if (!nj)
                run_error(COMPILE_ERR, "Out of memory while compiling CASE block");

            end_jmps = nj;
            cap_end_jmps = ncap;
        }

        end_jmps[nr_end_jmps++] = jend;
        bc_code_patch_target(ctx, jnext, ctx->nr_code);
        walk = clause_end;
    }

    if (otherwise_idx != BC_NONE_IDX) {
        bc_emit_line_instr(ctx, otherwise_idx);
        bc_code_emit(ctx, BC_OP_POP, 0, 0, 0, 0, 0);
        bc_compile_range(ctx, otherwise_idx + 1, end_idx);
    } else
        bc_code_emit(ctx, BC_OP_POP, 0, 0, 0, 0, 0);

    for (k = 0; k < nr_end_jmps; k++)
        bc_code_patch_target(ctx, end_jmps[k], ctx->nr_code);

    free(end_jmps);
    *next_idx = end_idx + 1;
}

PRIVATE void bc_compile_range(struct bc_ctx *ctx, unsigned long start,
                              unsigned long end) {
    unsigned long idx = start;

    while (idx < end) {
        struct comal_line *line = ctx->lines[idx].line;

        if (line->cmd == ifSYM && !line->lc.ifwhilerec.stat
            && bc_if_long_supported(ctx, idx))
            bc_compile_if_block(ctx, idx, end, &idx);
        else if (line->cmd == caseSYM && bc_case_long_supported(ctx, idx))
            bc_compile_case_block(ctx, idx, &idx);
        else if (line->cmd == whileSYM && !line->lc.ifwhilerec.stat
                 && bc_while_long_supported(ctx, idx))
            bc_compile_while_block(ctx, idx, &idx);
        else if (line->cmd == loopSYM && bc_loop_long_supported(ctx, idx))
            bc_compile_loop_block(ctx, idx, &idx);
        else if ((line->cmd == procSYM || line->cmd == funcSYM)
                 && bc_procfunc_long_supported(ctx, idx))
            bc_compile_procfunc_block(ctx, idx, &idx);
        else if (line->cmd == moduleSYM && bc_module_long_supported(ctx, idx))
            bc_compile_module_block(ctx, idx, &idx);
        else if (line->cmd == trapSYM && bc_trap_long_supported(ctx, idx))
            bc_compile_trap_block(ctx, idx, &idx);
        else if (line->cmd == repeatSYM && !line->lc.ifwhilerec.exp
                 && bc_repeat_long_supported(ctx, idx))
            bc_compile_repeat_block(ctx, idx, &idx);
        else if (line->cmd == forSYM && !line->lc.forrec.stat
                 && bc_stmt_supported(line, 0)) {
            bc_emit_line_instr(ctx, idx);
            bc_compile_for(ctx, line, idx);
            idx = ctx->lines[idx].lineptr_idx + 1;
        } else {
            bc_compile_simple_stmt(ctx, line, idx, 1);
            idx++;
        }
    }
}

PRIVATE void bc_build_strings(struct bc_section *sec, struct bc_ctx *ctx) {
    unsigned long i;
    unsigned long len;

    bc_buf_put_u32_checked(&sec->buf, ctx->nr_strings, "string count");

    for (i = 0; i < ctx->nr_strings; i++) {
        len = (unsigned long) strlen(ctx->strings[i]);
        bc_buf_put_u32_checked(&sec->buf, len, "string length");
        bc_buf_put(&sec->buf, ctx->strings[i], len);
    }
}

PRIVATE void bc_build_ids(struct bc_section *sec, struct bc_ctx *ctx) {
    unsigned long i;

    bc_buf_put_u32_checked(&sec->buf, ctx->nr_ids, "id count");

    for (i = 0; i < ctx->nr_ids; i++) {
        bc_buf_put_u32_checked(&sec->buf, ctx->ids[i].str_idx, "id string index");
        bc_buf_put_u8(&sec->buf, ctx->ids[i].declared_type);
        bc_buf_put_u8(&sec->buf, ctx->ids[i].flags);
        bc_buf_put_u16(&sec->buf, 0);
    }
}

PRIVATE void bc_build_consts(struct bc_section *sec, struct bc_ctx *ctx) {
    unsigned long i;

    bc_buf_put_u32_checked(&sec->buf, ctx->nr_consts, "const count");

    for (i = 0; i < ctx->nr_consts; i++) {
        bc_buf_put_u8(&sec->buf, ctx->consts[i].kind);
        bc_buf_put_u8(&sec->buf, 0);
        bc_buf_put_u8(&sec->buf, 0);
        bc_buf_put_u8(&sec->buf, 0);
        bc_buf_put_u32_checked(&sec->buf, ctx->consts[i].str_idx,
                               "const string index");
    }
}

PRIVATE void bc_discover_routines(struct bc_ctx *ctx) {
    struct bc_routine_table *table = &ctx->routines;
    unsigned long i, next = 0;

    table->count = 1;  /* main */
    for (i = 0; i < ctx->nr_lines; i++) {
        struct bc_line *line = &ctx->lines[i];
        if (line->cmd == procSYM || line->cmd == funcSYM || line->cmd == moduleSYM) {
            line->routine_idx = table->count++;
            table->nr_params += nr_items((struct my_list *) line->line->lc.pfrec.parmroot);
        }
    }
    table->items = calloc(table->count, sizeof(*table->items));
    table->params = calloc(table->nr_params ? table->nr_params : 1, sizeof(*table->params));
    if (!table->items || !table->params)
        run_error(COMPILE_ERR, "Out of memory compiling routines");

    table->items[0].id = BC_NONE_IDX;
    table->items[0].parent = BC_NONE_IDX;
    table->items[0].first_param = BC_NONE_IDX;
    for (i = 0; i < ctx->nr_lines; i++) {
        struct bc_line *line = &ctx->lines[i];
        struct proc_func_rec *pf;
        struct parm_list *p;
        struct bc_routine *r;

        if (!line->routine_idx)
            continue;
        r = &table->items[line->routine_idx];
        pf = &line->line->lc.pfrec;
        r->id = bc_id_index(ctx, pf->id);
        r->kind = line->cmd == moduleSYM ? BC_MODULE
                    : line->cmd == procSYM ? BC_PROC : BC_FUNC;
        r->exported = mod_search_routine(pf->id, line->cmd) == line->line;
        if (pf->external)
            r->link = pf->external->dynamic == staticSYM ||
                      (exp_of_string(pf->external->filename) && pf->external->dynamic != dynamicSYM)
                      ? BC_STATIC_LINK : BC_DYNAMIC_LINK;
        r->closed = pf->closed != 0;
        r->parent = bc_routine_index(ctx, pf->fatherproc);
        r->decl_line = line->lineno;
        r->first_param = pf->parmroot ? next : BC_NONE_IDX;
        for (p = pf->parmroot; p; p = p->next) {
            struct bc_param *param = &table->params[next++];
            param->id = bc_id_index(ctx, p->id);
            param->array = p->array != 0;
            switch (p->ref) {
                case 0:       param->mode = BC_VALUE; break;
                case refSYM:  param->mode = BC_REF; break;
                case nameSYM: param->mode = BC_NAME; break;
                case procSYM: param->mode = BC_PROC_PARAM; break;
                case funcSYM: param->mode = BC_FUNC_PARAM; break;
                default: run_error(COMPILE_ERR, "Unknown parameter mode");
            }
            r->param_count++;
        }
    }
}

PRIVATE void bc_build_data(struct bc_section *sec, struct bc_ctx *ctx);

PRIVATE void bc_compile_program(struct bc_ctx *ctx, struct bc_section *data) {
    struct mod_entry *module;
    unsigned long i;

    bc_discover_routines(ctx);
    ctx->current = &ctx->routines.items[0];
    /* The scanner registers used modules in initialization order. */
    for (module = mod_first(); module; module = module->next) {
        unsigned long idx = bc_routine_index(ctx, module->line);
        if (idx)
            bc_code_emit(ctx, BC_OP_RESOLVE, 3, BC_MODULE, ctx->routines.items[idx].id, idx, 0);
    }
    bc_compile_range(ctx, 0, ctx->nr_lines);
    /* Always bind pending branches to a terminator, even after inline END. */
    bc_code_emit(ctx, BC_OP_HALT, 0, 0, 0, 0, 0);
    ctx->late_binding = 1;
    bc_build_data(data, ctx);
    ctx->late_binding = 0;
    ctx->routines.items[0].end = ctx->nr_code;

    for (i = 0; i < ctx->nr_lines; i++) {
        struct bc_line *line = &ctx->lines[i];
        struct bc_routine *r;
        if (!line->routine_idx)
            continue;
        r = &ctx->routines.items[line->routine_idx];
        ctx->declaration = line->line;
        ctx->current = r;
        r->start = ctx->nr_code;
        if (r->link) {
            /* Resolve the filename in the caller before binding any actual. */
            ctx->declaration = line->line->lc.pfrec.fatherproc;
            bc_compile_expression(ctx, line->line->lc.pfrec.external->filename);
            bc_code_emit(ctx, BC_OP_LINK, 0, 0, 0, 0, 0);
            r->end = ctx->nr_code;
            continue;
        }
        bc_compile_range(ctx, i + 1, line->lineptr_idx);
        bc_emit_line_instr(ctx, line->lineptr_idx);
        /* RET without a value in a function raises NORETURN_ERR. */
        bc_code_emit(ctx, BC_OP_RET, 0, 0, 0, 0, 0);
        r->end = ctx->nr_code;
    }
}

PRIVATE void bc_build_routines(struct bc_section *params, struct bc_section *routines,
                               struct bc_ctx *ctx) {
    struct bc_routine_table *table = &ctx->routines;
    struct bc_buf *buf = &routines->buf;
    unsigned long i;

    bc_buf_put_u32_checked(&params->buf, table->nr_params, "parameter count");
    for (i = 0; i < table->nr_params; i++) {
        bc_buf_put_u32_checked(&params->buf, table->params[i].id, "parameter id");
        bc_buf_put_u16(&params->buf, table->params[i].mode);
        bc_buf_put_u16(&params->buf, table->params[i].array);
    }

    bc_buf_put_u32_checked(buf, table->count, "routine count");
    for (i = 0; i < table->count; i++) {
        struct bc_routine *r = &table->items[i];
        bc_buf_put_u32_checked(buf, r->id, "routine id");
        bc_buf_put_u8(buf, r->kind);
        bc_buf_put_u8(buf, r->kind == BC_FUNC ? ctx->ids[r->id].declared_type : 0);
        bc_buf_put_u16(buf, r->closed);
        bc_buf_put_u32_checked(buf, r->parent, "lexical parent");
        bc_buf_put_u32_checked(buf, r->first_param, "first parameter");
        bc_buf_put_u32_checked(buf, r->param_count, "parameter count");
        bc_buf_put_u32_checked(buf, r->start, "code start");
        bc_buf_put_u32_checked(buf, r->end, "code end");
        bc_buf_put_u32(buf, r->exported);
        bc_buf_put_u32(buf, r->link);
        bc_buf_put_u32_checked(buf, r->nr_temps, "numeric temporary count");
        bc_buf_put_u32_checked(buf, r->decl_line, "declaration line");
    }
}

PRIVATE void bc_build_code(struct bc_section *sec, struct bc_ctx *ctx) {
    unsigned long i;

    bc_buf_put_u32_checked(&sec->buf, ctx->nr_code, "instruction count");

    for (i = 0; i < ctx->nr_code; i++)
        bc_emit_instruction(&sec->buf, &ctx->code[i]);
}

/* DATA expressions run at READ time, in the reader's environment. The
 * ranges follow HALT, so reaching the DATA statement has no side effects. */
PRIVATE void bc_build_data(struct bc_section *sec, struct bc_ctx *ctx) {
    struct exp_list *item;
    unsigned long i, count = 0;
    for (i = 0; i < ctx->nr_lines; i++)
        if (ctx->lines[i].cmd == dataSYM)
            count += nr_items((struct my_list *)ctx->lines[i].line->lc.exproot);
    bc_buf_put_u32_checked(&sec->buf, count, "DATA count");
    for (i = 0; i < ctx->nr_lines; i++) {
        if (ctx->lines[i].cmd != dataSYM)
            continue;
        for (item = ctx->lines[i].line->lc.exproot; item; item = item->next) {
            bc_buf_put_u32_checked(&sec->buf, ctx->lines[i].lineno, "DATA line");
            bc_buf_put_u32_checked(&sec->buf, ctx->nr_code, "DATA entry");
            bc_compile_expression(ctx, item->exp);
            bc_code_emit(ctx, BC_OP_ARG_END, 0, 0, 0, 0, 0);
        }
    }
}

PRIVATE void bc_build_linemap(struct bc_section *sec, struct bc_ctx *ctx) {
    unsigned long i;
    unsigned long count = 0;
    unsigned long cmd = 0;
    unsigned long src_idx = BC_NONE_IDX;
    unsigned long line_no = 0;

    for (i = 0; i < ctx->nr_code; i++)
        if (ctx->code[i].opcode == BC_OP_LINE)
            count++;

    bc_buf_put_u32_checked(&sec->buf, count + 1, "linemap count");

    for (i = 0; i < ctx->nr_code; i++) {
        if (ctx->code[i].opcode == BC_OP_LINE) {
            src_idx = ctx->code[i].op1;
            line_no = ctx->code[i].op0;
            cmd = ctx->lines[ctx->code[i].op2].cmd;
        } else if (ctx->code[i].opcode == BC_OP_HALT) {
            /* Main's final HALT now precedes the routine bodies. */
            cmd = endSYM;
        } else
            continue;

        bc_buf_put_u32_checked(&sec->buf, i, "linemap pc");
        bc_buf_put_u32_checked(&sec->buf, line_no, "linemap line");
        bc_buf_put_u32_checked(&sec->buf, cmd, "linemap command");
        bc_buf_put_u32_checked(&sec->buf, src_idx, "linemap source index");
    }
}

PRIVATE void bc_build_srclines(struct bc_section *sec, struct bc_ctx *ctx) {
    unsigned long i;

    bc_buf_put_u32_checked(&sec->buf, ctx->nr_lines, "srcline count");

    for (i = 0; i < ctx->nr_lines; i++)
        bc_buf_put_u32_checked(&sec->buf, ctx->lines[i].src_str_idx,
                               "srcline string index");
}

PRIVATE void bc_put_padding(struct bc_buf *buf, unsigned long nr_bytes) {
    while (nr_bytes--)
        bc_buf_put_u8(buf, 0);
}

PRIVATE void bc_build_image(struct bc_buf *image, struct bc_section *secs,
                            unsigned long nr_secs, unsigned long entry_routine,
                            unsigned long entry_pc) {
    unsigned long i;
    unsigned long pos;
    unsigned long section_table_offset;
    unsigned long cursor;

    section_table_offset = 48;
    pos = section_table_offset + nr_secs * 32;

    for (i = 0; i < nr_secs; i++) {
        pos = bc_align_up(pos, secs[i].align);
        secs[i].offset = pos;

        if (secs[i].buf.size > ULONG_MAX - pos)
            run_error(COMPILE_ERR, "Bytecode image too large");

        pos += secs[i].buf.size;
    }

    bc_buf_init(image);
    bc_buf_put(image, "OCB1", 4);
    bc_buf_put_u16(image, 1);                                    /* major */
    bc_buf_put_u16(image, 4);                                    /* minor */
    bc_buf_put_u32(image, 0);                                    /* flags */
    bc_buf_put_u32(image, 48);                                   /* header_size */
    bc_buf_put_u32_checked(image, nr_secs, "section count");
    bc_buf_put_u32(image, section_table_offset);
    bc_buf_put_u32_checked(image, entry_routine, "entry routine");
    bc_buf_put_u32_checked(image, entry_pc, "entry pc");
    bc_buf_put_u32(image, 0);                                    /* crc32 */
    bc_buf_put_u32(image, 0);                                    /* reserved */
    bc_buf_put_u32(image, 0);                                    /* reserved */
    bc_buf_put_u32(image, 0);                                    /* reserved */

    for (i = 0; i < nr_secs; i++) {
        bc_buf_put_u32_checked(image, secs[i].kind, "section kind");
        bc_buf_put_u32_checked(image, secs[i].flags, "section flags");
        bc_buf_put_u64_u32(image, bc_u32_checked(secs[i].offset,
                                                 "section offset"));
        bc_buf_put_u64_u32(image, bc_u32_checked(secs[i].buf.size,
                                                 "section size"));
        bc_buf_put_u32_checked(image, secs[i].align, "section align");
        bc_buf_put_u32(image, 0);                                 /* reserved */
    }

    cursor = section_table_offset + nr_secs * 32;

    for (i = 0; i < nr_secs; i++) {
        if (secs[i].offset < cursor) {
            bc_buf_free(image);
            run_error(COMPILE_ERR,
                      "Internal bytecode section layout error");
        }

        bc_put_padding(image, secs[i].offset - cursor);
        cursor = secs[i].offset;
        bc_buf_put(image, secs[i].buf.data, secs[i].buf.size);
        cursor += secs[i].buf.size;
    }
}

PRIVATE struct bc_buf bc_compile_unit(struct comal_line *root, int report,
                                      struct expression *direct, int kind) {
    struct bc_line *lines = NULL;
    unsigned long nr_lines = 0;
    struct bc_section secs[9];
    struct bc_buf image;
    struct bc_ctx ctx;
    unsigned long nr_secs = 0;
    unsigned long nr_instr = 0;
    unsigned long i;

    lines = bc_collect_lines(root, &nr_lines);
    bc_ctx_init(&ctx, lines, nr_lines);

    for (i = 0; i < nr_lines; i++)
        ctx.lines[i].src_str_idx = bc_string_index(&ctx, ctx.lines[i].text);

    bc_section_init(&secs[nr_secs++], BC_SEC_STRINGS);
    bc_section_init(&secs[nr_secs++], BC_SEC_IDS);
    bc_section_init(&secs[nr_secs++], BC_SEC_CONST);
    bc_section_init(&secs[nr_secs++], BC_SEC_PARAMS);
    bc_section_init(&secs[nr_secs++], BC_SEC_ROUTINES);
    bc_section_init(&secs[nr_secs++], BC_SEC_CODE);
    bc_section_init(&secs[nr_secs++], BC_SEC_DATA);
    bc_section_init(&secs[nr_secs++], BC_SEC_LINEMAP);
    bc_section_init(&secs[nr_secs++], BC_SEC_SRCLINES);

    if (direct) {
        /* A procedure or function entered at STOP is a new call site
         * against the suspended lexical environment. */
        bc_discover_routines(&ctx);
        ctx.current = &ctx.routines.items[0];
        ctx.late_binding = 1;
        bc_compile_call(&ctx, direct, kind);
        if (kind == funcSYM)
            bc_code_emit(&ctx, BC_OP_ARG_END, 0, 0, 0, 0, 0);
        bc_code_emit(&ctx, BC_OP_HALT, 0, 0, 0, 0, 0);
        ctx.current->end = ctx.nr_code;
        bc_buf_put_u32(&secs[6].buf, 0);
    } else
        bc_compile_program(&ctx, &secs[6]);
    bc_build_strings(&secs[0], &ctx);
    bc_build_ids(&secs[1], &ctx);
    bc_build_consts(&secs[2], &ctx);
    bc_build_routines(&secs[3], &secs[4], &ctx);
    bc_build_code(&secs[5], &ctx);
    bc_build_linemap(&secs[7], &ctx);
    bc_build_srclines(&secs[8], &ctx);

    bc_build_image(&image, secs, nr_secs, 0, 0);
    for (i = 0; i < nr_secs; i++)
        bc_section_free(&secs[i]);

    nr_instr = ctx.nr_code;
    bc_ctx_free(&ctx);
    bc_free_lines(lines, nr_lines);
    if (report)
        my_printf(MSG_DIALOG, 1,
              "Compiled %lu line%s into %lu instruction%s (%lu bytes)",
              nr_lines, nr_lines == 1 ? "" : "s",
              nr_instr, nr_instr == 1 ? "" : "s",
              image.size);
    return image;
}

PUBLIC void bytecode_compiler(void) {
    struct bc_buf image;
    if (!curenv->progroot)
        run_error(CMD_ERR, "No program (to COMPILE)");
    prog_total_scan();
    if (!curenv->scan_ok)
        return;
    image = bc_compile_unit(curenv->progroot, 1, NULL, 0);
    bytecode_invalidate(curenv);
    curenv->bytecode_data = image.data;
    curenv->bytecode_size = image.size;
}

PUBLIC void bytecode_save(const char *filename) {
    FILE *outfile;
    const unsigned char *walk;
    unsigned long left;
    size_t chunk;
    int err;

    if (!filename || !*filename)
        run_error(CMD_ERR, "Missing file name (to CSAVE)");

    if (!curenv->bytecode_data || curenv->bytecode_size == 0)
        run_error(CMD_ERR, "No bytecode in memory (run COMPILE first)");

    outfile = fopen(filename, "wb");

    if (!outfile)
        run_error(OPEN_ERR, "File open error: %s", strerror(errno));

    walk = curenv->bytecode_data;
    left = curenv->bytecode_size;

    while (left > 0) {
        chunk = left > 65536UL ? 65536UL : (size_t) left;

        if (fwrite(walk, 1, chunk, outfile) != chunk) {
            err = errno;
            fclose(outfile);
            run_error(CMD_ERR, "Error writing CSAVE file: %s",
                      strerror(err));
        }

        walk += chunk;
        left -= (unsigned long) chunk;
    }

    if (fclose(outfile) != 0)
        run_error(CMD_ERR, "Error closing CSAVE file: %s",
                  strerror(errno));

    my_printf(MSG_DIALOG, 1, "Saved %lu byte%s to %s",
              curenv->bytecode_size,
              curenv->bytecode_size == 1 ? "" : "s",
              filename);
}

PRIVATE int bc_can_read(unsigned long total, unsigned long offset,
                        unsigned long size) {
    if (offset > total)
        return 0;

    if (size > total - offset)
        return 0;

    return 1;
}

PRIVATE int bc_read_u16(const unsigned char *data, unsigned long total,
                        unsigned long offset, unsigned int *value) {
    if (!bc_can_read(total, offset, 2))
        return 0;

    *value = (unsigned int) data[offset]
             | ((unsigned int) data[offset + 1] << 8);

    return 1;
}

PRIVATE int bc_read_u32(const unsigned char *data, unsigned long total,
                        unsigned long offset, unsigned long *value) {
    if (!bc_can_read(total, offset, 4))
        return 0;

    *value = (unsigned long) data[offset]
             | ((unsigned long) data[offset + 1] << 8)
             | ((unsigned long) data[offset + 2] << 16)
             | ((unsigned long) data[offset + 3] << 24);

    return 1;
}

PRIVATE int bc_read_u64_u32(const unsigned char *data, unsigned long total,
                            unsigned long offset, unsigned long *value) {
    unsigned long low;
    unsigned long high;

    if (!bc_read_u32(data, total, offset, &low)
        || !bc_read_u32(data, total, offset + 4, &high))
        return 0;

    if (high != 0)
        return 0;

    *value = low;
    return 1;
}

PRIVATE void bc_find_section(const unsigned char *data, unsigned long total,
                             unsigned long wanted_kind,
                             unsigned long *wanted_offset,
                             unsigned long *wanted_size,
                             int required) {
    unsigned int major = 0;
    unsigned int minor = 0;
    unsigned long flags = 0;
    unsigned long header_size = 0;
    unsigned long section_count = 0;
    unsigned long section_table_offset = 0;
    unsigned long entry_routine = 0;
    unsigned long entry_pc = 0;
    unsigned long i;
    unsigned long section_offset = 0;
    unsigned long kind = 0;
    unsigned long section_flags = 0;
    unsigned long data_offset = 0;
    unsigned long data_size = 0;
    unsigned long align = 0;

    if (!bc_can_read(total, 0, BC_HEADER_SIZE))
        run_error(COMPILE_ERR, "Corrupt bytecode: truncated header");

    if (memcmp(data, "OCB1", 4) != 0)
        run_error(COMPILE_ERR, "Corrupt bytecode: bad magic");

    if (!bc_read_u16(data, total, 4, &major)
        || !bc_read_u16(data, total, 6, &minor)
        || !bc_read_u32(data, total, 8, &flags)
        || !bc_read_u32(data, total, 12, &header_size)
        || !bc_read_u32(data, total, 16, &section_count)
        || !bc_read_u32(data, total, 20, &section_table_offset)
        || !bc_read_u32(data, total, 24, &entry_routine)
        || !bc_read_u32(data, total, 28, &entry_pc))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid header fields");

    if (major != 1 || minor != 4)
        run_error(COMPILE_ERR, "Unsupported OCB1 version %u.%u", major, minor);
    (void) flags;
    (void) entry_routine;
    (void) entry_pc;

    if (header_size < BC_HEADER_SIZE || header_size > total)
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid header size");

    if (section_table_offset > total)
        run_error(COMPILE_ERR,
                  "Corrupt bytecode: invalid section table offset");

    if (section_count > (total - section_table_offset) / BC_SECTION_SIZE)
        run_error(COMPILE_ERR, "Corrupt bytecode: section table out of bounds");

    *wanted_offset = BC_NONE_IDX;
    *wanted_size = 0;

    for (i = 0; i < section_count; i++) {
        section_offset = section_table_offset + i * BC_SECTION_SIZE;

        if (!bc_read_u32(data, total, section_offset, &kind)
            || !bc_read_u32(data, total, section_offset + 4, &section_flags)
            || !bc_read_u64_u32(data, total, section_offset + 8, &data_offset)
            || !bc_read_u64_u32(data, total, section_offset + 16, &data_size)
            || !bc_read_u32(data, total, section_offset + 24, &align))
            run_error(COMPILE_ERR,
                      "Corrupt bytecode: invalid section table entry");

        if (data_offset > total || data_size > total - data_offset)
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid section bounds");

        (void) section_flags;
        (void) align;

        if (kind == wanted_kind && *wanted_offset == BC_NONE_IDX) {
            *wanted_offset = data_offset;
            *wanted_size = data_size;
        }
    }

    if (required && *wanted_offset == BC_NONE_IDX)
        run_error(COMPILE_ERR, "Corrupt bytecode: missing section %lu",
                  wanted_kind);
}

PRIVATE unsigned long bc_code_instruction_count(const unsigned char *data,
                                                unsigned long total,
                                                unsigned long code_offset,
                                                unsigned long code_size) {
    unsigned long count;
    unsigned long payload_size;

    if (code_size < 4)
        run_error(COMPILE_ERR, "Corrupt bytecode: CODE section too short");

    if (!bc_read_u32(data, total, code_offset, &count))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid CODE section");

    payload_size = code_size - 4;

    if (count > payload_size / BC_INSTR_SIZE)
        run_error(COMPILE_ERR,
                  "Corrupt bytecode: invalid CODE instruction count");

    return count;
}

PRIVATE void bc_load_routines(const unsigned char *data, unsigned long total,
                              unsigned long nr_ids, unsigned long nr_instr,
                              struct bc_routine_table *table) {
    unsigned long off, size, pos, i, next_pc = 0;
    unsigned int flags;

    bc_find_section(data, total, BC_SEC_PARAMS, &off, &size, 1);
    if (size < 4 || !bc_read_u32(data, total, off, &table->nr_params)
        || table->nr_params > (size - 4) / 8)
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid PARAMS count");
    table->params = calloc(table->nr_params ? table->nr_params : 1, sizeof(*table->params));
    if (!table->params)
        run_error(COMPILE_ERR, "Out of memory loading parameters");
    for (i = 0; i < table->nr_params; i++) {
        struct bc_param *p = &table->params[i];
        pos = off + 4 + i * 8;
        if (!bc_read_u32(data, total, pos, &p->id) || p->id >= nr_ids
            || !bc_read_u16(data, total, pos + 4, &p->mode) || p->mode > BC_FUNC_PARAM
            || !bc_read_u16(data, total, pos + 6, &p->array) || p->array > 1
            || (p->array && p->mode != BC_VALUE && p->mode != BC_REF))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid parameter");
    }

    bc_find_section(data, total, BC_SEC_ROUTINES, &off, &size, 1);
    if (size < 4 || !bc_read_u32(data, total, off, &table->count)
        || !table->count || table->count > (size - 4) / BC_ROUTINE_SIZE)
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid ROUTINES count");
    table->items = calloc(table->count, sizeof(*table->items));
    if (!table->items)
        run_error(COMPILE_ERR, "Out of memory loading routines");

    pos = off + 4;
    for (i = 0; i < table->count; i++, pos += BC_ROUTINE_SIZE) {
        struct bc_routine *r = &table->items[i];
        r->kind = data[pos + 4];
        if (!bc_read_u32(data, total, pos, &r->id)
            || !bc_read_u16(data, total, pos + 6, &flags)
            || !bc_read_u32(data, total, pos + 8, &r->parent)
            || !bc_read_u32(data, total, pos + 12, &r->first_param)
            || !bc_read_u32(data, total, pos + 16, &r->param_count)
            || !bc_read_u32(data, total, pos + 20, &r->start)
            || !bc_read_u32(data, total, pos + 24, &r->end)
            || !bc_read_u32(data, total, pos + 28, &r->exported) || r->exported > 1
            || !bc_read_u32(data, total, pos + 32, &r->link) || r->link > BC_DYNAMIC_LINK
            || !bc_read_u32(data, total, pos + 36, &r->nr_temps)
            || !bc_read_u32(data, total, pos + 40, &r->decl_line)
            || (i ? r->parent >= i : r->parent != BC_NONE_IDX)
            || r->nr_temps > nr_instr
            || flags > 1 || r->start != next_pc || r->start >= r->end
            || r->end > nr_instr
            || (i == 0 && (r->kind != BC_MAIN || r->param_count))
            || (i && (r->id >= nr_ids || (r->kind != BC_PROC && r->kind != BC_FUNC && r->kind != BC_MODULE)))
            || (r->param_count && (r->first_param >= table->nr_params
                || r->param_count > table->nr_params - r->first_param)))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid routine %lu", i);
        r->closed = flags;
        next_pc = r->end;
    }
    if (next_pc != nr_instr)
        run_error(COMPILE_ERR, "Corrupt bytecode: incomplete routine ranges");
}

PRIVATE void bc_load_code(const unsigned char *data, unsigned long total,
                          unsigned long code_offset, unsigned long code_size,
                          struct bc_instr **out,
                          unsigned long *out_count) {
    unsigned long count;
    unsigned long pos;
    unsigned long i;
    struct bc_instr *code;

    count = bc_code_instruction_count(data, total, code_offset, code_size);
    code = (struct bc_instr *) calloc(count ? count : 1,
                                      sizeof(struct bc_instr));

    if (!code)
        run_error(COMPILE_ERR, "Out of memory while loading bytecode code");

    pos = code_offset + 4;

    for (i = 0; i < count; i++) {
        if (!bc_can_read(total, pos, BC_INSTR_SIZE))
            run_error(COMPILE_ERR, "Corrupt bytecode: truncated instruction");

        code[i].opcode = data[pos];
        code[i].arity = data[pos + 1];
        code[i].flags = (unsigned int) data[pos + 2]
                        | ((unsigned int) data[pos + 3] << 8);

        if (!bc_read_u32(data, total, pos + 4, &code[i].op0)
            || !bc_read_u32(data, total, pos + 8, &code[i].op1)
            || !bc_read_u32(data, total, pos + 12, &code[i].op2))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid instruction");

        pos += BC_INSTR_SIZE;
    }

    *out = code;
    *out_count = count;
}

struct bc_rt_id {
    struct id_rec *id;
};

struct bc_rt_const {
    unsigned char kind;
    unsigned long str_idx;
    long ival;
    double fval;
};

struct bc_stack {
    struct bc_value *data;
    unsigned long size;
    unsigned long cap;
};

PRIVATE void bc_free_string_table(char **strings, unsigned long n) {
    unsigned long i;

    if (!strings)
        return;

    for (i = 0; i < n; i++)
        if (strings[i])
            free(strings[i]);

    free(strings);
}

PRIVATE void bc_stack_reserve(struct bc_stack *st, unsigned long add) {
    unsigned long need;
    unsigned long cap;
    struct bc_value *ndata;

    if (st->size > ULONG_MAX - add)
        run_error(COMPILE_ERR, "Bytecode stack overflow");

    need = st->size + add;

    if (need <= st->cap)
        return;

    cap = st->cap ? st->cap : 64;

    while (cap < need) {
        if (cap > ULONG_MAX / 2) {
            cap = need;
            break;
        }

        cap *= 2;
    }

    ndata = (struct bc_value *) realloc(st->data, cap * sizeof(struct bc_value));

    if (!ndata)
        run_error(COMPILE_ERR, "Out of memory while running bytecode");

    st->data = ndata;
    st->cap = cap;
}

/* A stack value can borrow variable storage until a call or assignment
 * can change or release that storage. */
PRIVATE void bc_keep_value(struct bc_value *v) {
    if (v->type == V_STRING && !v->owns_string) {
        v->v.s = str_dup(RUN_POOL, v->v.s);
        v->owns_string = 1;
    }
}

PRIVATE void bc_value_free(struct bc_value *v) {
    if (v->type == V_STRING && v->v.s && v->owns_string)
        mem_free(v->v.s);

    v->type = V_ERROR;
    v->owns_string = 0;
}

PRIVATE void bc_stack_push(struct bc_stack *st, struct bc_value v) {
    bc_stack_reserve(st, 1);
    st->data[st->size++] = v;
}

PRIVATE struct bc_value bc_stack_pop(struct bc_stack *st) {
    struct bc_value v;

    if (st->size == 0)
        run_error(COMPILE_ERR, "Bytecode stack underflow");

    v = st->data[--st->size];
    return v;
}

PRIVATE int bc_value_truth(struct bc_value *v) {
    if (v->type == V_INT)
        return v->v.i != 0;

    if (v->type == V_FLOAT)
        return v->v.f != 0;

    run_error(TYPE_ERR, "Numeric value expected");
    return 0;
}

PRIVATE int bc_value_is_num(struct bc_value *v) {
    return v->type == V_INT || v->type == V_FLOAT;
}

PRIVATE double bc_value_to_double(struct bc_value *v) {
    if (v->type == V_INT)
        return (double) v->v.i;

    if (v->type == V_FLOAT)
        return v->v.f;

    run_error(TYPE_ERR, "Numeric value expected");
    return 0;
}

PRIVATE long bc_value_to_long(struct bc_value *v, int whole) {
    if (v->type == V_INT)
        return v->v.i;

    if (v->type == V_FLOAT)
        return d2int(v->v.f, whole);

    run_error(TYPE_ERR, "Numeric value expected");
    return 0;
}

PRIVATE int bc_check_only_spaces(char *s) {
    while (*s == ' ')
        s++;

    return *s == '\0';
}

PRIVATE struct string *bc_string_concat(struct string *a, struct string *b) {
    struct string *r = str_make3(RUN_POOL, a->len + b->len);

    memcpy(r->s, a->s, (size_t) a->len);
    memcpy(r->s + a->len, b->s, (size_t) b->len);
    r->s[a->len + b->len] = '\0';
    r->len = a->len + b->len;
    return r;
}

PRIVATE struct string *bc_string_repeat(struct string *s, long n) {
    struct string *r;
    long i;
    char *p;

    if (n < 0)
        run_error(TYPE_ERR, "String repeat count must be >= 0");

    r = str_make3(RUN_POOL, s->len * n);
    p = r->s;

    for (i = 0; i < n; i++) {
        memcpy(p, s->s, (size_t) s->len);
        p += s->len;
    }

    r->s[r->len] = '\0';
    return r;
}

PRIVATE struct bc_value bc_value_num_op(unsigned int opcode,
                                        struct bc_value *a,
                                        struct bc_value *b) {
    struct bc_value r;
    long i1;
    long i2;
    long i3;
    int min1;
    int min2;
    int do_float = 0;
    double d1;
    double d2;

    r.type = V_ERROR;
    r.owns_string = 0;

    if (!bc_value_is_num(a) || !bc_value_is_num(b))
        run_error(TYPE_ERR, "Numeric operands expected");

    if (opcode == BC_OP_ADD && a->type == V_STRING && b->type == V_STRING)
        fatal("unreachable");

    if (opcode == BC_OP_IDIV) {
        d1 = bc_value_to_double(a);
        d2 = bc_value_to_double(b);

        if (d2 == 0)
            run_error(DIV0_ERR, "Division by Zero (0)");

        if (a->type == V_INT && b->type == V_INT) {
            r.type = V_INT;
            r.v.i = a->v.i / b->v.i;
        } else {
            r.type = V_FLOAT;
            r.v.f = floor(d1 / d2);
        }

        return r;
    }

    if (opcode == BC_OP_MOD) {
        d1 = bc_value_to_double(a);
        d2 = bc_value_to_double(b);

        if (d2 == 0)
            run_error(DIV0_ERR, "Division by Zero (0)");

        if (a->type == V_INT && b->type == V_INT) {
            r.type = V_INT;
            r.v.i = a->v.i % b->v.i;
        } else {
            r.type = V_FLOAT;
            r.v.f = fmod(d1, d2);
        }

        return r;
    }

    if (opcode == BC_OP_POW) {
        r.type = V_FLOAT;
        r.v.f = pow(bc_value_to_double(a), bc_value_to_double(b));
        return r;
    }

    if (a->type == V_INT && b->type == V_INT) {
        i1 = a->v.i;
        i2 = b->v.i;

        switch (opcode) {
            case BC_OP_ADD:
                min1 = i1 < 0;
                min2 = i2 < 0;
                i3 = i1 + i2;

                if (min1 == min2) {
                    if ((min1 && i3 >= 0) || (!min1 && i3 < 0))
                        do_float = 1;
                }

                if (do_float) {
                    r.type = V_FLOAT;
                    r.v.f = (double) i1 + (double) i2;
                } else {
                    r.type = V_INT;
                    r.v.i = i3;
                }
                break;

            case BC_OP_SUB:
                i2 = -i2;
                min1 = i1 < 0;
                min2 = i2 < 0;
                i3 = i1 + i2;

                if (min1 == min2) {
                    if ((min1 && i3 >= 0) || (!min1 && i3 < 0))
                        do_float = 1;
                }

                if (do_float) {
                    r.type = V_FLOAT;
                    r.v.f = (double) i1 - (double) b->v.i;
                } else {
                    r.type = V_INT;
                    r.v.i = i3;
                }
                break;

            case BC_OP_MUL:
                i3 = i1 * i2;

                if (i1 != 0 && i2 != 0 && ((i3 % i1 != 0) || (i3 % i2 != 0)))
                    do_float = 1;

                if (do_float) {
                    r.type = V_FLOAT;
                    r.v.f = (double) i1 * (double) i2;
                } else {
                    r.type = V_INT;
                    r.v.i = i3;
                }
                break;

            case BC_OP_DIV:
                if (i2 == 0)
                    run_error(DIV0_ERR, "Divide by Zero (0)");

                if (i1 % i2 == 0) {
                    r.type = V_INT;
                    r.v.i = i1 / i2;
                } else {
                    r.type = V_FLOAT;
                    r.v.f = (double) i1 / (double) i2;
                }
                break;

            default:
                fatal("Unsupported integer opcode");
        }
        return r;
    }
    d1 = bc_value_to_double(a);
    d2 = bc_value_to_double(b);

    switch (opcode) {
        case BC_OP_ADD:
            d1 = d1 + d2;
            break;
        case BC_OP_SUB:
            d1 = d1 - d2;
            break;
        case BC_OP_MUL:
            d1 = d1 * d2;
            break;
        case BC_OP_DIV:
            if (d2 == 0)
                run_error(DIV0_ERR, "Division by Zero (0)");

            d1 = d1 / d2;
            break;
        default:
            fatal("Unsupported float opcode");
    }

    r.type = V_FLOAT;
    r.v.f = d1;
    return r;
}

PRIVATE struct bc_value bc_value_binary(unsigned int opcode,
                                        struct bc_value *a,
                                        struct bc_value *b) {
    struct bc_value r;
    int cmp;
    long li;
    double lf;

    r.type = V_ERROR;
    r.owns_string = 0;

    if (opcode == BC_OP_IN) {
        if (a->type != V_STRING || b->type != V_STRING)
            run_error(TYPE_ERR, "String operands expected");

        r.type = V_INT;
        r.v.i = str_search(a->v.s, b->v.s);
        return r;
    }

    if (opcode == BC_OP_ADD && a->type == V_STRING && b->type == V_STRING) {
        r.type = V_STRING;
        r.owns_string = 1;
        r.v.s = bc_string_concat(a->v.s, b->v.s);
        return r;
    }

    if (opcode == BC_OP_MUL && a->type == V_STRING && bc_value_is_num(b)) {
        r.type = V_STRING;
        r.owns_string = 1;

        if (b->type == V_INT)
            r.v.s = bc_string_repeat(a->v.s, b->v.i);
        else
            r.v.s = bc_string_repeat(a->v.s, (long) b->v.f);

        return r;
    }

    if (opcode == BC_OP_EQ || opcode == BC_OP_NE || opcode == BC_OP_LT
        || opcode == BC_OP_LE || opcode == BC_OP_GT || opcode == BC_OP_GE) {
        if (a->type == V_STRING || b->type == V_STRING) {
            if (a->type != V_STRING || b->type != V_STRING)
                run_error(TYPE_ERR, "String type mismatch in comparison");

            cmp = str_cmp(a->v.s, b->v.s);
        } else {
            if (a->type == V_INT)
                lf = (double) a->v.i;
            else
                lf = a->v.f;

            if (b->type == V_INT)
                li = b->v.i;
            else
                li = 0;

            if (b->type == V_INT)
                cmp = (lf > (double) li) - (lf < (double) li);
            else
                cmp = (lf > b->v.f) - (lf < b->v.f);
        }

        r.type = V_INT;

        switch (opcode) {
            case BC_OP_EQ:
                r.v.i = (cmp == 0);
                break;
            case BC_OP_NE:
                r.v.i = (cmp != 0);
                break;
            case BC_OP_LT:
                r.v.i = (cmp < 0);
                break;
            case BC_OP_LE:
                r.v.i = (cmp <= 0);
                break;
            case BC_OP_GT:
                r.v.i = (cmp > 0);
                break;
            case BC_OP_GE:
                r.v.i = (cmp >= 0);
                break;
            default:
                fatal("relop switch");
        }

        return r;
    }

    if (opcode == BC_OP_AND || opcode == BC_OP_OR || opcode == BC_OP_EOR) {
        int av = bc_value_truth(a);
        int bv = bc_value_truth(b);

        r.type = V_INT;

        if (opcode == BC_OP_AND)
            r.v.i = av && bv;
        else if (opcode == BC_OP_OR)
            r.v.i = av || bv;
        else
            r.v.i = (av && !bv) || (!av && bv);

        return r;
    }

    return bc_value_num_op(opcode, a, b);
}

PRIVATE long bc_file_eof(long fno) {
    struct file_rec *f = fsearch(fno);

    if (!f)
        run_error(EOF_ERR, "File not open");

#ifdef OS_MSDOS
    {
        extern int eof(int file);
        int rc = eof(f->hfno);

        if (rc == -1)
            run_error(EOF_ERR, "Error when checking for EOF: %s",
                      strerror(errno));

        return rc;
    }
#else
    {
        off_t cur = lseek(f->hfno, (off_t) 0, SEEK_CUR);
        off_t end;

        if (cur == (off_t) -1)
            run_error(EOF_ERR, "Error when checking for EOF: %s",
                      strerror(errno));

        end = lseek(f->hfno, (off_t) 0, SEEK_END);

        if (end == (off_t) -1)
            run_error(EOF_ERR, "Error when checking for EOF: %s",
                      strerror(errno));

        if (lseek(f->hfno, cur, SEEK_SET) == (off_t) -1)
            run_error(EOF_ERR, "Error when checking for EOF: %s",
                      strerror(errno));

        return cur >= end;
    }
#endif
}

PRIVATE struct bc_value bc_runtime_const_value(unsigned long sym, int eod) {
    struct bc_value r;

    r.type = V_ERROR;
    r.owns_string = 0;

    switch ((int) sym) {
        case _TRUE:
            r.type = V_INT;
            r.v.i = 1;
            return r;
        case _FALSE:
            r.type = V_INT;
            r.v.i = 0;
            return r;
        case _PI:
            r.type = V_FLOAT;
            r.v.f = SYS_PI;
            return r;
        case _EOD:
            r.type = V_INT;
            r.v.i = eod;
            return r;
        case _ERR:
            r.type = V_INT;
            r.v.i = curenv->lasterr;
            return r;
        case _ERRLINE:
            r.type = V_INT;
            r.v.i = curenv->lasterrline;
            return r;
        case _ERRTEXT:
            r.type = V_STRING;
            r.owns_string = 1;
            r.v.s = str_make(RUN_POOL, curenv->lasterrmsg, 0);
            return r;
        case _DIR:
            r.type = V_STRING;
            r.owns_string = 1;
            r.v.s = str_make(RUN_POOL, sys_dir_string(), 1);
            return r;
        case _UNIT:
            r.type = V_STRING;
            r.owns_string = 1;
            r.v.s = str_make(RUN_POOL, sys_unit_string(), 1);
            return r;
        case _KEY:
            r.type = V_STRING;
            r.owns_string = 1;
            r.v.s = str_make(RUN_POOL, sys_key(0), 1);
            return r;
        default:
            run_error(COMPILE_ERR, "Unsupported runtime constant token %lu", sym);
    }

    return r;
}

PRIVATE struct bc_value bc_value_unary_func(unsigned long sym, int has_arg,
                                            struct bc_value *a) {
    struct bc_value r;
    long l;
    double d = 0;
    char *endptr;
    char *s;
    char buf[96];

    r.type = V_ERROR;
    r.owns_string = 0;

    if ((int) sym == _INKEY) {
        if (has_arg)
            l = (long) bc_value_to_double(a);
        else
            l = -1;

        s = sys_key(l);

        if (*s)
            my_printf(MSG_DIALOG, 0, s);

        r.type = V_STRING;
        r.owns_string = 1;
        r.v.s = str_make(RUN_POOL, s, 1);
        return r;
    }

    if (!has_arg)
        run_error(COMPILE_ERR, "Unary bytecode op missing argument");

    switch ((int) sym) {
        case _VAL:
            if (a->type != V_STRING)
                run_error(TYPE_ERR, "String expected for VAL");

            s = a->v.s->s;

            while (*s == ' ')
                s++;

            if (!*s)
                run_error(VAL_ERR, "Empty string on VAL");

            l = strtol(s, &endptr, 10);

            if (*endptr == '.' || *endptr == 'e' || *endptr == 'E') {
                d = strtod(s, &endptr);

                if (!bc_check_only_spaces(endptr))
                    run_error(VAL_ERR, "Invalid additional data");

                r.type = V_FLOAT;
                r.v.f = d;
            } else {
                if (!bc_check_only_spaces(endptr))
                    run_error(VAL_ERR, "Invalid additional data");

                r.type = V_INT;
                r.v.i = l;
            }

            return r;

        case _ORD:
            if (a->type != V_STRING)
                run_error(TYPE_ERR, "String expected for ORD");

            r.type = V_INT;
            r.v.i = (unsigned char) a->v.s->s[0];
            return r;

        case _COMAL_LOWER:
            if (a->type != V_STRING)
                run_error(TYPE_ERR, "String expected for LOWER$");

            r.type = V_STRING;
            r.owns_string = 1;
            r.v.s = str_dup(RUN_POOL, a->v.s);
            strlwr(r.v.s->s);
            return r;

        case _COMAL_UPPER:
            if (a->type != V_STRING)
                run_error(TYPE_ERR, "String expected for UPPER$");

            r.type = V_STRING;
            r.owns_string = 1;
            r.v.s = str_dup(RUN_POOL, a->v.s);
            strupr(r.v.s->s);
            return r;

        case _LEN:
            if (a->type != V_STRING)
                run_error(TYPE_ERR, "String expected for LEN");

            r.type = V_INT;
            r.v.i = a->v.s->len;
            return r;

        case _CHR:
            l = bc_value_to_long(a, 1);

            if (l <= 0 || l > 255)
                run_error(CHR_ERR, "Illegal value for CHR$ (0<x<=255)");

            r.type = V_STRING;
            r.owns_string = 1;
            r.v.s = str_make3(RUN_POOL, 1);
            r.v.s->len = 1;
            r.v.s->s[0] = (char) l;
            r.v.s->s[1] = '\0';
            return r;

        case _SPC:
            l = bc_value_to_long(a, 1);

            if (l < 0)
                run_error(SPC_ERR, "Illegal parameter for SPC$ (<0)");

            r.type = V_STRING;
            r.owns_string = 1;
            r.v.s = str_make3(RUN_POOL, l);
            r.v.s->len = l;
            memset(r.v.s->s, ' ', (size_t) l);
            r.v.s->s[l] = '\0';
            return r;

        case _STR:
            if (a->type == V_INT)
                snprintf(buf, sizeof(buf), "%ld", a->v.i);
            else if (a->type == V_FLOAT)
                snprintf(buf, sizeof(buf), "%G", a->v.f);
            else
                run_error(TYPE_ERR, "Numeric expected for STR$");

            r.type = V_STRING;
            r.owns_string = 1;
            r.v.s = str_make(RUN_POOL, buf, 0);
            return r;

        case _SGN:
            d = bc_value_to_double(a);
            r.type = V_INT;
            r.v.i = (d > 0) - (d < 0);
            return r;

        case _NOT:
            r.type = V_INT;
            r.v.i = !bc_value_truth(a);
            return r;

        case _EOF:
            l = bc_value_to_long(a, 1);
            r.type = V_INT;
            r.v.i = bc_file_eof(l);
            return r;

        case _RAD:
            d = (bc_value_to_double(a) * SYS_PI) / 180.0;
            break;
        case _DEG:
            d = (bc_value_to_double(a) * 180.0) / SYS_PI;
            break;
        case _FRAC:
            d = my_frac(bc_value_to_double(a));
            break;
        case _ROUND:
            d = BC_ROUND(bc_value_to_double(a));
            break;
        case _ABS:
            d = fabs(bc_value_to_double(a));
            break;
        case _ACS:
            d = acos(bc_value_to_double(a));
            break;
        case _ASN:
            d = asin(bc_value_to_double(a));
            break;
        case _ATN:
            d = atan(bc_value_to_double(a));
            break;
        case _COS:
            d = cos(bc_value_to_double(a));
            break;
        case _EXP:
            d = exp(bc_value_to_double(a));
            break;
        case _INT:
            d = bc_value_to_double(a);

            if (d >= 0)
                d = floor(d);
            else
                d = -floor(fabs(d));

            break;
        case _LN:
            d = log(bc_value_to_double(a));
            break;
        case _LOG:
            d = log10(bc_value_to_double(a));
            break;
        case _SIN:
            d = sin(bc_value_to_double(a));
            break;
        case _SQR:
            d = bc_value_to_double(a);

            if (d < 0)
                run_error(VAL_ERR, "Complex numbers not supported");

            d = sqrt(d);
            break;
        case _TAN:
            d = tan(bc_value_to_double(a));
            break;

        default:
            run_error(COMPILE_ERR,
                      "Unsupported unary function token %lu in bytecode VM", sym);
    }

    r.type = V_FLOAT;
    r.v.f = d;
    return r;
}

PRIVATE struct bc_value bc_value_unary(unsigned int opcode,
                                       struct bc_value *a) {
    struct bc_value r;

    r.type = V_ERROR;
    r.owns_string = 0;

    if (opcode == BC_OP_NOT) {
        r.type = V_INT;
        r.v.i = !bc_value_truth(a);
        return r;
    }

    if (opcode == BC_OP_NEG) {
        if (a->type == V_INT) {
            r.type = V_INT;
            r.v.i = -a->v.i;
            return r;
        }

        if (a->type == V_FLOAT) {
            r.type = V_FLOAT;
            r.v.f = -a->v.f;
            return r;
        }

        run_error(TYPE_ERR, "Numeric operand expected");
    }

    fatal("Unsupported unary opcode");
    return r;
}

PRIVATE void bc_substr_bounds_expr(struct string *s, unsigned int flags,
                                   long raw_from, long raw_to,
                                   long *from, long *to) {
    if (flags & 1) {
        *from = raw_from;

        if (*from < 0)
            *from = s->len + *from + 1;
    } else
        *from = 1;

    if (flags & 2) {
        if ((flags & 4) && (flags & 1))
            *to = *from;
        else {
            *to = raw_to;

            if (*to < 0)
                *to = s->len + *to + 1;
        }
    } else
        *to = s->len;

    if (*from > *to)
        run_error(SUBSTR_ERR, "Substring specifier incorrect (from>to)");
    else if (*from < 1)
        run_error(SUBSTR_ERR, "Substring specifier start < 1");
    else if (*to > s->len)
        run_error(SUBSTR_ERR, "Substring specifier end > string length");
}

PRIVATE void bc_substr_bounds_assign(struct string *s, unsigned int flags,
                                     long raw_from, long raw_to,
                                     long *from, long *to) {
    if (flags & 1) {
        *from = raw_from;

        if (*from < 0)
            *from = s->len + *from + 1;
    } else
        *from = 1;

    if (flags & 2) {
        if ((flags & 4) && (flags & 1))
            *to = *from;
        else {
            *to = raw_to;

            if (*to < 0)
                *to = s->len + *to + 1;
        }
    } else
        *to = s->len;

    if (*from > *to)
        run_error(SUBSTR_ERR, "Substring specifier incorrect (from>to)");
    else if (*from < 1)
        run_error(SUBSTR_ERR, "Substring specifier start < 1");
}

PRIVATE struct sym_env *bc_dim_target_env(unsigned long mode) {
    struct sym_env *env;
    struct comal_line *proc;

    if (mode == dimSYM)
        return sym_newvarenv(curenv->curenv);

    proc = curenv->curenv ? curenv->curenv->curproc : NULL;

    if (mode == localSYM) {
        if (!proc)
            run_error(CMD_ERR, "LOCAL can only execute inside PROC/FUNC");

        return curenv->curenv;
    }

    if (mode == staticSYM) {
        if (!proc)
            run_error(CMD_ERR, "STATIC can only execute inside PROC/FUNC");

        env = proc->lc.pfrec.staticenv;

        if (!env) {
            env = sym_newenv(1, NULL, NULL, proc,
                             proc->lc.pfrec.id ? proc->lc.pfrec.id->id_name : "STATIC");
            proc->lc.pfrec.staticenv = env;
        }

        return env;
    }

    run_error(COMPILE_ERR, "Invalid DIM/LOCAL/STATIC mode %lu", mode);
    return NULL;
}

PRIVATE struct arr_dim *bc_dim_pop_dims(struct bc_stack *st, unsigned long nr_dims) {
    unsigned long i;
    struct arr_dim *root = NULL;

    for (i = 0; i < nr_dims; i++) {
        struct bc_value topv = bc_stack_pop(st);
        struct bc_value botv = bc_stack_pop(st);
        long top = bc_value_to_long(&topv, 1);
        long bottom = bc_value_to_long(&botv, 1);
        struct arr_dim *work;

        bc_value_free(&topv);
        bc_value_free(&botv);

        if (bottom > top)
            run_error(DIM_ERR, "Dimension error (top<bottom)");

        work = GETCORE(RUN_POOL, struct arr_dim);
        work->bottom = bottom;
        work->top = top;
        work->next = root;
        root = work;
    }

    return root;
}

PRIVATE void bc_exec_dim(struct bc_rt_id *ids, unsigned long nr_ids,
                         unsigned long idx, unsigned long nr_dims,
                         unsigned long mode, long strlen,
                         struct bc_stack *st) {
    struct sym_env *env;
    struct arr_dim *arrdim;
    struct var_item *var;

    if (idx >= nr_ids)
        run_error(COMPILE_ERR, "Bytecode symbol index out of range");

    arrdim = bc_dim_pop_dims(st, nr_dims);
    env = bc_dim_target_env(mode);

    if (mode == staticSYM && sym_search(env, ids[idx].id, S_VAR)) {
        if (arrdim)
            free_list((struct my_list *) arrdim);

        return;
    }

    var = var_newvar(ids[idx].id->type, arrdim, strlen);

    if (!sym_enter(env, ids[idx].id, S_VAR, var))
        run_error(VAR_ERR, "Variable %s exists", ids[idx].id->id_name);
}

PRIVATE struct var_item *bc_lookup_var(struct bc_rt_id *rt_id, int create) {
    struct sym_item *sym;
    struct sym_env *env;
    struct var_item *var;

    sym = sym_search(curenv->curenv, rt_id->id, S_VAR);

    if (!sym && create) {
        env = sym_newvarenv(curenv->curenv);
        var = var_newvar(rt_id->id->type, NULL, DEFAULT_STRLEN);

        if (!sym_enter(env, rt_id->id, S_VAR, var))
            run_error(VAR_ERR, "Variable %s exists", rt_id->id->id_name);

        sym = sym_search(curenv->curenv, rt_id->id, S_VAR);
    }

    if (!sym)
        run_error(UNFUNC_ERR, "Unknown identifier %s", rt_id->id->id_name);

    return sym->data.var;
}

PRIVATE long *bc_pop_indices(struct bc_stack *st, unsigned long nr_indices) {
    long *indices;
    unsigned long i;

    if (!nr_indices)
        return NULL;

    indices = (long *) calloc(nr_indices, sizeof(long));

    if (!indices)
        run_error(COMPILE_ERR, "Out of memory while resolving array indices");

    for (i = nr_indices; i > 0; i--) {
        struct bc_value v = bc_stack_pop(st);
        indices[i - 1] = bc_value_to_long(&v, 1);
        bc_value_free(&v);
    }

    return indices;
}

PRIVATE long bc_array_linear_index(struct var_item *var, long *indices,
                                   unsigned long nr_indices) {
    struct arr_dim *dim;
    unsigned long i;
    long index = 0;
    long span;
    long cur;

    if (!var->array)
        run_error(ARRAY_ERR, "Unexpected array indices");

    if (nr_indices > (unsigned long) var->array->nrdims)
        run_error(ARRAY_ERR, "Too many indices provided");

    if (nr_indices < (unsigned long) var->array->nrdims)
        run_error(ARRAY_ERR, "Too few indices provided");

    dim = var->array->dimroot;

    for (i = 0; i < nr_indices; i++) {
        cur = indices[i];

        if (cur < dim->bottom)
            run_error(ARRAY_ERR, "Index below DIMensioned bottom");

        if (cur > dim->top)
            run_error(ARRAY_ERR, "Index above DIMensioned top");

        span = dim->top - dim->bottom + 1;
        index = index * span + cur - dim->bottom;
        dim = dim->next;
    }

    return index;
}

PRIVATE void *bc_array_lval_ptr(struct var_item *var, long *indices,
                                unsigned long nr_indices) {
    long index = bc_array_linear_index(var, indices, nr_indices);
    return (char *) var_data(var) + index * type_size(var->type);
}

PRIVATE struct bc_value bc_read_storage(struct var_item *var, void *ptr) {
    struct bc_value v;
    v.type = var->type;
    v.owns_string = 0;
    if (var->type == V_INT)
        v.v.i = *(long *) ptr;
    else if (var->type == V_FLOAT)
        v.v.f = *(double *) ptr;
    else {
        struct string **spp = ptr;
        if (!*spp)
            *spp = str_make3(RUN_POOL, 0);
        v.v.s = *spp;
    }
    return v;
}

PRIVATE struct bc_value bc_load_sym(struct bc_rt_id *ids, unsigned long nr_ids,
                                    unsigned long idx) {
    struct var_item *var;
    if (idx >= nr_ids)
        run_error(COMPILE_ERR, "Bytecode symbol index out of range");
    var = bc_lookup_var(&ids[idx], 0);
    if (var->array)
        run_error(ARRAY_ERR, "Missing array indices for %s", ids[idx].id->id_name);
    return bc_read_storage(var, var_data(var));
}

PRIVATE struct bc_value bc_load_elem(struct bc_rt_id *ids, unsigned long nr_ids,
                                     unsigned long idx, long *indices,
                                     unsigned long nr_indices) {
    struct var_item *var;
    if (idx >= nr_ids)
        run_error(COMPILE_ERR, "Bytecode symbol index out of range");
    var = bc_lookup_var(&ids[idx], 0);
    return bc_read_storage(var, bc_array_lval_ptr(var, indices, nr_indices));
}

PRIVATE void bc_store_sym(struct bc_rt_id *ids, unsigned long nr_ids,
                          unsigned long idx, struct bc_value *v) {
    struct var_item *var;
    struct var_item *from_var;
    void *ptr;
    long nr;
    struct string **spp;
    struct string **from;
    struct string **to;
    struct string *copy;

    if (idx >= nr_ids)
        run_error(COMPILE_ERR, "Bytecode symbol index out of range");

    var = bc_lookup_var(&ids[idx], 1);

    if (var->array) {
        nr = var->array->nritems;

        if (var->type == V_INT) {
            if (v->type == V_INT) {
                long *out = (long *) var_data(var);
                long i;

                for (i = 0; i < nr; i++)
                    out[i] = v->v.i;
            } else if (v->type == V_FLOAT) {
                long *out = (long *) var_data(var);
                long val = d2int(v->v.f, 0);
                long i;

                for (i = 0; i < nr; i++)
                    out[i] = val;
            } else if (v->type == V_ARRAY) {
                from_var = v->v.a;

                if (!from_var || !from_var->array)
                    run_error(ARRAY_ERR, "Arrays are of unequal sizes");

                if (from_var->array->nritems != var->array->nritems)
                    run_error(ARRAY_ERR, "Arrays are of unequal sizes");

                if (from_var->type != var->type)
                    run_error(ARRAY_ERR,
                              "Arrays are of different type (int/float mismatch)");

                memcpy(var_data(var), var_data(from_var),
                       (size_t) (nr * type_size(var->type)));
            } else
                run_error(TYPE_ERR, "Type mismatch in assignment (numeric expected)");
        } else if (var->type == V_FLOAT) {
            if (v->type == V_INT) {
                double *out = (double *) var_data(var);
                double val = (double) v->v.i;
                long i;

                for (i = 0; i < nr; i++)
                    out[i] = val;
            } else if (v->type == V_FLOAT) {
                double *out = (double *) var_data(var);
                long i;

                for (i = 0; i < nr; i++)
                    out[i] = v->v.f;
            } else if (v->type == V_ARRAY) {
                from_var = v->v.a;

                if (!from_var || !from_var->array)
                    run_error(ARRAY_ERR, "Arrays are of unequal sizes");

                if (from_var->array->nritems != var->array->nritems)
                    run_error(ARRAY_ERR, "Arrays are of unequal sizes");

                if (from_var->type != var->type)
                    run_error(ARRAY_ERR,
                              "Arrays are of different type (int/float mismatch)");

                memcpy(var_data(var), var_data(from_var),
                       (size_t) (nr * type_size(var->type)));
            } else
                run_error(TYPE_ERR, "Type mismatch in assignment (numeric expected)");
        } else {
            to = (struct string **) var_data(var);

            if (v->type == V_STRING) {
                /* The source can be an element of the destination array. */
                bc_keep_value(v);
                for (; nr; --nr) {
                    if (*to)
                        mem_free(*to);

                    *to = str_dup(RUN_POOL, v->v.s);
                    to++;
                }
            } else if (v->type == V_ARRAY) {
                from_var = v->v.a;

                if (!from_var || !from_var->array)
                    run_error(ARRAY_ERR, "Arrays are of unequal sizes");

                if (from_var->array->nritems != var->array->nritems)
                    run_error(ARRAY_ERR, "Arrays are of unequal sizes");

                if (from_var->type != var->type)
                    run_error(ARRAY_ERR,
                              "Arrays are of different type (int/float mismatch)");

                from = (struct string **) var_data(from_var);
                if (from == to)
                    return;

                for (; nr; --nr) {
                    if (*to)
                        mem_free(*to);

                    *to = *from ? str_dup(RUN_POOL, *from) : NULL;
                    to++;
                    from++;
                }
            } else
                run_error(TYPE_ERR, "Type mismatch in assignment (string expected)");
        }

        return;
    }

    if (v->type == V_ARRAY)
        run_error(ARRAY_ERR,
                  "You are trying to assign an array to simple variable %s. Why?",
                  ids[idx].id->id_name);

    ptr = var_data(var);

    if (var->type == V_INT) {
        if (v->type == V_INT)
            *(long *) ptr = v->v.i;
        else if (v->type == V_FLOAT)
            *(long *) ptr = d2int(v->v.f, 0);
        else
            run_error(TYPE_ERR, "Type mismatch in assignment (numeric expected)");
    } else if (var->type == V_FLOAT) {
        if (v->type == V_INT)
            *(double *) ptr = (double) v->v.i;
        else if (v->type == V_FLOAT)
            *(double *) ptr = v->v.f;
        else
            run_error(TYPE_ERR, "Type mismatch in assignment (numeric expected)");
    } else {
        if (v->type != V_STRING)
            run_error(TYPE_ERR, "Type mismatch in assignment (string expected)");

        spp = (struct string **) ptr;
        copy = str_maxdup(RUN_POOL, v->v.s, var->strlen);

        if (*spp)
            mem_free(*spp);

        *spp = copy;
    }
}

PRIVATE void bc_store_elem(struct bc_rt_id *ids, unsigned long nr_ids,
                           unsigned long idx, long *indices,
                           unsigned long nr_indices, struct bc_value *v) {
    struct var_item *var;
    void *ptr;
    struct string **spp;
    struct string *copy;

    if (idx >= nr_ids)
        run_error(COMPILE_ERR, "Bytecode symbol index out of range");

    var = bc_lookup_var(&ids[idx], 0);
    ptr = bc_array_lval_ptr(var, indices, nr_indices);

    if (var->type == V_INT) {
        if (v->type == V_INT)
            *(long *) ptr = v->v.i;
        else if (v->type == V_FLOAT)
            *(long *) ptr = d2int(v->v.f, 0);
        else
            run_error(TYPE_ERR, "Type mismatch in assignment (numeric expected)");
    } else if (var->type == V_FLOAT) {
        if (v->type == V_INT)
            *(double *) ptr = (double) v->v.i;
        else if (v->type == V_FLOAT)
            *(double *) ptr = v->v.f;
        else
            run_error(TYPE_ERR, "Type mismatch in assignment (numeric expected)");
    } else {
        if (v->type != V_STRING)
            run_error(TYPE_ERR, "Type mismatch in assignment (string expected)");

        spp = (struct string **) ptr;
        copy = str_maxdup(RUN_POOL, v->v.s, var->strlen);

        if (*spp)
            mem_free(*spp);

        *spp = copy;
    }
}

PRIVATE struct string **bc_substr_target(struct bc_rt_id *ids, unsigned long nr_ids,
                                        unsigned long idx, long *indices, unsigned long nr_indices) {
    struct var_item *var;

    if (idx >= nr_ids)
        run_error(COMPILE_ERR, "Bytecode symbol index out of range");
    var = bc_lookup_var(&ids[idx], nr_indices == 0);
    if (var->type != V_STRING)
        run_error(TYPE_ERR, "Substring assignment requires string variable");
    if (nr_indices)
        return (struct string **) bc_array_lval_ptr(var, indices, nr_indices);
    if (var->array)
        run_error(ARRAY_ERR, "Substring assignment requires a single string");
    return (struct string **) var_data(var);
}

PRIVATE void bc_store_substr(struct string **spp, unsigned int flags,
                             long raw_from, long raw_to, struct bc_value *v) {
    struct string *src;
    int free_src = 0;
    long from;
    long to;

    if (!spp || v->type != V_STRING)
        run_error(TYPE_ERR, "Type mismatch in substring assignment (string expected)");

    if (!*spp) {
        *spp = str_make3(RUN_POOL, 0);
        (*spp)->len = 0;
        (*spp)->s[0] = '\0';
    }

    src = v->v.s;

    if (src == *spp) {
        src = str_dup(RUN_POOL, *spp);
        free_src = 1;
    }

    if ((flags & 4) && (flags & 1)) {
        from = raw_from;

        if (from < 0)
            from = (*spp)->len + from + 1;

        if (from < 1)
            run_error(SUBSTR_ERR, "Substring specifier start < 1");

        if ((*spp)->len < from)
            str_extend(RUN_POOL, spp, from);

        (*spp)->s[from - 1] = src->len ? src->s[0] : ' ';

        if (free_src)
            mem_free(src);

        return;
    }

    bc_substr_bounds_assign(*spp, flags, raw_from, raw_to, &from, &to);

    if ((*spp)->len < to)
        str_extend(RUN_POOL, spp, to);

    str_partcpy2(*spp, src, from, to);

    if (free_src)
        mem_free(src);
}

PRIVATE void bc_load_strings(const unsigned char *data, unsigned long total,
                             unsigned long offset, unsigned long size,
                             char ***out, unsigned long *out_count) {
    unsigned long count;
    unsigned long i;
    unsigned long pos;
    unsigned long len;
    char **table;

    if (size < 4)
        run_error(COMPILE_ERR, "Corrupt bytecode: STRINGS section too short");

    if (!bc_read_u32(data, total, offset, &count))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid STRINGS section");

    table = (char **) calloc(count ? count : 1, sizeof(char *));

    if (!table)
        run_error(COMPILE_ERR, "Out of memory while loading bytecode strings");

    pos = offset + 4;

    for (i = 0; i < count; i++) {
        if (!bc_read_u32(data, total, pos, &len))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid STRINGS entry");

        pos += 4;

        if (!bc_can_read(total, pos, len))
            run_error(COMPILE_ERR, "Corrupt bytecode: truncated string payload");

        table[i] = (char *) malloc(len + 1);

        if (!table[i])
            run_error(COMPILE_ERR, "Out of memory while loading bytecode strings");

        memcpy(table[i], data + pos, len);
        table[i][len] = '\0';
        pos += len;
    }

    *out = table;
    *out_count = count;
}

PRIVATE void bc_load_ids(const unsigned char *data, unsigned long total,
                         unsigned long offset, unsigned long size,
                         char **strings, unsigned long nr_strings,
                         struct bc_rt_id **out, unsigned long *out_count) {
    unsigned long count;
    unsigned long i;
    unsigned long pos;
    unsigned long str_idx;
    struct bc_rt_id *ids;

    if (size < 4)
        run_error(COMPILE_ERR, "Corrupt bytecode: IDS section too short");

    if (!bc_read_u32(data, total, offset, &count))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid IDS section");

    ids = (struct bc_rt_id *) calloc(count ? count : 1, sizeof(struct bc_rt_id));

    if (!ids)
        run_error(COMPILE_ERR, "Out of memory while loading bytecode ids");

    pos = offset + 4;

    for (i = 0; i < count; i++) {
        if (!bc_can_read(total, pos, 8))
            run_error(COMPILE_ERR, "Corrupt bytecode: IDS entry out of bounds");

        if (!bc_read_u32(data, total, pos, &str_idx))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid IDS entry");

        if (str_idx >= nr_strings)
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid IDS string index");

        ids[i].id = id_search(strings[str_idx]);
        pos += 8;
    }

    *out = ids;
    *out_count = count;
}

PRIVATE void bc_load_consts(const unsigned char *data, unsigned long total,
                            unsigned long offset, unsigned long size,
                            char **strings, unsigned long nr_strings,
                            struct bc_rt_const **out,
                            unsigned long *out_count) {
    unsigned long count;
    unsigned long i;
    unsigned long pos;
    unsigned long str_idx;
    struct bc_rt_const *consts;
    char *endptr;

    if (size < 4)
        run_error(COMPILE_ERR, "Corrupt bytecode: CONST section too short");

    if (!bc_read_u32(data, total, offset, &count))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid CONST section");

    consts = (struct bc_rt_const *) calloc(count ? count : 1,
                                           sizeof(struct bc_rt_const));

    if (!consts)
        run_error(COMPILE_ERR, "Out of memory while loading bytecode consts");

    pos = offset + 4;

    for (i = 0; i < count; i++) {
        if (!bc_can_read(total, pos, 8))
            run_error(COMPILE_ERR, "Corrupt bytecode: CONST entry out of bounds");

        consts[i].kind = data[pos];

        if (!bc_read_u32(data, total, pos + 4, &str_idx))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid CONST entry");

        if (str_idx >= nr_strings)
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid CONST string index");

        consts[i].str_idx = str_idx;

        if (consts[i].kind == BC_CONST_INT) {
            consts[i].ival = strtol(strings[str_idx], &endptr, 10);

            if (*endptr)
                run_error(COMPILE_ERR, "Corrupt bytecode: invalid integer constant");
        } else if (consts[i].kind == BC_CONST_FLOAT) {
            consts[i].fval = strtod(strings[str_idx], &endptr);

            if (*endptr)
                run_error(COMPILE_ERR, "Corrupt bytecode: invalid float constant");
        } else if (consts[i].kind != BC_CONST_STRING)
            run_error(COMPILE_ERR, "Corrupt bytecode: unknown constant kind");

        pos += 8;
    }

    *out = consts;
    *out_count = count;
}

PRIVATE struct bc_value bc_const_value(struct bc_rt_const *consts,
                                       unsigned long nr_consts,
                                       char **strings,
                                       unsigned long idx) {
    struct bc_value v;

    v.type = V_ERROR;
    v.owns_string = 0;

    if (idx >= nr_consts)
        run_error(COMPILE_ERR, "Bytecode constant index out of range");

    if (consts[idx].kind == BC_CONST_INT) {
        v.type = V_INT;
        v.v.i = consts[idx].ival;
        return v;
    }

    if (consts[idx].kind == BC_CONST_FLOAT) {
        v.type = V_FLOAT;
        v.v.f = consts[idx].fval;
        return v;
    }

    v.type = V_STRING;
    v.owns_string = 1;
    v.v.s = str_make(RUN_POOL, strings[consts[idx].str_idx], 0);
    return v;
}

PRIVATE struct string *bc_char_cache[256];

PRIVATE void bc_char_cache_reset() {
    memset(bc_char_cache, 0, sizeof(bc_char_cache));
}

PRIVATE struct string *bc_char_cache_get(unsigned char ch) {
    struct string *s = bc_char_cache[(unsigned int) ch];

    if (!s) {
        s = str_make3(RUN_POOL, 1);
        s->len = 1;
        s->s[0] = (char) ch;
        s->s[1] = '\0';
        bc_char_cache[(unsigned int) ch] = s;
    }

    return s;
}

struct bc_rt_trap_scope {
    unsigned long handler_pc;
    unsigned long end_pc;
    unsigned long arm_pc;
    unsigned long frame_depth;
    unsigned long stack_depth;
    struct sym_env *env;
    int active;
};

enum bc_frame_kind { BC_BINDING, BC_RUNNING, BC_INDEX, BC_FRAGMENT, BC_EVAL, BC_IO };

struct bc_io {
    long number, bytes;
    int writing;
    char format[32];
    char *line, *cursor, *prompt;
    struct string **slice;
};

struct bc_frame {
    enum bc_frame_kind kind;
    struct bc_routine *routine;
    struct bc_unit *caller_unit, *dynamic;
    struct bc_io *io;
    struct sym_env *parent;
    unsigned long argc;
    struct bc_value *temps;
    unsigned long return_pc;
    unsigned long stack_base;
    unsigned long trap_base;
    struct sym_env *env;
    struct sym_env *caller_env;
    struct comal_line *caller;
    unsigned long bound;
    /* Index evaluation and NAME use the same unwind path as calls. */
    struct var_item *array;
    struct arr_dim *dimension;
    long offset;
    int reference;
    enum VAL_TYPE result_type;
};

enum bc_action { BC_FAILED, BC_FINISHED, BC_END, BC_SUSPEND, BC_CHAIN };

struct bc_data_item {
    unsigned long line, entry;
};

/* A diagnostic record shares the line-printing interface with RUN. It
 * contains only a line number and already formatted text from the image. */
struct bc_source {
    struct comal_line line;
    struct comal_line_data ld;
};

struct bc_unit {
    struct bc_routine_table routines;
    struct bc_source *source;
    struct comal_line *globals;
    struct bc_data_item *data;
    unsigned long nr_data;
    struct bc_instr *code;
    struct bc_rt_id *ids;
    struct bc_rt_const *consts;
    char **strings;
    unsigned long nr_instr, nr_ids, nr_consts, nr_strings;
};

struct bc_vm {
    struct bc_unit main, *unit;
    struct sym_env *root;
    unsigned long cursor;
    struct comal_line *paused_line;
    struct sym_env *paused_env;
    int paused_traps;
    unsigned long pc;
    struct bc_stack stack;
    struct bc_value *main_temps;
    struct bc_frame *frames;
    unsigned long depth, frame_cap, call_depth, inspect_depth;
    struct bc_rt_trap_scope *traps;
    unsigned long nr_traps, trap_cap;
};

PRIVATE void bc_free_unit(struct bc_unit *unit) {
    unsigned long i;
    if (unit->routines.items)
        for (i = 1; i < unit->routines.count; i++) {
            struct bc_routine *r = &unit->routines.items[i];
            if (r->cached) {
                bc_free_unit(r->cached);
                free(r->cached);
            }
            if (r->decl.lc.pfrec.staticenv)
                sym_freeenv(r->decl.lc.pfrec.staticenv, 0);
        }
    free(unit->source);
    free(unit->routines.items);
    free(unit->routines.params);
    free(unit->data);
    free(unit->code);
    free(unit->ids);
    free(unit->consts);
    bc_free_string_table(unit->strings, unit->nr_strings);
}

PRIVATE void bc_decode_unit(struct bc_unit *unit, const unsigned char *data,
                            unsigned long total) {
    unsigned long off, size, i, n = 0;
    bc_find_section(data, total, BC_SEC_CODE, &off, &size, 1);
    bc_load_code(data, total, off, size, &unit->code, &unit->nr_instr);
    bc_find_section(data, total, BC_SEC_STRINGS, &off, &size, 1);
    bc_load_strings(data, total, off, size, &unit->strings, &unit->nr_strings);
    bc_find_section(data, total, BC_SEC_IDS, &off, &size, 1);
    bc_load_ids(data, total, off, size, unit->strings, unit->nr_strings,
                &unit->ids, &unit->nr_ids);
    bc_find_section(data, total, BC_SEC_CONST, &off, &size, 1);
    bc_load_consts(data, total, off, size, unit->strings, unit->nr_strings,
                   &unit->consts, &unit->nr_consts);
    bc_load_routines(data, total, unit->nr_ids, unit->nr_instr, &unit->routines);
    bc_find_section(data, total, BC_SEC_SRCLINES, &off, &size, 1);
    if (size < 4 || !bc_read_u32(data, total, off, &n) || n > (size - 4) / 4)
        run_error(COMPILE_ERR, "Invalid source map");
    unit->source = calloc(n + 1, sizeof(*unit->source));
    if (!unit->source)
        run_error(COMPILE_ERR, "Out of memory loading source map");
    for (i = 0; i < unit->nr_instr; i++) {
        struct bc_instr *op = &unit->code[i];
        if (op->opcode == BC_OP_LINE) {
            struct bc_source *src;
            if (op->op2 >= n || op->op1 >= unit->nr_strings || op->op0 > LONG_MAX)
                run_error(COMPILE_ERR, "Invalid LINE record");
            src = &unit->source[op->op2];
            src->ld.lineno = (long)op->op0;
            src->line.ld = &src->ld;
            src->line.cmd = BC_SOURCE_LINE;
            src->line.lc.source_text = unit->strings[op->op1];
        }
    }
    /* Symbol services use declaration identity, lexical links and STATIC
     * storage. Build just this metadata from ROUTINES, without any bodies. */
    for (i = 1; i < unit->routines.count; i++) {
        struct bc_routine *r = &unit->routines.items[i];
        struct proc_func_rec *pf = &r->decl.lc.pfrec;
        struct comal_line **list = &unit->globals;
        r->unit = unit;
        r->decl.cmd = r->kind == BC_MODULE ? moduleSYM : r->kind == BC_PROC ? procSYM : funcSYM;
        pf->id = unit->ids[r->id].id;
        pf->closed = r->closed;
        if (r->parent) {
            pf->fatherproc = &unit->routines.items[r->parent].decl;
            pf->level = pf->fatherproc->lc.pfrec.level + 1;
            list = &pf->fatherproc->lc.pfrec.localproc;
        }
        pf->proclink = *list;
        *list = &r->decl;
    }
    bc_find_section(data, total, BC_SEC_DATA, &off, &size, 1);
    if (size < 4 || !bc_read_u32(data, total, off, &unit->nr_data)
        || unit->nr_data > (size - 4) / 8)
        run_error(COMPILE_ERR, "Invalid DATA section");
    if (!unit->nr_data)
        return;
    unit->data = calloc(unit->nr_data, sizeof(*unit->data));
    if (!unit->data)
        run_error(COMPILE_ERR, "Out of memory loading DATA");
    off += 4;
    for (i = 0; i < unit->nr_data; i++, off += 8) {
        if (!bc_read_u32(data, total, off, &unit->data[i].line)
            || !bc_read_u32(data, total, off + 4, &unit->data[i].entry)
            || unit->data[i].entry >= unit->routines.items[0].end)
            run_error(COMPILE_ERR, "Invalid DATA entry");
    }
}

PRIVATE void *bc_grow_stack(void *data, unsigned long *cap, size_t item_size) {
    unsigned long n = *cap ? *cap * 2 : 16;
    void *p;

    if (n < *cap || n > (size_t) -1 / item_size)
        run_error(COMPILE_ERR, "VM stack capacity exceeded");
    p = realloc(data, n * item_size);
    if (!p)
        run_error(COMPILE_ERR, "Out of memory growing VM stack");
    *cap = n;
    return p;
}

PRIVATE void bc_rt_trap_disarm(struct bc_rt_trap_scope *scope) {
    if (scope->active) {
        scope->active = 0;
        curenv->nrtraps--;
    }
}

PRIVATE void bc_trim_traps(struct bc_vm *vm, unsigned long depth) {
    while (vm->nr_traps > depth)
        bc_rt_trap_disarm(&vm->traps[--vm->nr_traps]);
}

PRIVATE void bc_trim_values(struct bc_stack *st, unsigned long depth) {
    while (st->size > depth)
        bc_value_free(&st->data[--st->size]);
}

PRIVATE unsigned long bc_frame_base(struct bc_vm *vm) {
    return vm->depth ? vm->frames[vm->depth - 1].stack_base : 0;
}

PRIVATE void bc_keep_operands(struct bc_vm *vm, unsigned long top) {
    unsigned long i;
    for (i = bc_frame_base(vm); i < top; i++)
        bc_keep_value(&vm->stack.data[i]);
}

PRIVATE struct bc_value *bc_new_temps(struct bc_routine *r) {
    struct bc_value *temps = r->nr_temps ? calloc(r->nr_temps, sizeof(*temps)) : NULL;
    if (r->nr_temps && !temps)
        run_error(COMPILE_ERR, "Out of memory allocating FOR temporaries");
    return temps;
}

PRIVATE struct bc_value *bc_temp(struct bc_vm *vm, unsigned long slot) {
    struct bc_frame *frame = vm->depth ? &vm->frames[vm->depth - 1] : NULL;
    struct bc_routine *r = frame ? frame->routine : &vm->main.routines.items[0];
    if (!r || slot >= r->nr_temps)
        run_error(COMPILE_ERR, "Bytecode temporary out of range");
    return (frame ? frame->temps : vm->main_temps) + slot;
}

/* Pending calls, array subscripts and delayed expressions are continuations
 * on the same stack. No pointer into frames survives a stack growth. */
PRIVATE struct bc_frame *bc_push_frame(struct bc_vm *vm, enum bc_frame_kind kind) {
    struct bc_frame *frame;

    bc_keep_operands(vm, vm->stack.size);
    if (vm->depth == vm->frame_cap)
        vm->frames = bc_grow_stack(vm->frames, &vm->frame_cap, sizeof(*frame));
    frame = &vm->frames[vm->depth++];
    memset(frame, 0, sizeof(*frame));
    frame->kind = kind;
    frame->stack_base = vm->stack.size;
    frame->trap_base = vm->nr_traps;
    frame->caller_unit = vm->unit;
    frame->caller = curenv->curline;
    frame->caller_env = curenv->curenv;
    return frame;
}

PRIVATE void bc_leave_frame(struct bc_vm *vm) {
    struct bc_frame *frame = &vm->frames[--vm->depth];

    bc_trim_traps(vm, frame->trap_base);
    bc_trim_values(&vm->stack, frame->stack_base);
    vm->unit = frame->caller_unit;
    curenv->curline = frame->caller;
    curenv->curenv = frame->caller_env;
    if (frame->kind == BC_RUNNING)
        vm->call_depth--;
    free(frame->temps);
    if (frame->io) {
        free(frame->io->line);
        free(frame->io);
    }
    if (frame->env && frame->routine->kind != BC_MODULE)
        sym_freeenv(frame->env, 0);
    if (frame->dynamic) {
        bc_free_unit(frame->dynamic);
        free(frame->dynamic);
    }
    vm->pc = frame->return_pc;
}

PRIVATE struct bc_frame *bc_top(struct bc_vm *vm) {
    if (!vm->depth)
        run_error(COMPILE_ERR, "Bytecode frame stack underflow");
    return &vm->frames[vm->depth - 1];
}

/* A declaration alone is insufficient when the enclosing routine recurses.
 * Resolve in the evaluation environment, which can itself be a NAME capture. */
PRIVATE struct bc_routine *bc_handle(struct bc_vm *vm, struct id_rec *id, int kind,
                                      unsigned long target, struct sym_env **parent) {
    struct sym_item *sym = kind == BC_MODULE ? NULL : sym_search(curenv->curenv, id,
                                      kind == BC_PROC ? S_PROCVAR : S_FUNCVAR);
    struct bc_routine *r = NULL;
    struct sym_env *env;
    unsigned long i;

    if (sym) {
        *parent = sym->data.routine.lexical;
        return sym->data.routine.target;
    }
    if (target) {
        if (target >= vm->unit->routines.count)
            run_error(COMPILE_ERR, "Invalid bytecode target");
        r = &vm->unit->routines.items[target];
    } else {
        /* DATA runs in the reader's lexical scope. The same lookup handles
         * calls from a separately compiled segment back to its importer. */
        for (env = curenv->curenv; env && env->compiled; env = env->lexical) {
            struct bc_unit *unit = env->compiled->unit;
            for (i = 1; i < unit->routines.count; i++) {
                struct bc_routine *candidate = &unit->routines.items[i];
                if (candidate->decl.lc.pfrec.fatherproc == env->curproc &&
                    candidate->kind == kind && candidate->decl.lc.pfrec.id == id) {
                    *parent = env;
                    return candidate;
                }
            }
        }
        for (i = 1; i < vm->main.routines.count; i++) {
            struct bc_routine *candidate = &vm->main.routines.items[i];
            if (candidate->kind == kind && candidate->decl.lc.pfrec.id == id &&
                (!candidate->parent || candidate->exported)) {
                r = candidate;
                if (!r->parent)
                    break;
            }
        }
    }
    if (!r)
        return NULL;
    if (r->kind != kind)
        run_error(COMPILE_ERR, "Invalid bytecode routine handle");
    env = vm->root;
    if (r->parent) {
        struct bc_routine *owner = &r->unit->routines.items[r->parent];
        if (owner->kind == BC_MODULE)
            env = owner->decl.lc.pfrec.staticenv;
        else {
            env = curenv->curenv;
            while (env && env->curproc != &owner->decl)
                env = env->lexical;
        }
    }
    if (!env)
        run_error(COMPILE_ERR, "Inactive lexical parent for %s", id->id_name);
    *parent = env;
    return r;
}

PRIVATE void bc_begin_index(struct bc_vm *vm, struct var_item *var, unsigned long argc,
                            unsigned long resume) {
    struct bc_frame *frame;

    if (!var->array)
        run_error(ARRAY_ERR, "Unexpected array indices");
    if (argc != (unsigned long) var->array->nrdims)
        run_error(ARRAY_ERR, argc > (unsigned long) var->array->nrdims
                  ? "Too many indices provided" : "Too few indices provided");
    frame = bc_push_frame(vm, BC_INDEX);
    frame->array = var;
    frame->dimension = var->array->dimroot;
    frame->reference = resume != 0;
    frame->return_pc = resume;
}

PRIVATE void bc_call(struct bc_vm *vm);

PRIVATE void bc_begin_binding(struct bc_vm *vm, struct bc_frame *frame) {
    struct bc_routine *r = frame->routine;
    vm->unit = frame->caller_unit;
    vm->pc = frame->return_pc;
    frame->env = sym_newenv(r->closed || r->kind == BC_MODULE, curenv->curenv,
                            NULL, &r->decl, r->decl.lc.pfrec.id->id_name);
    frame->env->lexical = frame->parent;
    frame->env->compiled = r;
    if (r->kind == BC_MODULE)
        r->decl.lc.pfrec.staticenv = frame->env;
    if (frame->argc)
        vm->pc++;
    else
        bc_call(vm);
}

/* Only the loader needs a parsed segment. Isolate its allocations and
 * restore the scanner's namespace even if opening or scanning fails. */
PRIVATE struct bc_buf bc_compile_segment(struct bc_vm *vm, struct bc_routine *r,
                                          char *path) {
    struct seg_des seg = {0};
    struct comal_line signature = r->decl;
    struct parm_list **tail = &signature.lc.pfrec.parmroot;
    struct mem_pool *saved_pool = curenv->program_pool;
    struct comal_line *saved_globals = curenv->globalproc;
    struct mem_pool *pool = pool_new();
    struct bc_buf image;
    unsigned long i;
    jmp_buf saved;
    memcpy(saved, ERRBUF, sizeof(saved));
    if (setjmp(ERRBUF)) {
        memcpy(ERRBUF, saved, sizeof(saved));
        curenv->program_pool = saved_pool;
        curenv->globalproc = saved_globals;
        pool_free(pool);
        longjmp(ERRBUF, 666);
    }
    curenv->program_pool = pool;
    curenv->globalproc = vm->main.globals;
    for (i = 0; i < r->param_count; i++) {
        static const int modes[] = {0, refSYM, nameSYM, procSYM, funcSYM};
        struct bc_param *param = &r->unit->routines.params[r->first_param + i];
        struct parm_list *p = GETCORE_PRIVATE(pool, struct parm_list);
        p->id = r->unit->ids[param->id].id;
        p->array = param->array;
        p->ref = modes[param->mode];
        *tail = p;
        tail = &p->next;
    }
    *tail = NULL;
    /* Include exported procedures in the scanner's view of the host.
     * Do not relink the persistent module's private declaration list. */
    for (i = 1; i < vm->main.routines.count; i++) {
        struct bc_routine *export = &vm->main.routines.items[i];
        if (export->exported) {
            struct comal_line *alias = GETCORE_PRIVATE(pool, struct comal_line);
            *alias = export->decl;
            alias->lc.pfrec.proclink = curenv->globalproc;
            curenv->globalproc = alias;
        }
    }
    seg.compiled_caller = 1;
    seg.has_data = vm->main.nr_data != 0;
    seg.extdef = &signature;
    seg.lineroot = expand_fromfile(path);
    seg_total_scan(&seg);
    seg_proccheck(&signature, seg.procdef);
    image = bc_compile_unit(seg.lineroot, 0, NULL, 0);
    curenv->program_pool = saved_pool;
    curenv->globalproc = saved_globals;
    pool_free(pool);
    memcpy(ERRBUF, saved, sizeof(saved));
    return image;
}

PRIVATE void bc_link(struct bc_vm *vm) {
    struct bc_frame *frame = bc_top(vm);
    struct bc_routine *r = frame->routine;
    struct bc_buf image;
    struct bc_value *filename;
    struct bc_unit *unit;

    if (frame->kind != BC_BINDING || !r->link || vm->stack.size != frame->stack_base + 1)
        run_error(COMPILE_ERR, "Invalid LINK");
    filename = &vm->stack.data[frame->stack_base];
    if (filename->type != V_STRING)
        run_error(TYPE_ERR, "External filename must be a string");
    image = bc_compile_segment(vm, r, filename->v.s->s);
    bc_trim_values(&vm->stack, frame->stack_base);
    unit = frame->dynamic = calloc(1, sizeof(*unit));
    if (!unit)
        run_error(COMPILE_ERR, "Out of memory loading external segment");
    bc_decode_unit(unit, image.data, image.size);
    bc_buf_free(&image);
    if (unit->routines.count < 2 || unit->routines.items[1].link)
        run_error(EXT_ERR, "External segment has no routine body");
    if (r->link == BC_STATIC_LINK) {
        r->cached = unit;
        frame->dynamic = NULL;
    }
    frame->routine = &unit->routines.items[1];
    if (bytecode_stats)
        bytecode_stats->links++;
    bc_begin_binding(vm, frame);
}

/* With no actuals, RESOLVE completes a load or invokes a routine directly.
 * Otherwise it prepares a binding or index frame for ARG ... CALL. */
PRIVATE void bc_resolve(struct bc_vm *vm, struct bc_instr op) {
    struct id_rec *id;
    struct sym_item *sym;
    struct sym_env *parent;
    struct bc_routine *r;
    struct bc_frame *frame;
    int kind = op.flags & ~BC_WHOLE_ARRAY;

    if (op.op0 >= vm->unit->nr_ids)
        run_error(COMPILE_ERR, "Invalid bytecode identifier");
    id = vm->unit->ids[op.op0].id;
    if (kind == BC_FUNC) {
        sym = sym_search(curenv->curenv, id, S_VAR);
        if (sym) {
            struct var_item *var = sym->data.var;
            struct bc_value value = {0};
            if (op.op2) {
                bc_begin_index(vm, var, op.op2, 0);
                vm->pc++;
                return;
            }
            if (op.flags & BC_WHOLE_ARRAY) {
                if (!var->array)
                    run_error(ARRAY_ERR, "%s is not an array", id->id_name);
                value.type = V_ARRAY;
                value.v.a = var;
            } else {
                if (var->array)
                    run_error(ARRAY_ERR, var->type == V_STRING
                              ? "Missing string array indices on %s"
                              : "Missing array indices for %s", id->id_name);
                value = bc_read_storage(var, var_data(var));
            }
            bc_stack_push(&vm->stack, value);
            vm->pc++;
            return;
        }

        sym = sym_search(curenv->curenv, id, S_NAME);
        if (sym) {
            struct name_rec *name = sym->data.name;
            if (op.op2 || (op.flags & BC_WHOLE_ARRAY))
                run_error(NAME_ERR, "NAMEs can't take parameters or dimensions");
            if (!name->unit || name->entry_pc >= name->unit->nr_instr)
                run_error(COMPILE_ERR, "Invalid NAME entry");
            frame = bc_push_frame(vm, BC_FRAGMENT);
            frame->result_type = id->type;
            frame->return_pc = vm->pc + 1;
            curenv->curenv = name->env;
            vm->unit = name->unit;
            vm->pc = name->entry_pc;
            if (bytecode_stats)
                bytecode_stats->name_reads++;
            return;
        }
    }

    r = bc_handle(vm, id, kind, op.op1, &parent);
    if (!r)
        run_error(UNFUNC_ERR, "Unknown identifier %s", id->id_name);
    frame = bc_push_frame(vm, BC_BINDING);
    frame->routine = r;
    frame->parent = parent;
    frame->argc = op.op2;
    frame->return_pc = vm->pc;
    if (bytecode_stats && !op.op1 &&
        sym_search(curenv->curenv, id, kind == BC_PROC ? S_PROCVAR : S_FUNCVAR))
        bytecode_stats->indirect_calls++;
    if (r->link) {
        if (!r->cached) {
            vm->unit = r->unit;
            vm->pc = r->start;
            return;
        }
        frame->routine = &r->cached->routines.items[1];
    }
    bc_begin_binding(vm, frame);
}

PRIVATE struct bc_param *bc_next_param(struct bc_vm *vm, struct bc_frame *frame) {
    if (frame->kind != BC_BINDING)
        run_error(COMPILE_ERR, "ARG outside a pending call");
    if (frame->bound >= frame->routine->param_count)
        run_error(PARM_ERR, "Too much parameters provided");
    return &frame->routine->unit->routines.params[frame->routine->first_param + frame->bound];
}

PRIVATE struct sym_item *bc_bind(struct bc_frame *frame, struct id_rec *id,
                                 enum SYM_TYPE type, void *value) {
    struct sym_item *item = sym_enter(frame->env, id, type, value);
    if (!item)
        run_error(PARM_ERR, "Duplicate parameter %s", id->id_name);
    frame->bound++;
    return item;
}

PRIVATE void bc_bind_storage(struct bc_vm *vm, struct var_item *var, void *ptr,
                             int whole) {
    struct bc_frame *frame = bc_top(vm);
    struct bc_param *param = bc_next_param(vm, frame);
    struct id_rec *id = frame->routine->unit->ids[param->id].id;
    struct var_item *bound;

    if (param->mode == BC_REF) {
        if (id->type != var->type)
            run_error(PARM_ERR, "REF parameter %s wrong type", id->id_name);
        if (param->array != whole)
            run_error(PARM_ERR, "REF parameter %s should %sbe an array",
                      id->id_name, whole ? "not " : "");
        bound = var_refvar(var, whole ? V_ARRAY : var->type, var->strlen, ptr);
    } else {
        if (!whole)
            run_error(PARM_ERR, "Parameter %s should be an array()", id->id_name);
        if (id->type != var->type)
            run_error(PARM_ERR, "Type difference in value pass of array");
        bound = var_copy_array(var);
    }
    bc_bind(frame, id, S_VAR, bound);
}

PRIVATE void bc_bind_handle(struct bc_vm *vm, struct bc_frame *frame,
                            struct bc_param *param, struct bc_instr arg,
                            struct bc_instr actual) {
    int proc = param->mode == BC_PROC_PARAM;
    struct id_rec *id = frame->routine->unit->ids[param->id].id;
    struct id_rec *source;
    struct sym_env *parent;
    struct bc_routine *target;
    struct sym_item *item;

    if (!(arg.flags & BC_ARG_LVALUE) || actual.opcode != BC_OP_RESOLVE
        || (actual.flags & BC_WHOLE_ARRAY))
        run_error(ID_ERR, "Expression is not an identifier");
    if (arg.flags & BC_ARG_SLICE)
        run_error(ID_ERR, "Expression should be an identifier only (no substring spec.)");
    if (actual.op2)
        run_error(ID_ERR, "Expression should be an identifier only (no parm's or dim's)");
    source = vm->unit->ids[actual.op0].id;
    target = bc_handle(vm, source, proc ? BC_PROC : BC_FUNC,
                       proc ? arg.op1 : actual.op1, &parent);
    if (!target)
        run_error(PARM_ERR, "%s %s not found", proc ? "PROC" : "FUNC", source->id_name);
    if (source->type != id->type)
        run_error(PARM_ERR, "FUNC types differ (%s, %s)", source->id_name, id->id_name);
    item = bc_bind(frame, id, proc ? S_PROCVAR : S_FUNCVAR, &target->decl);
    item->data.routine.target = target;
    item->data.routine.lexical = parent;
}

PRIVATE void bc_argument(struct bc_vm *vm, struct bc_instr arg) {
    struct bc_frame *frame = bc_top(vm);
    struct bc_param *param;
    struct id_rec *id;
    struct bc_instr actual;

    if (arg.op0 <= vm->pc + 1 || arg.op0 >= vm->unit->nr_instr
        || vm->unit->code[arg.op0 - 1].opcode != BC_OP_ARG_END)
        run_error(COMPILE_ERR, "Invalid bytecode argument range");
    if (frame->kind == BC_INDEX) {
        vm->pc++;
        return;
    }
    param = bc_next_param(vm, frame);
    id = frame->routine->unit->ids[param->id].id;
    actual = vm->unit->code[vm->pc + 1];
    if (actual.opcode == BC_OP_RESOLVE && actual.op0 >= vm->unit->nr_ids)
        run_error(COMPILE_ERR, "Invalid bytecode argument identifier");

    if (param->mode == BC_NAME) {
        struct name_rec *name;
        if ((id->type == V_STRING) != !!(arg.flags & BC_ARG_STRING))
            run_error(PARM_ERR, "NAME expression is of the wrong type");
        name = name_new(curenv->curenv, NULL);
        name->unit = vm->unit;
        name->entry_pc = vm->pc + 1;
        bc_bind(frame, id, S_NAME, name);
    } else if (param->mode == BC_PROC_PARAM || param->mode == BC_FUNC_PARAM)
        bc_bind_handle(vm, frame, param, arg, actual);
    else if (param->mode == BC_REF || param->array) {
        struct sym_item *sym;
        struct var_item *var;
        if (!(arg.flags & BC_ARG_LVALUE) || actual.opcode != BC_OP_RESOLVE)
            run_error(LVAL_ERR, "Expression is not an lvalue");
        sym = sym_search(curenv->curenv, vm->unit->ids[actual.op0].id, S_VAR);
        if (!sym)
            run_error(LVAL_ERR, "Lvalue is not a variable in current environment");
        if (arg.flags & BC_ARG_SLICE)
            run_error(LVAL_ERR, "This string lvalue cannot have a substring specifier");
        var = sym->data.var;
        if (actual.op2) {
            /* Execute just the subscript fragments. CALL will bind the
             * checked element and resume after the entire argument. */
            bc_begin_index(vm, var, actual.op2, arg.op0);
            vm->pc += 2;
            return;
        }
        bc_bind_storage(vm, var, var_data(var), var->array != NULL);
    } else {
        vm->pc++;
        return;
    }
    vm->pc = arg.op0;
}

PRIVATE void bc_end_argument(struct bc_vm *vm) {
    struct bc_frame *frame = bc_top(vm);
    struct bc_value *value;

    if (vm->stack.size != frame->stack_base + 1)
        run_error(COMPILE_ERR, "Unbalanced argument expression");
    value = &vm->stack.data[frame->stack_base];
    if (frame->kind == BC_EVAL) {
        struct bc_value result = bc_stack_pop(&vm->stack);
        bc_leave_frame(vm);
        bc_stack_push(&vm->stack, result);
        return;
    }
    if (frame->kind == BC_FRAGMENT) {
        /* End of a delayed expression. Convert to the NAME's declared type. */
        struct bc_value result;
        if (frame->result_type == V_INT)
            value->v.i = bc_value_to_long(value, 0);
        else if (frame->result_type == V_FLOAT)
            value->v.f = bc_value_to_double(value);
        else if (value->type != V_STRING)
            run_error(TYPE_ERR, "String NAME result expected");
        value->type = frame->result_type;
        result = bc_stack_pop(&vm->stack);
        bc_leave_frame(vm);
        bc_stack_push(&vm->stack, result);
        return;
    }
    if (frame->kind == BC_INDEX) {
        struct arr_dim *dim = frame->dimension;
        long index = bc_value_to_long(value, 1);
        if (!dim)
            run_error(ARRAY_ERR, "Too many indices provided");
        if (index < dim->bottom || index > dim->top)
            run_error(ARRAY_ERR, index < dim->bottom ? "Index below DIMensioned bottom"
                                                     : "Index above DIMensioned top");
        frame->offset = frame->offset * (dim->top - dim->bottom + 1) + index - dim->bottom;
        frame->dimension = dim->next;
    } else {
        struct bc_param *param = bc_next_param(vm, frame);
        struct id_rec *id = frame->routine->unit->ids[param->id].id;
        struct var_item *var = var_newvar(id->type, NULL, LONG_MAX);
        bc_bind(frame, id, S_VAR, var);
        val_copy(&var->data, value->type == V_STRING ? (void *) value->v.s : &value->v,
                 id->type, value->type);
    }
    bc_trim_values(&vm->stack, frame->stack_base);
    vm->pc++;
}

PRIVATE void bc_call(struct bc_vm *vm) {
    struct bc_frame *frame = bc_top(vm);

    if (vm->stack.size != frame->stack_base)
        run_error(COMPILE_ERR, "Unbalanced bytecode call");
    if (frame->kind == BC_INDEX) {
        struct var_item *var = frame->array;
        void *ptr;
        int reference = frame->reference;
        if (frame->dimension)
            run_error(ARRAY_ERR, "Too few indices provided");
        ptr = (char *) var_data(var) + frame->offset * type_size(var->type);
        if (!reference)
            frame->return_pc = vm->pc + 1;
        bc_leave_frame(vm);
        if (reference)
            bc_bind_storage(vm, var, ptr, 0);
        else
            bc_stack_push(&vm->stack, bc_read_storage(var, ptr));
        return;
    }

    if (frame->kind != BC_BINDING)
        run_error(COMPILE_ERR, "CALL without RESOLVE");
    if (frame->bound != frame->routine->param_count)
        run_error(PARM_ERR, "Too few parameters provided");
    frame->temps = bc_new_temps(frame->routine);
    frame->kind = BC_RUNNING;
    frame->return_pc = vm->pc + 1;
    curenv->curenv = frame->env;
    vm->unit = frame->routine->unit;
    vm->pc = frame->routine->start;
    vm->call_depth++;
    if (bytecode_stats) {
        bytecode_stats->calls++;
        if (vm->call_depth > bytecode_stats->peak_frames)
            bytecode_stats->peak_frames = vm->call_depth;
    }
}

PRIVATE void bc_return(struct bc_vm *vm, struct bc_rt_id *ids, int has_value) {
    struct bc_frame *frame;
    struct bc_value result;

    frame = bc_top(vm);
    if (frame->kind != BC_RUNNING)
        run_error(COMPILE_ERR, "Bytecode return outside a routine");
    if (frame->routine->kind == BC_FUNC && !has_value)
        run_error(NORETURN_ERR, "Should have RETURNed by now");
    if ((has_value && frame->routine->kind != BC_FUNC)
        || vm->stack.size != frame->stack_base + has_value)
        run_error(COMPILE_ERR, "Unbalanced bytecode return");

    if (has_value) {
        enum VAL_TYPE type = ids[frame->routine->id].id->type;
        struct bc_value *v = &vm->stack.data[frame->stack_base];

        if (type == V_INT)
            v->v.i = bc_value_to_long(v, 1);
        else if (type == V_FLOAT)
            v->v.f = bc_value_to_double(v);
        else if (v->type != V_STRING)
            run_error(TYPE_ERR, "String function result expected");
        v->type = type;
        bc_keep_value(v);
        result = bc_stack_pop(&vm->stack);
    }
    bc_leave_frame(vm);
    if (has_value)
        bc_stack_push(&vm->stack, result);
    if (bytecode_stats)
        bytecode_stats->returns++;
}

PRIVATE int bc_handle_error(struct bc_vm *vm) {
    struct bc_rt_trap_scope *scope;

    /* An error in a handler propagates to the next armed trap. */
    unsigned long floor = vm->inspect_depth ? vm->frames[vm->inspect_depth - 1].trap_base : 0;
    while (vm->nr_traps > floor && !vm->traps[vm->nr_traps - 1].active)
        vm->nr_traps--;
    if (vm->nr_traps == floor)
        return 0;
    scope = &vm->traps[vm->nr_traps - 1];
    bc_rt_trap_disarm(scope);
    while (vm->depth > scope->frame_depth)
        bc_leave_frame(vm);
    bc_trim_values(&vm->stack, scope->stack_depth);
    curenv->curenv = scope->env;
    curenv->errline = NULL;
    curenv->error = 0;
    mem_free(curenv->errmsg);
    curenv->errmsg = NULL;
    vm->pc = scope->handler_pc == BC_NONE_IDX ? scope->end_pc : scope->handler_pc;
    return 1;
}

PRIVATE int bc_escape_pending(void) {
    if (bytecode_stats && bytecode_stats->poll_escape)
        return bytecode_stats->poll_escape();
    return sys_escape();
}

PRIVATE enum bc_action bc_suspend(struct bc_vm *vm) {
    if (vm->inspect_depth)
        run_error(CMD_ERR, "Cannot suspend a direct command during inspection");
    /* Direct commands can replace a string that a partial expression read. */
    bc_keep_operands(vm, vm->stack.size);
    vm->paused_line = curenv->curline;
    vm->paused_env = curenv->curenv;
    vm->paused_traps = curenv->nrtraps;
    curenv->nrtraps = 0;
    return BC_SUSPEND;
}

PRIVATE struct bc_value *bc_operand(struct bc_stack *st, unsigned long offset) {
    if (offset >= st->size)
        run_error(COMPILE_ERR, "Missing bytecode operand");
    return &st->data[st->size - offset - 1];
}

PRIVATE char *bc_path(struct bc_stack *st, unsigned long offset) {
    struct bc_value *v = bc_operand(st, offset);
    if (v->type != V_STRING)
        run_error(TYPE_ERR, "String expected");
    return v->v.s->s;
}

/* Leaf services use the same numeric cells and strings as direct commands. */
PRIVATE struct bc_value bc_take_result(void *ptr, enum VAL_TYPE type) {
    struct bc_value v = {0};
    v.type = type;
    if (type == V_STRING) {
        v.owns_string = 1;
        v.v.s = ptr;
    } else {
        if (type == V_INT)
            v.v.i = *(long *)ptr;
        else
            v.v.f = *(double *)ptr;
        cell_free(ptr);
    }
    return v;
}

PRIVATE void bc_sys_statement(struct bc_vm *vm, struct bc_instr op) {
    char *cmd, *setting;
    struct bc_stack *st = &vm->stack;
    struct bc_value *v;
    if (op.op0 >= vm->unit->nr_ids || (op.op2 != BC_NONE_IDX && op.op2 >= vm->unit->nr_ids))
        run_error(COMPILE_ERR, "Invalid SYS identifier");
    cmd = vm->unit->ids[op.op0].id->id_name;
    setting = op.op2 == BC_NONE_IDX ? NULL : vm->unit->ids[op.op2].id->id_name;
    if (ext_flag(cmd, setting))
        return;
    if (ext_string_command(cmd) || !strcmp(cmd, "env_changed")) {
        if (op.op1 != 1)
            run_error(SYS_ERR, op.op1 ? "Too many parameters" : "Too few parameters");
        v = bc_operand(st, 0);
        if (v->type != V_STRING)
            run_error(TYPE_ERR, "Parameter should be a string");
        ext_set_string(cmd, v->v.s);
        bc_trim_values(st, st->size - 1);
    } else if (!strcmp(cmd, "memdump")) {
        if (op.op1 != 1)
            run_error(SYS_ERR, op.op1 ? "Too many  parameters for SYS memdump"
                                      : "Too few parameters for SYS memdump");
        v = bc_operand(st, 0);
        if (v->type != V_INT)
            run_error(TYPE_ERR, "Integer expected");
        mem_debug((int)v->v.i);
        bc_trim_values(st, st->size - 1);
    } else if (!strcmp(cmd, "listvars")) {
        if (op.op1)
            run_error(SYS_ERR, "No parameters allowed for SYS listvars");
        sym_list(curenv->curenv, 1);
    } else if (!strcmp(cmd, "obfuscate")) {
        if (op.op1)
            run_error(SYS_ERR, "No parameters allowed for SYS obfuscate");
        prog_obfuscate();
    } else
        run_error(SYS_ERR, "Unknown SYS statement command");
}

PRIVATE struct bc_io *bc_io_begin(struct bc_vm *vm) {
    struct bc_frame *frame = bc_push_frame(vm, BC_IO);
    frame->io = calloc(1, sizeof(*frame->io));
    if (!frame->io)
        run_error(COMPILE_ERR, "Out of memory starting I/O");
    return frame->io;
}

PRIVATE struct bc_io *bc_io_top(struct bc_vm *vm) {
    struct bc_frame *frame = bc_top(vm);
    if (frame->kind != BC_IO)
        run_error(COMPILE_ERR, "Missing I/O frame");
    return frame->io;
}

PRIVATE void bc_file_begin(struct bc_vm *vm, struct bc_instr op) {
    struct bc_value number = bc_stack_pop(&vm->stack);
    long n = bc_value_to_long(&number, 1);
    struct file_rec *file = file_lookup(n);
    struct bc_io *io = bc_io_begin(vm);
    io->number = n;
    io->writing = op.flags;
    if (file->mode == randomSYM)
        vm->pc++;
    else {
        if (io->writing && file->read_only)
            run_error(WRITE_ERR, "File open for READ (only)");
        vm->pc = op.op0;
    }
}

PRIVATE void bc_file_write(struct bc_io *io, struct bc_value *value) {
    void *data = &value->v;
    if (value->type == V_STRING)
        data = value->v.s;
    else if (value->type == V_ARRAY)
        data = value->v.a;
    file_write_value(file_lookup(io->number), data, value->type, &io->bytes);
}

PRIVATE struct bc_value bc_file_value(struct bc_io *io, struct id_rec *id) {
    void *data = NULL;
    enum VAL_TYPE type;
    file_read_value(file_lookup(io->number), id, &data, &type, &io->bytes);
    return bc_take_result(data, type);
}

PRIVATE void bc_file_read(struct bc_vm *vm, struct bc_instr op) {
    struct bc_io *io = bc_io_top(vm);
    struct bc_rt_id *id;
    struct var_item *var;
    char *ptr;
    long n = 1;
    if (op.op0 >= vm->unit->nr_ids)
        run_error(COMPILE_ERR, "Invalid READ identifier");
    id = &vm->unit->ids[op.op0];
    if (op.flags & BC_FILE_SLICE) {
        long *indices = bc_pop_indices(&vm->stack, op.op1);
        io->slice = bc_substr_target(vm->unit->ids, vm->unit->nr_ids, op.op0, indices, op.op1);
        free(indices);
        bc_stack_push(&vm->stack, bc_file_value(io, id->id));
        return;
    }
    var = bc_lookup_var(id, op.op1 == 0);
    if (op.op1) {
        long *indices = bc_pop_indices(&vm->stack, op.op1);
        ptr = bc_array_lval_ptr(var, indices, op.op1);
        free(indices);
    } else {
        ptr = var_data(var);
        if (var->array)
            n = var->array->nritems;
    }
    for (; n; n--, ptr += type_size(var->type)) {
        struct bc_value v = bc_file_value(io, id->id);
        if (var->type == V_STRING) {
            struct string **dest = (struct string **)ptr;
            if (*dest)
                mem_free(*dest);
            *dest = str_maxdup(RUN_POOL, v.v.s, var->strlen);
        } else
            val_copy(ptr, &v.v, var->type, v.type);
        bc_value_free(&v);
    }
}

PRIVATE int bc_input_value(struct bc_vm *vm, struct bc_instr op) {
    struct bc_io *io = bc_io_top(vm);
    struct bc_value v = {0};
    struct id_rec *id;
    if (op.op0 >= vm->unit->nr_ids)
        run_error(COMPILE_ERR, "Invalid INPUT identifier");
    id = vm->unit->ids[op.op0].id;
    if (io->line) {
        while (!io->cursor[strspn(io->cursor, " \t")]) {
            if (input_line(io->line, io->prompt)) {
                bc_leave_frame(vm);
                my_printf(MSG_DIALOG, 1, "Please re-INPUT from start");
                return curenv->escallowed;
            }
            io->prompt = "?? ";
            io->cursor = io->line;
        }
        v.type = id->type;
        v.owns_string = v.type == V_STRING;
        input_field(&io->cursor, v.type, op.flags, &v.v);
    } else
        v = bc_file_value(io, id);
    bc_stack_push(&vm->stack, v);
    vm->pc++;
    return 0;
}

PRIVATE enum bc_action bc_exec_seq(struct bc_vm *vm, char *filename) {
    struct bc_instr instr;
    struct bc_stack *st = &vm->stack;
    struct bc_value a;
    struct bc_value b;
    struct bc_value r;
    unsigned long i;
    unsigned long count;
    unsigned long target;
    struct bc_value *tmp;
    struct bc_value print_inline[16];
    long *indices;
    unsigned long nr_indices;
    int truth;
    struct file_rec *f;
    unsigned int sflags;
    long ltmp;
    long raw_from;
    long raw_to;
    long from;
    long to;
    long nrand;
    long maxrand;
    ssize_t nr_read;
    double dtmp;
    double drand;
    double d1;
    double d2;
    struct bc_rt_trap_scope *trap_scope;
    void *call_result = NULL;
    enum VAL_TYPE call_type = V_ERROR;
    unsigned int escape_poll;

    /* All mutable state that survives a trapped error belongs to the VM. */
    while (setjmp(ERRBUF) != 0) {
        if (!bc_handle_error(vm))
            return BC_FAILED;
    }
    escape_poll = 0;
    while (1) {
        struct bc_unit *unit = vm->unit;
        struct bc_instr *code = unit->code;
        struct bc_rt_id *ids = unit->ids;
        struct bc_rt_const *consts = unit->consts;
        char **strings = unit->strings;
        unsigned long nr_instr = unit->nr_instr, nr_ids = unit->nr_ids;
        unsigned long nr_consts = unit->nr_consts;
        if (escape_poll == 0) {
            escape_poll = 63;

            if (bc_escape_pending() && curenv->escallowed) {
                if (bytecode_stats)
                    bytecode_stats->escapes++;
                puts_line(MSG_DIALOG, curenv->curline);
                my_printf(MSG_DIALOG, 1, "Escape");
                return bc_suspend(vm);  /* resume before this instruction */
            }
        } else
            escape_poll--;

        if (vm->pc >= nr_instr)
            run_error(COMPILE_ERR, "Bytecode pc %lu out of range", vm->pc);

        instr = code[vm->pc];

        if (curenv->trace && curenv->running == RUNNING)
            my_printf(MSG_TRACE, 1,
                      "BC %5lu: %-10s op=0x%02x arity=%u flags=0x%04x "
                      "op0=%lu op1=%lu op2=%lu",
                      vm->pc, bc_opcode_name(instr.opcode), instr.opcode,
                      instr.arity, instr.flags, instr.op0, instr.op1,
                      instr.op2);

        switch (instr.opcode) {
            case BC_OP_NOP:
                vm->pc++;
                break;

            case BC_OP_LINE:
                curenv->curline = &unit->source[instr.op2].line;

                vm->pc++;
                break;

            case BC_OP_ENV_CHANGED:
                a = bc_stack_pop(st);
                if (a.type != V_INT)
                    run_error(TYPE_ERR, "Parameter should be an integer");
                curenv->changed = a.v.i;
                vm->pc++;
                break;

            case BC_OP_CHECK_RUN:
                check_run_changes();
                vm->pc++;
                break;

            case BC_OP_RUN:
                a = bc_stack_pop(st);
                if (a.type != V_STRING)
                    run_error(TYPE_ERR, "RUN filename must be a string");
                if (a.v.s->len >= PATH_MAX) {
                    bc_value_free(&a);
                    run_error(RUN_ERR, "RUN filename too long");
                }
                memcpy(filename, a.v.s->s, a.v.s->len + 1);
                bc_value_free(&a);
                return BC_CHAIN;

            case BC_OP_PUSH_CONST:
                r = bc_const_value(consts, nr_consts, strings, instr.op0);
                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_PUSH_RCONST:
                r = bc_runtime_const_value(instr.op0, vm->cursor >= vm->main.nr_data);
                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_POP:
                a = bc_stack_pop(st);
                bc_value_free(&a);
                vm->pc++;
                break;

            case BC_OP_DUP:
                if (st->size == 0)
                    run_error(COMPILE_ERR, "Bytecode stack underflow on DUP");

                a = st->data[st->size - 1];
                r = a;

                if (a.type == V_STRING && a.v.s) {
                    r.type = V_STRING;
                    r.v.s = str_dup(RUN_POOL, a.v.s);
                    r.owns_string = 1;
                }

                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_FOR_VAR:
                if (instr.op0 >= nr_ids)
                    run_error(COMPILE_ERR, "Invalid FOR variable");
                if (bc_lookup_var(&ids[instr.op0], 1)->array)
                    run_error(FOR_ERR, "FOR loop variable may not be an array");
                vm->pc++;
                break;

            case BC_OP_FOR_LIMIT:
            case BC_OP_FOR_STEP:
                if (instr.op1 >= nr_ids)
                    run_error(COMPILE_ERR, "Invalid FOR variable");
                tmp = bc_temp(vm, instr.op0);
                a = bc_stack_pop(st);
                tmp->type = ids[instr.op1].id->type;
                if (tmp->type == V_INT)
                    tmp->v.i = bc_value_to_long(&a, 0);
                else
                    tmp->v.f = bc_value_to_double(&a);
                if (instr.opcode == BC_OP_FOR_STEP && !bc_value_truth(tmp))
                    run_error(FOR_ERR, "STEP value must not be 0");
                vm->pc++;
                break;

            case BC_OP_LOAD_TEMP:
                bc_stack_push(st, *bc_temp(vm, instr.op0));
                vm->pc++;
                break;

            case BC_OP_LOAD_SYM:
                r = bc_load_sym(ids, nr_ids, instr.op0);
                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_LOAD_ELEM:
                nr_indices = instr.op1;
                indices = bc_pop_indices(st, nr_indices);
                r = bc_load_elem(ids, nr_ids, instr.op0, indices, nr_indices);

                if (indices)
                    free(indices);

                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_STORE_SYM:
                a = bc_stack_pop(st);
                bc_store_sym(ids, nr_ids, instr.op0, &a);
                bc_value_free(&a);
                vm->pc++;
                break;

            case BC_OP_STORE_ELEM:
                nr_indices = instr.op1;
                indices = bc_pop_indices(st, nr_indices);
                a = bc_stack_pop(st);
                bc_store_elem(ids, nr_ids, instr.op0, indices, nr_indices, &a);

                if (indices)
                    free(indices);

                bc_value_free(&a);
                vm->pc++;
                break;

            case BC_OP_DIM:
                b = bc_stack_pop(st);
                ltmp = bc_value_to_long(&b, 1);
                bc_value_free(&b);
                bc_exec_dim(ids, nr_ids, instr.op0, instr.op1, instr.op2,
                            ltmp, st);
                vm->pc++;
                break;

            case BC_OP_STORE_SUBSTR: {
                struct string **dest;
                sflags = instr.flags;
                raw_from = 0;
                raw_to = 0;
                nr_indices = instr.op1;
                indices = bc_pop_indices(st, nr_indices);

                if ((sflags & 2) && !(sflags & 4)) {
                    b = bc_stack_pop(st);
                    raw_to = bc_value_to_long(&b, 1);
                    bc_value_free(&b);
                }

                if (sflags & 1) {
                    b = bc_stack_pop(st);
                    raw_from = bc_value_to_long(&b, 1);

                    if (sflags & 4)
                        raw_to = raw_from;

                    bc_value_free(&b);
                }

                a = bc_stack_pop(st);
                dest = sflags & BC_FILE_SLICE ? bc_io_top(vm)->slice :
                       bc_substr_target(ids, nr_ids, instr.op0, indices, nr_indices);
                free(indices);
                bc_store_substr(dest, sflags, raw_from, raw_to, &a);
                bc_value_free(&a);
                vm->pc++;
                break;
            }

            case BC_OP_NEG:
            case BC_OP_NOT:
                a = bc_stack_pop(st);
                r = bc_value_unary(instr.opcode, &a);
                bc_value_free(&a);
                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_UNARY_FUNC:
                if (instr.op0 == _CHR && instr.op1) {
                    a = bc_stack_pop(st);
                    ltmp = bc_value_to_long(&a, 1);
                    bc_value_free(&a);

                    if (ltmp <= 0 || ltmp > 255)
                        run_error(CHR_ERR, "Illegal value for CHR$ (0<x<=255)");

                    r.type = V_STRING;
                    r.owns_string = 0;
                    r.v.s = bc_char_cache_get((unsigned char) ltmp);
                } else if (instr.op1) {
                    a = bc_stack_pop(st);
                    r = bc_value_unary_func(instr.op0, 1, &a);
                    bc_value_free(&a);
                } else
                    r = bc_value_unary_func(instr.op0, 0, NULL);

                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_ADD:
            case BC_OP_SUB:
            case BC_OP_MUL:
            case BC_OP_DIV:
            case BC_OP_MOD:
            case BC_OP_IDIV:
            case BC_OP_POW:
            case BC_OP_IN:
            case BC_OP_EQ:
            case BC_OP_NE:
            case BC_OP_LT:
            case BC_OP_LE:
            case BC_OP_GT:
            case BC_OP_GE:
            case BC_OP_AND:
            case BC_OP_OR:
            case BC_OP_EOR:
                b = bc_stack_pop(st);
                a = bc_stack_pop(st);
                r = bc_value_binary(instr.opcode, &a, &b);
                bc_value_free(&a);
                bc_value_free(&b);
                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_RND:
                sys_rand(&nrand, &maxrand);
                drand = (double) nrand / (double) maxrand;

                if (instr.op0 == 0) {
                    /* RND with no arguments keeps value in [0,1]. */
                }
                else if (instr.op0 == 1) {
                    a = bc_stack_pop(st);
                    drand = floor(drand * (1.0 + bc_value_to_double(&a)));
                    bc_value_free(&a);
                } else if (instr.op0 == 2) {
                    b = bc_stack_pop(st);
                    a = bc_stack_pop(st);
                    d1 = floor(bc_value_to_double(&a));
                    d2 = floor(bc_value_to_double(&b));
                    bc_value_free(&a);
                    bc_value_free(&b);

                    if (d1 == d2)
                        drand = d1;
                    else if (d1 > d2)
                        run_error(RND_ERR, "RND(x,y) argument error (x>=y)");
                    else
                        drand = floor((d2 - d1 + 1.0) * drand + d1);
                } else
                    run_error(COMPILE_ERR, "Corrupt bytecode RND mode");

                r.type = V_FLOAT;
                r.v.f = drand;
                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_GETS:
                b = bc_stack_pop(st);
                a = bc_stack_pop(st);

                if (a.type != V_INT)
                    run_error(GETS_ERR, "File number not an integer number");

                if (b.type != V_INT)
                    run_error(GETS_ERR, "Bytes-to-read not an integer number");

                ltmp = a.v.i;
                from = b.v.i;
                bc_value_free(&a);
                bc_value_free(&b);

                f = fsearch(ltmp);

                if (!f)
                    run_error(GETS_ERR, "File not open");

                if (f->mode == randomSYM) {
                    if (from != f->reclen)
                        run_error(GETS_ERR,
                                  "Bytes-to-read not equal to record length");
                } else if (f->mode != readSYM)
                    run_error(GETS_ERR, "File not open for READ");

                r.type = V_STRING;
                r.owns_string = 1;
                r.v.s = str_make3(RUN_POOL, from);
                nr_read = read(f->hfno, r.v.s->s, (size_t) from);

                if (nr_read < 0)
                    run_error(GETS_ERR, "Error reading file");

                r.v.s->len = nr_read;
                r.v.s->s[nr_read] = '\0';
                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_SUBSTR:
                sflags = instr.flags;
                raw_from = 0;
                raw_to = 0;

                if ((sflags & 2) && !(sflags & 4)) {
                    b = bc_stack_pop(st);
                    raw_to = bc_value_to_long(&b, 1);
                    bc_value_free(&b);
                }

                if (sflags & 1) {
                    b = bc_stack_pop(st);
                    raw_from = bc_value_to_long(&b, 1);

                    if (sflags & 4)
                        raw_to = raw_from;

                    bc_value_free(&b);
                }

                a = bc_stack_pop(st);

                if (a.type != V_STRING)
                    run_error(TYPE_ERR, "Substring source must be a string");

                if ((sflags & 4) && (sflags & 1)) {
                    unsigned char ch;

                    from = raw_from;

                    if (from < 0)
                        from = a.v.s->len + from + 1;

                    if (from < 1)
                        run_error(SUBSTR_ERR, "Substring specifier start < 1");
                    else if (from > a.v.s->len)
                        run_error(SUBSTR_ERR,
                                  "Substring specifier end > string length");

                    ch = (unsigned char) a.v.s->s[from - 1];
                    r.type = V_STRING;
                    r.owns_string = 0;
                    r.v.s = bc_char_cache_get(ch);
                } else {
                    bc_substr_bounds_expr(a.v.s, sflags, raw_from, raw_to, &from, &to);
                    r.type = V_STRING;
                    r.owns_string = 1;
                    r.v.s = str_make3(RUN_POOL, to - from + 1);
                    str_partcpy(r.v.s, a.v.s, from, to);
                }
                bc_value_free(&a);
                bc_stack_push(st, r);
                vm->pc++;
                break;

            case BC_OP_SYS_VALUE:
                if (instr.op0 >= nr_ids)
                    run_error(COMPILE_ERR, "Invalid SYS identifier");
                if (instr.flags) {
                    struct string *str;
                    if (ext_string(ids[instr.op0].id->id_name, instr.op1, &str, &call_type) < 0)
                        run_error(SYS_ERR, "Unknown SYS$() command");
                    call_result = str;
                } else
                    sys_number(ids[instr.op0].id->id_name, instr.op1, &call_result, &call_type);
                bc_stack_push(st, bc_take_result(call_result, call_type));
                vm->pc++;
                break;

            case BC_OP_SHORT: {
                extern int short_circuit;
                struct bc_value *lhs = bc_operand(st, 0);
                if ((instr.flags || short_circuit) && bc_value_truth(lhs) == instr.op1) {
                    lhs->type = V_INT;
                    lhs->v.i = instr.op1;
                    vm->pc = instr.op0;
                } else
                    vm->pc++;
                break;
            }

            case BC_OP_JMP:
                target = instr.op0;

                if (target >= nr_instr)
                    run_error(COMPILE_ERR, "Bytecode jump target out of range");

                vm->pc = target;
                break;

            case BC_OP_JMP_T:
            case BC_OP_JMP_F:
                target = instr.op0;

                if (target >= nr_instr)
                    run_error(COMPILE_ERR, "Bytecode jump target out of range");

                a = bc_stack_pop(st);
                truth = bc_value_truth(&a);
                bc_value_free(&a);

                if ((instr.opcode == BC_OP_JMP_T && truth)
                    || (instr.opcode == BC_OP_JMP_F && !truth))
                    vm->pc = target;
                else
                    vm->pc++;

                break;

            case BC_OP_TRAP_ESC:
                if (!curenv->escallowed)
                    (void) bc_escape_pending();  /* discard a masked escape */
                curenv->escallowed = instr.op0 != 0;
                vm->pc++;
                break;

            case BC_OP_TRAP_ENTER:
                if (instr.op1 >= nr_instr || instr.op2 >= nr_instr
                    || (instr.op0 != BC_NONE_IDX && instr.op0 >= nr_instr))
                    run_error(COMPILE_ERR, "Bytecode TRAP target out of range");
                if (vm->nr_traps == vm->trap_cap)
                    vm->traps = bc_grow_stack(vm->traps, &vm->trap_cap, sizeof(*trap_scope));
                trap_scope = &vm->traps[vm->nr_traps++];
                trap_scope->handler_pc = instr.op0;
                trap_scope->end_pc = instr.op1;
                trap_scope->arm_pc = instr.op2;
                trap_scope->frame_depth = vm->depth;
                trap_scope->stack_depth = st->size;
                trap_scope->env = curenv->curenv;
                trap_scope->active = 0;
                vm->pc++;
                break;

            case BC_OP_TRAP_ARM:
            case BC_OP_TRAP_DISARM:
            case BC_OP_TRAP_END:
            case BC_OP_RETRY:
                /* RETRY can occur inside a TRAP nested in this handler. */
                if (instr.opcode == BC_OP_RETRY)
                    while (vm->nr_traps && vm->traps[vm->nr_traps - 1].frame_depth == vm->depth
                           && vm->traps[vm->nr_traps - 1].arm_pc != instr.op0)
                        bc_trim_traps(vm, vm->nr_traps - 1);
                if (!vm->nr_traps || vm->traps[vm->nr_traps - 1].frame_depth != vm->depth)
                    run_error(COMPILE_ERR, "Bytecode trap instruction outside TRAP");
                trap_scope = &vm->traps[vm->nr_traps - 1];
                if (instr.opcode == BC_OP_RETRY) {
                    if (instr.op0 != trap_scope->arm_pc)
                        run_error(COMPILE_ERR, "Invalid RETRY target");
                    vm->pc = trap_scope->arm_pc;
                    break;
                }
                bc_rt_trap_disarm(trap_scope);
                if (instr.opcode == BC_OP_TRAP_ARM) {
                    trap_scope->active = 1;
                    curenv->nrtraps++;
                } else if (instr.opcode == BC_OP_TRAP_END)
                    vm->nr_traps--;
                vm->pc++;
                break;

            case BC_OP_LINK:
                bc_link(vm);
                break;

            case BC_OP_RESOLVE:
                bc_resolve(vm, instr);
                break;

            case BC_OP_ARG:
                bc_argument(vm, instr);
                break;

            case BC_OP_ARG_END:
                bc_end_argument(vm);
                if (vm->inspect_depth && vm->depth < vm->inspect_depth)
                    return BC_FINISHED;
                break;

            case BC_OP_CALL:
                bc_call(vm);
                break;

            case BC_OP_RET:
            case BC_OP_RET_VALUE:
                bc_return(vm, ids, instr.opcode == BC_OP_RET_VALUE);
                break;

            case BC_OP_ASSERT:
                a = bc_stack_pop(st);
                truth = a.type == V_INT && a.v.i != 0;
                bc_value_free(&a);
                if (!truth)
                    run_error(SYS_ERR, "Assertion failed");
                vm->pc++;
                break;

            case BC_OP_IMPORT:
                if (instr.op0 >= nr_ids || (instr.op1 != BC_NONE_IDX && instr.op1 >= nr_ids))
                    run_error(COMPILE_ERR, "Invalid IMPORT identifier");
                import_item(instr.op1 == BC_NONE_IDX ? NULL : ids[instr.op1].id,
                            ids[instr.op0].id, instr.flags);

                vm->pc++;
                break;

            case BC_OP_PRINT:
                count = instr.op0;

                if (count > st->size)
                    run_error(COMPILE_ERR, "Bytecode stack underflow on PRINT");

                if (count <= sizeof(print_inline) / sizeof(print_inline[0]))
                    tmp = print_inline;
                else {
                    tmp = (struct bc_value *) calloc(count ? count : 1,
                                                     sizeof(struct bc_value));

                    if (!tmp)
                        run_error(COMPILE_ERR, "Out of memory while running PRINT");
                }

                for (i = count; i > 0; i--)
                    tmp[i - 1] = bc_stack_pop(st);

                for (i = 0; i < count; i++) {
                    if (tmp[i].type == V_INT) {
                        ltmp = tmp[i].v.i;
                        val_print(MSG_PROGRAM, &ltmp, V_INT);
                    } else if (tmp[i].type == V_FLOAT) {
                        dtmp = tmp[i].v.f;
                        val_print(MSG_PROGRAM, &dtmp, V_FLOAT);
                    } else if (tmp[i].type == V_ARRAY)
                        val_print_array(MSG_PROGRAM, tmp[i].v.a);
                    else
                        val_print(MSG_PROGRAM, tmp[i].v.s, V_STRING);

                    bc_value_free(&tmp[i]);
                }

                if (tmp != print_inline)
                    free(tmp);

                if (instr.op1)
                    my_nl(MSG_PROGRAM);

                vm->pc++;
                break;

            case BC_OP_USING: {
                struct bc_io *io;
                char format[32];
                format_using(bc_path(st, 0), format);
                bc_trim_values(st, st->size - 1);
                io = bc_io_begin(vm);
                strcpy(io->format, format);
                vm->pc++;
                break;
            }
            case BC_OP_FORMAT:
                my_printf(MSG_PROGRAM, 0, bc_io_top(vm)->format, bc_value_to_double(bc_operand(st, 0)));
                bc_trim_values(st, st->size - 1);
                vm->pc++;
                break;

            case BC_OP_SYS_STAT:
                bc_sys_statement(vm, instr);
                vm->pc++;
                break;

            case BC_OP_CHECK_OPEN:
                file_check_open(bc_value_to_long(bc_operand(st, 0), 1));
                vm->pc++;
                break;

            case BC_OP_OPEN: {
                unsigned long extra = instr.op0 == randomSYM;
                long length = extra ? bc_value_to_long(bc_operand(st, 0), 1) : 0;
                file_open_value(bc_path(st, extra + 1), bc_value_to_long(bc_operand(st, extra), 1),
                                instr.op0, length, instr.flags);
                bc_trim_values(st, st->size - 2 - extra);
                vm->pc++;
                break;
            }
            case BC_OP_CLOSE:
                file_close_value(instr.flags, instr.flags ? 0 : bc_value_to_long(bc_operand(st, 0), 1));
                if (!instr.flags)
                    bc_trim_values(st, st->size - 1);
                vm->pc++;
                break;

            case BC_OP_SELECT_IN:
            case BC_OP_SELECT_OUT:
                file_select(instr.opcode == BC_OP_SELECT_OUT, instr.flags ? bc_path(st, 0) : NULL);
                if (instr.flags)
                    bc_trim_values(st, st->size - 1);
                vm->pc++;
                break;

            case BC_OP_FILE_BEGIN:
                bc_file_begin(vm, instr);
                break;

            case BC_OP_POSITION: {
                struct bc_io *io = bc_io_top(vm);
                f = file_lookup(io->number);
                file_position(f, instr.flags, instr.flags ? bc_value_to_long(bc_operand(st, 0), 1) : 0);
                if (instr.flags)
                    bc_trim_values(st, st->size - 1);
                if (io->writing && f->read_only)
                    run_error(WRITE_ERR, "File open for READ (only)");
                vm->pc++;
                break;
            }
            case BC_OP_INPUT_BEGIN: {
                struct bc_io *io = bc_io_begin(vm);
                if (instr.op0 >= unit->nr_strings)
                    run_error(COMPILE_ERR, "Invalid INPUT prompt");
                io->prompt = unit->strings[instr.op0];
                io->line = io->cursor = calloc(MAX_LINELEN, 1);
                if (!io->line)
                    run_error(COMPILE_ERR, "Out of memory for INPUT");
                bc_top(vm)->return_pc = vm->pc;
                vm->pc++;
                break;
            }
            case BC_OP_INPUT:
                if (bc_input_value(vm, instr))
                    return bc_suspend(vm);
                break;

            case BC_OP_IO_END: {
                struct bc_io *io = bc_io_top(vm);
                if (io->cursor && *io->cursor)
                    my_printf(MSG_DIALOG, 1, "Extra input ignored");
                bc_top(vm)->return_pc = vm->pc + 1;
                bc_leave_frame(vm);
                break;
            }
            case BC_OP_DATA_VALUE:
                if (vm->cursor >= vm->main.nr_data)
                    run_error(EOD_ERR, "End of DATA");
                bc_push_frame(vm, BC_EVAL)->return_pc = vm->pc + 1;
                vm->unit = &vm->main;
                vm->pc = vm->main.data[vm->cursor].entry;
                break;

            case BC_OP_DATA_NEXT:
                vm->cursor++;
                vm->pc++;
                break;

            case BC_OP_READ:
                bc_file_read(vm, instr);
                vm->pc++;
                break;

            case BC_OP_WRITE:
                bc_file_write(bc_io_top(vm), bc_operand(st, 0));
                bc_trim_values(st, st->size - 1);
                vm->pc++;
                break;

            case BC_OP_RESTORE:
                vm->cursor = 0;
                while (vm->cursor < vm->main.nr_data && vm->main.data[vm->cursor].line < instr.op0)
                    vm->cursor++;
                vm->pc++;
                break;

            case BC_OP_PAGE:
                sys_page(sel_outfile);
                vm->pc++;
                break;

            case BC_OP_COPY:
                file_copy_value(bc_path(st, 1), bc_path(st, 0));
                bc_trim_values(st, st->size - 2);
                vm->pc++;
                break;

            case BC_OP_CURSOR:
                sys_cursor(sel_outfile, bc_value_to_long(bc_operand(st, 1), 1),
                           bc_value_to_long(bc_operand(st, 0), 1));
                bc_trim_values(st, st->size - 2);
                vm->pc++;
                break;

            case BC_OP_SYS_FILE:
                system_file_value(instr.op0, instr.flags ? bc_path(st, 0) : "");
                if (instr.flags)
                    bc_trim_values(st, st->size - 1);
                vm->pc++;
                break;

            case BC_OP_TRACE:
                curenv->trace = instr.op0 ? 1 : 0;
                vm->pc++;
                break;

            case BC_OP_STOP:
                if (bytecode_stats)
                    bytecode_stats->stops++;
                puts_line(MSG_DIALOG, curenv->curline);
                if (instr.op0) {
                    a = bc_stack_pop(st);
                    if (a.type == V_STRING)
                        my_printf(MSG_DIALOG, 1, "%s", a.v.s->s);
                    else if (a.type == V_INT)
                        my_printf(MSG_DIALOG, 1, "%ld", a.v.i);
                    else if (a.type == V_FLOAT)
                        my_printf(MSG_DIALOG, 1, "%g", a.v.f);
                    bc_value_free(&a);
                } else
                    my_printf(MSG_DIALOG, 1, "OpenComal's warp engines answered full stop");
                vm->pc++;
                return bc_suspend(vm);

            case BC_OP_END:
                return BC_END;

            case BC_OP_HALT:
                return BC_FINISHED;

            default:
                run_error(COMPILE_ERR,
                          "Unsupported bytecode opcode 0x%02x at pc %lu",
                          instr.opcode, vm->pc);
        }
    }
}

/* Direct commands at STOP enter a compiled call or a captured NAME.
 * The suspended continuation and its handlers stay below this frame. */
PUBLIC void bytecode_inspect(struct name_rec *name, struct expression *call, int kind,
                             void **out, enum VAL_TYPE *type) {
    struct bc_vm *vm = curenv->vm;
    struct bc_value v;
    struct bc_frame *frame;
    struct bc_unit *unit;
    enum bc_action action;
    char filename[PATH_MAX];
    jmp_buf saved;
    if (!vm || vm->inspect_depth || !vm->paused_env)
        run_error(CMD_ERR, "No suspended execution");
    if (name)
        unit = name->unit;
    else {
        struct bc_buf image = bc_compile_unit(NULL, 0, call, kind);
        unit = calloc(1, sizeof(*unit));
        if (!unit)
            run_error(COMPILE_ERR, "Out of memory compiling direct call");
        bc_decode_unit(unit, image.data, image.size);
        bc_buf_free(&image);
    }
    memcpy(saved, ERRBUF, sizeof(saved));
    frame = bc_push_frame(vm, BC_EVAL);
    frame->return_pc = vm->pc;
    if (!name)
        frame->dynamic = unit;
    vm->inspect_depth = vm->depth;
    vm->unit = unit;
    vm->pc = name ? name->entry_pc : 0;
    if (name)
        curenv->curenv = name->env;
    action = bc_exec_seq(vm, filename);
    memcpy(ERRBUF, saved, sizeof(saved));
    while (vm->depth >= vm->inspect_depth)
        bc_leave_frame(vm);
    vm->inspect_depth = 0;
    if (action == BC_FAILED)
        longjmp(ERRBUF, 666);
    if (action != BC_FINISHED)
        run_error(CMD_ERR, "Control transfer during inspection");
    if (kind == procSYM)
        return;
    v = bc_stack_pop(&vm->stack);
    *type = v.type;
    if (v.type == V_STRING) {
        bc_keep_value(&v);
        *out = v.v.s;
    } else if (v.type == V_INT)
        *out = val_int(v.v.i, NULL, type);
    else
        *out = val_float(v.v.f, NULL, type);
}

PRIVATE const char *bc_section_name(unsigned long kind) {
    switch (kind) {
        case BC_SEC_STRINGS:
            return "STRINGS";

        case BC_SEC_IDS:
            return "IDS";

        case BC_SEC_CONST:
            return "CONST";

        case BC_SEC_PARAMS:
            return "PARAMS";

        case BC_SEC_ROUTINES:
            return "ROUTINES";

        case BC_SEC_CODE:
            return "CODE";

        case BC_SEC_DATA:
            return "DATA";

        case BC_SEC_LINEMAP:
            return "LINEMAP";

        case BC_SEC_SRCLINES:
            return "SRCLINES";

        default:
            return "UNKNOWN";
    }
}

PRIVATE const char *bc_opcode_name(unsigned int opcode) {
    switch (opcode) {
        case BC_OP_NOP:
            return "NOP";

        case BC_OP_LINE:
            return "LINE";

        case BC_OP_SHORT:
            return "SHORT";

        case BC_OP_JMP:
            return "JMP";

        case BC_OP_JMP_T:
            return "JMP_T";

        case BC_OP_JMP_F:
            return "JMP_F";

        case BC_OP_PUSH_CONST:
            return "PUSH_CONST";

        case BC_OP_PUSH_RCONST:
            return "PUSH_RCONST";

        case BC_OP_POP:
            return "POP";

        case BC_OP_DUP:
            return "DUP";

        case BC_OP_LOAD_SYM:
            return "LOAD_SYM";

        case BC_OP_STORE_SYM:
            return "STORE_SYM";

        case BC_OP_LOAD_ELEM:
            return "LOAD_ELEM";

        case BC_OP_STORE_ELEM:
            return "STORE_ELEM";

        case BC_OP_STORE_SUBSTR:
            return "STORE_SUBSTR";

        case BC_OP_CHECK_RUN:
            return "CHECK_RUN";

        case BC_OP_ENV_CHANGED:
            return "ENV_CHANGED";

        case BC_OP_RUN:
            return "RUN";

        case BC_OP_ADD:
            return "ADD";

        case BC_OP_SUB:
            return "SUB";

        case BC_OP_MUL:
            return "MUL";

        case BC_OP_DIV:
            return "DIV";

        case BC_OP_MOD:
            return "MOD";

        case BC_OP_IDIV:
            return "IDIV";

        case BC_OP_NEG:
            return "NEG";

        case BC_OP_UNARY_FUNC:
            return "UNARY_FUNC";

        case BC_OP_POW:
            return "POW";

        case BC_OP_IN:
            return "IN";

        case BC_OP_EQ:
            return "EQ";

        case BC_OP_NE:
            return "NE";

        case BC_OP_LT:
            return "LT";

        case BC_OP_LE:
            return "LE";

        case BC_OP_GT:
            return "GT";

        case BC_OP_GE:
            return "GE";

        case BC_OP_NOT:
            return "NOT";

        case BC_OP_AND:
            return "AND";

        case BC_OP_OR:
            return "OR";

        case BC_OP_EOR:
            return "EOR";

        case BC_OP_RND:
            return "RND";

        case BC_OP_GETS:
            return "GETS";

        case BC_OP_SUBSTR:
            return "SUBSTR";

        case BC_OP_PRINT:
            return "PRINT";

        case BC_OP_USING:
            return "USING";

        case BC_OP_FORMAT:
            return "FORMAT";

        case BC_OP_CHECK_OPEN:
            return "CHECK_OPEN";

        case BC_OP_FILE_BEGIN:
            return "FILE_BEGIN";

        case BC_OP_POSITION:
            return "POSITION";

        case BC_OP_INPUT_BEGIN:
            return "INPUT_BEGIN";

        case BC_OP_IO_END:
            return "IO_END";

        case BC_OP_SYS_STAT:
            return "SYS_STAT";

        case BC_OP_DIM:
            return "DIM";

        case BC_OP_OPEN:
            return "OPEN";

        case BC_OP_CLOSE:
            return "CLOSE";

        case BC_OP_SELECT_IN:
            return "SELECT_IN";

        case BC_OP_SELECT_OUT:
            return "SELECT_OUT";

        case BC_OP_INPUT:
            return "INPUT";

        case BC_OP_DATA_VALUE:
            return "DATA_VALUE";

        case BC_OP_DATA_NEXT:
            return "DATA_NEXT";

        case BC_OP_READ:
            return "READ";

        case BC_OP_WRITE:
            return "WRITE";

        case BC_OP_RESTORE:
            return "RESTORE";

        case BC_OP_PAGE:
            return "PAGE";

        case BC_OP_COPY:
            return "COPY";

        case BC_OP_CURSOR:
            return "CURSOR";

        case BC_OP_SYS_FILE:
            return "SYS_FILE";

        case BC_OP_TRACE:
            return "TRACE";

        case BC_OP_STOP:
            return "STOP";

        case BC_OP_TRAP_ENTER:
            return "TRAP_ENTER";

        case BC_OP_TRAP_ARM:
            return "TRAP_ARM";

        case BC_OP_TRAP_DISARM:
            return "TRAP_DISARM";

        case BC_OP_TRAP_END:
            return "TRAP_END";

        case BC_OP_RETRY:
            return "RETRY";

        case BC_OP_LINK:
            return "LINK";

        case BC_OP_RESOLVE:
            return "RESOLVE";

        case BC_OP_ARG:
            return "ARG";

        case BC_OP_ARG_END:
            return "ARG_END";

        case BC_OP_CALL:
            return "CALL";

        case BC_OP_RET:
            return "RET";

        case BC_OP_RET_VALUE:
            return "RET_VALUE";

        case BC_OP_ASSERT:
            return "ASSERT";

        case BC_OP_FOR_VAR:
            return "FOR_VAR";

        case BC_OP_FOR_LIMIT:
            return "FOR_LIMIT";

        case BC_OP_FOR_STEP:
            return "FOR_STEP";

        case BC_OP_LOAD_TEMP:
            return "LOAD_TEMP";

        case BC_OP_TRAP_ESC:
            return "TRAP_ESC";

        case BC_OP_IMPORT:
            return "IMPORT";

        case BC_OP_SYS_VALUE:
            return "SYS_VALUE";

        case BC_OP_END:
            return "END";

        case BC_OP_HALT:
            return "HALT";

        default:
            return "UNKNOWN";
    }
}

PRIVATE const char *bc_const_kind_name(unsigned char kind) {
    switch (kind) {
        case BC_CONST_INT:
            return "INT";
        case BC_CONST_FLOAT:
            return "FLOAT";
        case BC_CONST_STRING:
            return "STRING";
        default:
            return "UNKNOWN";
    }
}

PRIVATE const char *bc_runtime_const_name(unsigned long sym) {
    switch ((int) sym) {
        case _TRUE:
            return "TRUE";
        case _FALSE:
            return "FALSE";
        case _PI:
            return "PI";
        case _EOD:
            return "EOD";
        case _ERR:
            return "ERR";
        case _ERRLINE:
            return "ERRLINE";
        case _ERRTEXT:
            return "ERRTEXT$";
        case _DIR:
            return "DIR$";
        case _UNIT:
            return "UNIT$";
        case _KEY:
            return "KEY$";
        default:
            return NULL;
    }
}

PRIVATE const char *bc_id_name_for_list(struct bc_rt_id *ids,
                                        unsigned long nr_ids,
                                        unsigned long idx) {
    if (!ids || idx >= nr_ids || !ids[idx].id || !ids[idx].id->id_name)
        return NULL;

    return ids[idx].id->id_name;
}

PRIVATE void bc_format_const_for_list(char *out, size_t out_size,
                                      unsigned long idx,
                                      struct bc_rt_const *consts,
                                      unsigned long nr_consts,
                                      char **strings,
                                      unsigned long nr_strings) {
    const char *kind_name;
    const char *s;
    unsigned long slen;

    if (!consts || idx >= nr_consts) {
        snprintf(out, out_size, "const[%lu]=<out-of-range>", idx);
        return;
    }

    kind_name = bc_const_kind_name(consts[idx].kind);

    if (consts[idx].kind == BC_CONST_INT) {
        snprintf(out, out_size, "const[%lu]=%s %ld",
                 idx, kind_name, consts[idx].ival);
        return;
    }

    if (consts[idx].kind == BC_CONST_FLOAT) {
        snprintf(out, out_size, "const[%lu]=%s %g",
                 idx, kind_name, consts[idx].fval);
        return;
    }

    if (consts[idx].kind == BC_CONST_STRING) {
        if (!strings || consts[idx].str_idx >= nr_strings) {
            snprintf(out, out_size, "const[%lu]=STRING <bad-str-idx:%lu>",
                     idx, consts[idx].str_idx);
            return;
        }

        s = strings[consts[idx].str_idx] ? strings[consts[idx].str_idx] : "";
        slen = (unsigned long) strlen(s);

        if (slen <= 40)
            snprintf(out, out_size, "const[%lu]=STRING \"%s\"", idx, s);
        else
            snprintf(out, out_size, "const[%lu]=STRING \"%.37s...\"",
                     idx, s);

        return;
    }

    snprintf(out, out_size, "const[%lu]=%s", idx, kind_name);
}

PRIVATE void bc_format_substr_flags(char *out, size_t out_size,
                                    unsigned int flags) {
    snprintf(out, out_size, "from=%s to=%s one=%s",
             (flags & 1) ? "expr" : "1",
             (flags & 2) ? ((flags & 4) ? "same-as-from" : "expr") : "end",
             (flags & 4) ? "yes" : "no");
}

PRIVATE void bc_opcode_detail(char *out, size_t out_size,
                              unsigned int opcode, unsigned int flags,
                              unsigned long op0, unsigned long op1,
                              unsigned long op2, char **strings,
                              unsigned long nr_strings,
                              struct bc_rt_id *ids, unsigned long nr_ids,
                              struct bc_rt_const *consts,
                              unsigned long nr_consts) {
    const char *id_name;
    const char *mode_name;
    const char *runtime_name;
    char tmp[BC_CLIST_DETAIL_SIZE];

    out[0] = '\0';

    switch (opcode) {
        case BC_OP_LINE:
            snprintf(out, out_size, "line=%lu src_idx=%lu", op0, op2);
            break;

        case BC_OP_JMP:
        case BC_OP_JMP_T:
        case BC_OP_JMP_F:
        case BC_OP_RETRY:
            snprintf(out, out_size, "target_pc=%lu", op0);
            break;

        case BC_OP_PUSH_CONST:
            bc_format_const_for_list(out, out_size, op0,
                                     consts, nr_consts, strings, nr_strings);
            break;

        case BC_OP_PUSH_RCONST:
            runtime_name = bc_runtime_const_name(op0);
            if (!runtime_name)
                runtime_name = lex_sym((int) op0);
            if (!runtime_name || !*runtime_name)
                runtime_name = "<unknown>";
            snprintf(out, out_size, "runtime_const=%s(%lu)", runtime_name, op0);
            break;

        case BC_OP_FOR_LIMIT:
        case BC_OP_FOR_STEP:
            id_name = bc_id_name_for_list(ids, nr_ids, op1);
            snprintf(out, out_size, "temp[%lu] for %s", op0, id_name ? id_name : "?");
            break;

        case BC_OP_LOAD_TEMP:
            snprintf(out, out_size, "temp[%lu]", op0);
            break;

        case BC_OP_TRAP_ESC:
            snprintf(out, out_size, "escape=%s", op0 ? "enabled" : "disabled");
            break;

        case BC_OP_FOR_VAR:
        case BC_OP_LOAD_SYM:
        case BC_OP_STORE_SYM:
            id_name = bc_id_name_for_list(ids, nr_ids, op0);
            if (id_name)
                snprintf(out, out_size, "id[%lu]=%s", op0, id_name);
            else
                snprintf(out, out_size, "id[%lu]", op0);
            break;

        case BC_OP_LOAD_ELEM:
        case BC_OP_STORE_ELEM:
            id_name = bc_id_name_for_list(ids, nr_ids, op0);
            if (id_name)
                snprintf(out, out_size, "id[%lu]=%s dims=%lu",
                         op0, id_name, op1);
            else
                snprintf(out, out_size, "id[%lu] dims=%lu", op0, op1);
            break;

        case BC_OP_SUBSTR:
            bc_format_substr_flags(tmp, sizeof(tmp), flags);
            snprintf(out, out_size, "%s", tmp);
            break;

        case BC_OP_STORE_SUBSTR:
            id_name = bc_id_name_for_list(ids, nr_ids, op0);
            bc_format_substr_flags(tmp, sizeof(tmp), flags);
            if (id_name)
                snprintf(out, out_size, "id[%lu]=%s dims=%lu %s",
                         op0, id_name, op1, tmp);
            else
                snprintf(out, out_size, "id[%lu] dims=%lu %s",
                         op0, op1, tmp);
            break;

        case BC_OP_UNARY_FUNC:
            mode_name = lex_sym((int) op0);
            if (!mode_name || !*mode_name)
                mode_name = "<unknown>";
            snprintf(out, out_size, "func=%s has_arg=%lu", mode_name, op1);
            break;

        case BC_OP_RND:
            if (op0 == 0)
                mode_name = "RND()";
            else if (op0 == 1)
                mode_name = "RND(x)";
            else if (op0 == 2)
                mode_name = "RND(x,y)";
            else
                mode_name = "RND(?)";

            snprintf(out, out_size, "mode=%s", mode_name);
            break;

        case BC_OP_PRINT:
            snprintf(out, out_size, "items=%lu newline=%s",
                     op0, op1 ? "yes" : "no");
            break;

        case BC_OP_SYS_VALUE:
        case BC_OP_SYS_STAT:
        case BC_OP_READ:
        case BC_OP_INPUT:
            id_name = bc_id_name_for_list(ids, nr_ids, op0);
            snprintf(out, out_size, "%s", id_name ? id_name : "?");
            break;

        case BC_OP_FILE_BEGIN:
            snprintf(out, out_size, "%s sequential_pc=%lu", flags ? "write" : "read", op0);
            break;

        case BC_OP_SHORT:
            snprintf(out, out_size, "%s%s target=%lu", op1 ? "OR" : "AND",
                     flags ? " THEN" : "", op0);
            break;

        case BC_OP_RESTORE:
            snprintf(out, out_size, "DATA line=%lu", op0);
            break;

        case BC_OP_OPEN:
        case BC_OP_SYS_FILE:
            mode_name = lex_sym((int)op0);
            snprintf(out, out_size, "%s", mode_name ? mode_name : "?");
            break;

        case BC_OP_DIM:
            id_name = bc_id_name_for_list(ids, nr_ids, op0);
            mode_name = lex_sym((int) op2);
            if (!mode_name || !*mode_name)
                mode_name = "<unknown>";
            if (id_name)
                snprintf(out, out_size, "id[%lu]=%s dims=%lu scope=%s",
                         op0, id_name, op1, mode_name);
            else
                snprintf(out, out_size, "id[%lu] dims=%lu scope=%s",
                         op0, op1, mode_name);
            break;

        case BC_OP_RESOLVE:
            id_name = bc_id_name_for_list(ids, nr_ids, op0);
            snprintf(out, out_size, "%s%s%s target=%lu argc=%lu",
                     flags == BC_PROC ? "PROC " : flags == BC_MODULE ? "MODULE " : "",
                     id_name ? id_name : "?",
                     flags & BC_WHOLE_ARRAY ? "()" : "", op1, op2);
            break;

        case BC_OP_ARG:
            snprintf(out, out_size, "resume=%lu proc=%lu", op0, op1);
            break;

        case BC_OP_IMPORT:
            if (op0 < nr_ids && (op1 == BC_NONE_IDX || op1 < nr_ids))
                snprintf(out, out_size, "%s%s from %s", ids[op0].id->id_name,
                         flags ? "()" : "", op1 == BC_NONE_IDX ? "parent" : ids[op1].id->id_name);
            break;

        case BC_OP_TRACE:
            snprintf(out, out_size, "trace=%s", op0 ? "on" : "off");
            break;

        case BC_OP_STOP:
            snprintf(out, out_size, "has_message=%s", op0 ? "yes" : "no");
            break;

        case BC_OP_TRAP_ENTER:
            snprintf(out, out_size, "handler_pc=%lu end_pc=%lu arm_pc=%lu",
                     op0, op1, op2);
            break;

        default:
            break;
    }
}

PRIVATE void bc_list_code(const unsigned char *data, unsigned long total,
                          unsigned long offset, unsigned long size,
                          char **strings, unsigned long nr_strings,
                          struct bc_rt_id *ids, unsigned long nr_ids,
                          struct bc_rt_const *consts,
                          unsigned long nr_consts) {
    unsigned long count;
    unsigned long payload_size;
    unsigned long pos;
    unsigned long i;
    unsigned int opcode;
    unsigned int arity;
    unsigned int flags;
    unsigned long op0;
    unsigned long op1;
    unsigned long op2;
    const char *opname;
    char detail[BC_CLIST_DETAIL_SIZE];

    if (size < 4)
        run_error(COMPILE_ERR, "Corrupt bytecode: CODE section too short");

    if (!bc_read_u32(data, total, offset, &count))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid CODE section");

    payload_size = size - 4;

    if (count > payload_size / BC_INSTR_SIZE)
        run_error(COMPILE_ERR,
                  "Corrupt bytecode: invalid CODE instruction count");

    my_printf(MSG_DIALOG, 1, "CODE (%lu instruction%s):",
              count, count == 1 ? "" : "s");

    pos = offset + 4;

    for (i = 0; i < count; i++) {
        if (!bc_can_read(total, pos, BC_INSTR_SIZE))
            run_error(COMPILE_ERR, "Corrupt bytecode: truncated instruction");

        opcode = data[pos];
        arity = data[pos + 1];
        flags = (unsigned int) data[pos + 2]
                | ((unsigned int) data[pos + 3] << 8);

        if (!bc_read_u32(data, total, pos + 4, &op0)
            || !bc_read_u32(data, total, pos + 8, &op1)
            || !bc_read_u32(data, total, pos + 12, &op2))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid instruction");

        opname = bc_opcode_name(opcode);
        bc_opcode_detail(detail, sizeof(detail),
                         opcode, flags, op0, op1, op2,
                         strings, nr_strings, ids, nr_ids,
                         consts, nr_consts);
        if (detail[0])
            my_printf(MSG_DIALOG, 1,
                      "  %5lu: %-10s op=0x%02x arity=%u flags=0x%04x "
                      "op0=%lu op1=%lu op2=%lu | %s",
                      i, opname, opcode, arity, flags, op0, op1, op2, detail);
        else
            my_printf(MSG_DIALOG, 1,
                      "  %5lu: %-10s op=0x%02x arity=%u flags=0x%04x "
                      "op0=%lu op1=%lu op2=%lu",
                      i, opname, opcode, arity, flags, op0, op1, op2);
        pos += BC_INSTR_SIZE;
    }

    if (payload_size > count * BC_INSTR_SIZE)
        my_printf(MSG_DIALOG, 1,
                  "  (CODE section has %lu trailing byte%s)",
                  payload_size - count * BC_INSTR_SIZE,
                  payload_size - count * BC_INSTR_SIZE == 1 ? "" : "s");
}

PRIVATE void bc_unwind(struct bc_vm *vm) {
    while (vm->depth)
        bc_leave_frame(vm);
    bc_trim_traps(vm, 0);
    bc_trim_values(&vm->stack, 0);
}

PUBLIC void bytecode_cancel(struct comal_env *env) {
    struct bc_vm *vm = env->vm;

    if (!vm)
        return;
    env->vm = NULL;
    if (vm->paused_env)
        env->nrtraps = vm->paused_traps;
    bc_unwind(vm);
    free(vm->stack.data);
    free(vm->frames);
    free(vm->main_temps);
    free(vm->traps);
    bc_free_unit(&vm->main);
    free(vm);
}

PRIVATE void bc_start(void) {
    struct bc_vm *vm;

    if (!curenv->bytecode_data || !curenv->bytecode_size)
        run_error(CMD_ERR, "No bytecode in memory (run COMPILE first)");

    clean_runenv(curenv);
    curenv->running = CMDLOOP;
    curenv->curenv = ROOTENV;
    vm = calloc(1, sizeof(*vm));
    if (!vm)
        run_error(COMPILE_ERR, "Out of memory starting bytecode VM");
    curenv->vm = vm;
    vm->root = curenv->curenv;
    vm->unit = &vm->main;
    bc_decode_unit(vm->unit, curenv->bytecode_data, curenv->bytecode_size);
    vm->main_temps = bc_new_temps(&vm->main.routines.items[0]);
    bc_char_cache_reset();
    curenv->curline = &vm->main.source[0].line;
}

/* A suspended VM belongs to its environment. Neither the dispatch loop nor
 * its setjmp target stays on the C stack while the prompt accepts commands. */
PRIVATE void bc_drive(void) {
    jmp_buf saved_errbuf;

    memcpy(saved_errbuf, ERRBUF, sizeof(ERRBUF));
    while (curenv->vm) {
        struct bc_vm *vm = curenv->vm;
        enum bc_action action;
        char filename[PATH_MAX];

        curenv->running = RUNNING;
        action = bc_exec_seq(vm, filename);
        memcpy(ERRBUF, saved_errbuf, sizeof(ERRBUF));
        if (action == BC_SUSPEND) {
            curenv->running = HALTED;
            return;
        }

        if (curenv->error)
            give_run_err(curenv->errline);
        /* Explicit END and RUN unwind all activations. Falling off main
         * must already have balanced all three stacks. */
        if (action == BC_END || action == BC_CHAIN)
            bc_unwind(vm);
        if (bytecode_stats) {
            bytecode_stats->halted = action == BC_FINISHED || action == BC_END;
            bytecode_stats->final_values = vm->stack.size;
            bytecode_stats->final_frames = vm->depth;
            bytecode_stats->final_traps = vm->nr_traps;
            if (action == BC_CHAIN)
                bytecode_stats->chains++;
        }
        finish_runenv(curenv);
        curenv->running = CMDLOOP;
        if (action != BC_CHAIN)
            return;

        /* The copied filename survives destruction of the old RUN_POOL. */
        prog_load(filename);
        prog_structure_scan();
        bytecode_compiler();
        if (!curenv->scan_ok)
            return;
        bc_start();
    }
}

PUBLIC void bytecode_run(void) {
    bc_start();
    bc_drive();
}

PUBLIC int bytecode_continue(void) {
    struct bc_vm *vm = curenv->vm;

    if (!vm || !vm->paused_env)
        return 0;
    curenv->curline = vm->paused_line;
    curenv->curenv = vm->paused_env;
    curenv->nrtraps = vm->paused_traps;
    vm->paused_env = NULL;
    bc_drive();
    return 1;
}

PUBLIC void bytecode_list(void) {
    const unsigned char *data = curenv->bytecode_data;
    unsigned long total = curenv->bytecode_size;
    unsigned int major = 0;
    unsigned int minor = 0;
    unsigned long flags = 0;
    unsigned long header_size = 0;
    unsigned long section_count = 0;
    unsigned long section_table_offset = 0;
    unsigned long entry_routine = 0;
    unsigned long entry_pc = 0;
    unsigned long i;
    unsigned long section_offset = 0;
    unsigned long kind = 0;
    unsigned long section_flags = 0;
    unsigned long data_offset = 0;
    unsigned long data_size = 0;
    unsigned long align = 0;
    unsigned long strings_offset = BC_NONE_IDX;
    unsigned long strings_size = 0;
    unsigned long ids_offset = BC_NONE_IDX;
    unsigned long ids_size = 0;
    unsigned long const_offset = BC_NONE_IDX;
    unsigned long const_size = 0;
    unsigned long code_offset = BC_NONE_IDX;
    unsigned long code_size = 0;
    char **strings = NULL;
    unsigned long nr_strings = 0;
    struct bc_rt_id *ids = NULL;
    unsigned long nr_ids = 0;
    struct bc_rt_const *consts = NULL;
    unsigned long nr_consts = 0;

    if (!data || total == 0)
        run_error(CMD_ERR, "No bytecode in memory (run COMPILE first)");

    if (!bc_can_read(total, 0, BC_HEADER_SIZE))
        run_error(COMPILE_ERR, "Corrupt bytecode: truncated header");

    if (memcmp(data, "OCB1", 4) != 0)
        run_error(COMPILE_ERR, "Corrupt bytecode: bad magic");

    if (!bc_read_u16(data, total, 4, &major)
        || !bc_read_u16(data, total, 6, &minor)
        || !bc_read_u32(data, total, 8, &flags)
        || !bc_read_u32(data, total, 12, &header_size)
        || !bc_read_u32(data, total, 16, &section_count)
        || !bc_read_u32(data, total, 20, &section_table_offset)
        || !bc_read_u32(data, total, 24, &entry_routine)
        || !bc_read_u32(data, total, 28, &entry_pc))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid header fields");

    if (header_size < BC_HEADER_SIZE || header_size > total)
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid header size");

    if (section_table_offset > total)
        run_error(COMPILE_ERR,
                  "Corrupt bytecode: invalid section table offset");

    if (section_count > (total - section_table_offset) / BC_SECTION_SIZE)
        run_error(COMPILE_ERR, "Corrupt bytecode: section table out of bounds");

    for (i = 0; i < section_count; i++) {
        section_offset = section_table_offset + i * BC_SECTION_SIZE;

        if (!bc_read_u32(data, total, section_offset, &kind)
            || !bc_read_u32(data, total, section_offset + 4, &section_flags)
            || !bc_read_u64_u32(data, total, section_offset + 8, &data_offset)
            || !bc_read_u64_u32(data, total, section_offset + 16, &data_size)
            || !bc_read_u32(data, total, section_offset + 24, &align))
            run_error(COMPILE_ERR,
                      "Corrupt bytecode: invalid section table entry");

        if (data_offset > total || data_size > total - data_offset)
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid section bounds");

        if (kind == BC_SEC_CODE && code_offset == BC_NONE_IDX) {
            code_offset = data_offset;
            code_size = data_size;
        }
    }

    my_printf(MSG_DIALOG, 1, "Bytecode image: %lu bytes", total);
    my_printf(MSG_DIALOG, 1,
              "Format OCB1 v%u.%u flags=0x%08lx header=%lu sections=%lu "
              "entry=%lu:%lu",
              major, minor, flags, header_size, section_count,
              entry_routine, entry_pc);
    my_printf(MSG_DIALOG, 1, "Sections:");

    for (i = 0; i < section_count; i++) {
        section_offset = section_table_offset + i * BC_SECTION_SIZE;

        bc_read_u32(data, total, section_offset, &kind);
        bc_read_u32(data, total, section_offset + 4, &section_flags);
        bc_read_u64_u32(data, total, section_offset + 8, &data_offset);
        bc_read_u64_u32(data, total, section_offset + 16, &data_size);
        bc_read_u32(data, total, section_offset + 24, &align);

        my_printf(MSG_DIALOG, 1,
                  "  [%2lu] %-8s kind=%lu off=%lu size=%lu align=%lu "
                  "flags=0x%08lx",
                  i, bc_section_name(kind), kind, data_offset,
                  data_size, align, section_flags);
    }

    bc_find_section(data, total, BC_SEC_STRINGS, &strings_offset, &strings_size, 0);
    bc_find_section(data, total, BC_SEC_IDS, &ids_offset, &ids_size, 0);
    bc_find_section(data, total, BC_SEC_CONST, &const_offset, &const_size, 0);

    if (strings_offset != BC_NONE_IDX)
        bc_load_strings(data, total, strings_offset, strings_size,
                        &strings, &nr_strings);

    if (ids_offset != BC_NONE_IDX && strings)
        bc_load_ids(data, total, ids_offset, ids_size,
                    strings, nr_strings, &ids, &nr_ids);

    if (const_offset != BC_NONE_IDX && strings)
        bc_load_consts(data, total, const_offset, const_size,
                       strings, nr_strings, &consts, &nr_consts);

    if (code_offset == BC_NONE_IDX)
        my_printf(MSG_DIALOG, 1, "No CODE section in bytecode image");
    else {
        struct bc_routine_table table;
        unsigned long count = bc_code_instruction_count(data, total, code_offset, code_size);
        bc_load_routines(data, total, nr_ids, count, &table);
        my_printf(MSG_DIALOG, 1, "ROUTINES (%lu):", table.count);
        for (i = 0; i < table.count; i++) {
            struct bc_routine *r = &table.items[i];
            unsigned long j;
            my_printf(MSG_DIALOG, 0, "  [%lu] %s%s(", i,
                      r->kind == BC_FUNC ? "FUNC " : r->kind == BC_PROC ? "PROC " : r->kind == BC_MODULE ? "MODULE " : "",
                      i ? ids[r->id].id->id_name : "main");
            for (j = 0; j < r->param_count; j++) {
                static const char *modes[] = {"", "REF ", "NAME ", "PROC ", "FUNC "};
                struct bc_param *p = &table.params[r->first_param + j];
                my_printf(MSG_DIALOG, 0, "%s%s%s%s", j ? ", " : "", modes[p->mode],
                          ids[p->id].id->id_name, p->array ? "()" : "");
            }
            my_printf(MSG_DIALOG, 0, ")%s pc=[%lu,%lu) temps=%lu", r->closed ? " CLOSED" : "",
                      r->start, r->end, r->nr_temps);
            if (i)
                my_printf(MSG_DIALOG, 0, " parent=%lu%s%s", r->parent,
                          r->exported ? " EXPORT" : "", r->link == BC_STATIC_LINK ? " STATIC EXTERNAL"
                          : r->link == BC_DYNAMIC_LINK ? " DYNAMIC EXTERNAL" : "");
            my_nl(MSG_DIALOG);
        }
        free(table.items);
        free(table.params);
        bc_list_code(data, total, code_offset, code_size,
                     strings, nr_strings, ids, nr_ids, consts, nr_consts);
    }

    if (ids)
        free(ids);

    if (consts)
        free(consts);

    bc_free_string_table(strings, nr_strings);
}

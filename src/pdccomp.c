/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Scan declarations and lower COMAL expressions and statements to instructions. */

#include "pdcglob.h"
#include "pdccomp.h"
#include "pdcexec.h"
#include "pdclexs.h"
#include "pdclist.h"
#include "pdcmisc.h"
#include "pdcmod.h"
#include "pdcscan.h"
#include "pdcseg.h"
#include "pdcsqash.h"
#include "pdcext.h"
#include "pdcexp.h"
#include "pdcstr.h"

#include <limits.h>
#include <math.h>

struct bc_loop_scope {
    unsigned long trap_depth;
    unsigned long *exit_jmps;
    unsigned long nr_exit_jmps;
    unsigned long cap_exit_jmps;
};

struct bc_ctx {
    struct bc_program out;
    unsigned long cap_code, cap_strings, cap_consts, cap_ids;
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

PRIVATE void bc_ctx_init(struct bc_ctx *ctx, struct bc_line *lines,
                         unsigned long nr_lines) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->out.lines = lines;
    ctx->out.nr_lines = nr_lines;
}

PRIVATE void bc_ctx_free(struct bc_ctx *ctx) {
    unsigned long i;

    free(ctx->out.data);
    free(ctx->out.routines.items);
    free(ctx->out.routines.params);

    if (ctx->out.strings) {
        for (i = 0; i < ctx->out.nr_strings; i++)
            if (ctx->out.strings[i])
                free(ctx->out.strings[i]);

        free(ctx->out.strings);
    }

    if (ctx->out.code)
        free(ctx->out.code);

    if (ctx->out.consts)
        free(ctx->out.consts);

    if (ctx->out.ids)
        free(ctx->out.ids);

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

    if (ctx->out.nr_code > ULONG_MAX - add)
        run_error(COMPILE_ERR, "Bytecode instruction overflow");

    need = ctx->out.nr_code + add;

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

    newcode = (struct bc_instr *) realloc(ctx->out.code,
                                          cap * sizeof(struct bc_instr));

    if (!newcode)
        run_error(COMPILE_ERR, "Out of memory while compiling bytecode");

    ctx->out.code = newcode;
    ctx->cap_code = cap;
}

PRIVATE void bc_ctx_reserve_strings(struct bc_ctx *ctx, unsigned long add) {
    unsigned long need;
    unsigned long cap;
    char **newstrings;

    if (ctx->out.nr_strings > ULONG_MAX - add)
        run_error(COMPILE_ERR, "Bytecode string pool overflow");

    need = ctx->out.nr_strings + add;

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

    newstrings = (char **) realloc(ctx->out.strings, cap * sizeof(char *));

    if (!newstrings)
        run_error(COMPILE_ERR, "Out of memory while compiling bytecode");

    ctx->out.strings = newstrings;
    ctx->cap_strings = cap;
}

PRIVATE void bc_ctx_reserve_consts(struct bc_ctx *ctx, unsigned long add) {
    unsigned long need;
    unsigned long cap;
    struct bc_const *newconsts;

    if (ctx->out.nr_consts > ULONG_MAX - add)
        run_error(COMPILE_ERR, "Bytecode const pool overflow");

    need = ctx->out.nr_consts + add;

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

    newconsts = (struct bc_const *) realloc(ctx->out.consts,
                                            cap * sizeof(struct bc_const));

    if (!newconsts)
        run_error(COMPILE_ERR, "Out of memory while compiling bytecode");

    ctx->out.consts = newconsts;
    ctx->cap_consts = cap;
}

PRIVATE void bc_ctx_reserve_ids(struct bc_ctx *ctx, unsigned long add) {
    unsigned long need;
    unsigned long cap;
    struct bc_iddef *newids;

    if (ctx->out.nr_ids > ULONG_MAX - add)
        run_error(COMPILE_ERR, "Bytecode id pool overflow");

    need = ctx->out.nr_ids + add;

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

    newids = (struct bc_iddef *) realloc(ctx->out.ids, cap * sizeof(struct bc_iddef));

    if (!newids)
        run_error(COMPILE_ERR, "Out of memory while compiling bytecode");

    ctx->out.ids = newids;
    ctx->cap_ids = cap;
}

PRIVATE unsigned long bc_string_index(struct bc_ctx *ctx, const char *s) {
    unsigned long i;

    for (i = 0; i < ctx->out.nr_strings; i++)
        if (strcmp(ctx->out.strings[i], s) == 0)
            return i;

    bc_ctx_reserve_strings(ctx, 1);
    ctx->out.strings[ctx->out.nr_strings] = bc_strdup(s);

    return ctx->out.nr_strings++;
}

PRIVATE unsigned long bc_id_index(struct bc_ctx *ctx, struct id_rec *id) {
    unsigned long i;
    unsigned char dtype;
    unsigned char flags = 0;
    unsigned long str_idx;

    for (i = 0; i < ctx->out.nr_ids; i++)
        if (ctx->out.ids[i].id == id)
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
    ctx->out.ids[ctx->out.nr_ids].id = id;
    ctx->out.ids[ctx->out.nr_ids].str_idx = str_idx;
    ctx->out.ids[ctx->out.nr_ids].declared_type = dtype;
    ctx->out.ids[ctx->out.nr_ids].flags = flags;

    return ctx->out.nr_ids++;
}

PRIVATE unsigned long bc_const_index(struct bc_ctx *ctx, unsigned int kind,
                                     const char *text) {
    unsigned long i;
    unsigned long str_idx = bc_string_index(ctx, text);

    for (i = 0; i < ctx->out.nr_consts; i++)
        if (ctx->out.consts[i].kind == kind && ctx->out.consts[i].str_idx == str_idx)
            return i;

    bc_ctx_reserve_consts(ctx, 1);
    ctx->out.consts[ctx->out.nr_consts].kind = (unsigned char) kind;
    ctx->out.consts[ctx->out.nr_consts].str_idx = str_idx;
    return ctx->out.nr_consts++;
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
                                   unsigned int flags,
                                   unsigned long op0, unsigned long op1,
                                   unsigned long op2) {
    unsigned long pc = ctx->out.nr_code;

    bc_ctx_reserve_code(ctx, 1);
    ctx->out.code[pc].opcode = opcode;
    ctx->out.code[pc].arity = bc_opcode_arity(opcode);
    ctx->out.code[pc].flags = flags;
    ctx->out.code[pc].op0 = op0;
    ctx->out.code[pc].op1 = op1;
    ctx->out.code[pc].op2 = op2;
    ctx->out.nr_code++;

    return pc;
}

PRIVATE void bc_code_patch_target(struct bc_ctx *ctx, unsigned long pc,
                                  unsigned long target) {
    if (pc >= ctx->out.nr_code)
        run_error(COMPILE_ERR, "Internal bytecode patch out of range");

    ctx->out.code[pc].op0 = target;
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
    if (line_idx >= ctx->out.nr_lines)
        run_error(COMPILE_ERR, "Internal bytecode line index out of range");

    bc_code_emit(ctx, BC_OP_LINE, 0,
                 ctx->out.lines[line_idx].lineno,
                 ctx->out.lines[line_idx].src_str_idx, line_idx);
}

PRIVATE void bc_compile_expression(struct bc_ctx *ctx, struct expression *exp);

PRIVATE unsigned long bc_const_index_one_for_type(struct bc_ctx *ctx,
                                                  enum VAL_TYPE type) {
    if (type == V_INT)
        return bc_const_index_int(ctx, 1);

    return bc_const_index_float(ctx, 1.0);
}

PRIVATE struct expression *bc_strip_exp_wrapper(struct expression *exp) {
    while (exp
           && (exp->optype == T_EXP_IS_NUM || exp->optype == T_EXP_IS_STRING))
        exp = exp->e.exp;

    return exp;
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

        /* Only (:expr:) shares an expression. Even matching identifiers
           in (expr:expr) can be calls or delayed NAME reads. */
        if (twoexp->exp1 == twoexp->exp2)
            flags |= 4;
        else {
            /* A fractional lower bound must fail before any side effects
               in the upper bound. Relative positions need the final length. */
            if (twoexp->exp1)
                bc_code_emit(ctx, BC_OP_CHECK_INT, 0, 0, 0, 0);
            bc_compile_expression(ctx, twoexp->exp2);
        }
    }

    return flags;
}

/* TARGET yields a reference. For indexed destinations each ARG_END
 * validates one dimension before the next expression can execute. */
PRIVATE void bc_compile_target(struct bc_ctx *ctx, struct expression *lval) {
    struct expression *e = bc_strip_exp_wrapper(lval);
    struct exp_list *index = e->e.expid.exproot;
    unsigned long rank = nr_items((struct my_list *)index);

    bc_code_emit(ctx, BC_OP_TARGET, 0, bc_id_index(ctx, e->e.expid.id), rank, 0);
    for (; index; index = index->next) {
        bc_compile_expression(ctx, index->exp);
        bc_code_emit(ctx, BC_OP_ARG_END, 0, 0, 0, 0);
    }
    if (rank)
        bc_code_emit(ctx, BC_OP_INDEX_END, 0, 0, 0, 0);
}

PRIVATE void bc_compile_slice_store(struct bc_ctx *ctx, struct two_exp *bounds) {
    unsigned int flags = bc_compile_substr_bounds(ctx, bounds);
    bc_code_emit(ctx, BC_OP_STORE_SUBSTR, flags, 0, 0, 0);
}

PRIVATE void bc_compile_store_lval(struct bc_ctx *ctx, struct expression *lval) {
    struct expression *e = bc_strip_exp_wrapper(lval);
    bc_compile_target(ctx, e);
    if (e->optype == T_SID && e->e.expsid.twoexp)
        bc_compile_slice_store(ctx, e->e.expsid.twoexp);
    else
        bc_code_emit(ctx, BC_OP_STORE, 0, bc_id_index(ctx, e->e.expid.id), 0, 0);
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
    unsigned long i = bc_find_line_index(ctx->out.lines, ctx->out.nr_lines, decl);
    return i == BC_NONE_IDX ? 0 : ctx->out.lines[i].routine_idx;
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
    bc_code_emit(ctx, BC_OP_RESOLVE, flags, bc_id_index(ctx, id), target, argc);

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

        start = bc_code_emit(ctx, BC_OP_ARG, aflags, 0, proc, 0);
        bc_compile_expression(ctx, arg->exp);
        bc_code_emit(ctx, BC_OP_ARG_END, 0, 0, 0, 0);
        bc_code_patch_target(ctx, start, ctx->out.nr_code);
    }
    if (argc)
        bc_code_emit(ctx, BC_OP_CALL, 0, 0, 0, 0);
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
            bc_code_emit(ctx, BC_OP_PUSH_CONST, 0, idx, 0, 0);
            return;

        case T_FLOAT:
            idx = bc_const_index_float(ctx, exp->e.fnum.val);
            bc_code_emit(ctx, BC_OP_PUSH_CONST, 0, idx, 0, 0);
            return;

        case T_STRING:
            idx = bc_const_index_string(ctx, exp->e.str);
            bc_code_emit(ctx, BC_OP_PUSH_CONST, 0, idx, 0, 0);
            return;

        case T_CONST:
            switch (exp->op) {
                case _TRUE:
                    idx = bc_const_index_int(ctx, 1);
                    bc_code_emit(ctx, BC_OP_PUSH_CONST, 0, idx, 0, 0);
                    return;
                case _FALSE:
                    idx = bc_const_index_int(ctx, 0);
                    bc_code_emit(ctx, BC_OP_PUSH_CONST, 0, idx, 0, 0);
                    return;
                case _PI:
                    idx = bc_const_index_float(ctx, SYS_PI);
                    bc_code_emit(ctx, BC_OP_PUSH_CONST, 0, idx, 0, 0);
                    return;
                case _EOD:
                case _ERR:
                case _ERRLINE:
                case _ERRTEXT:
                case _DIR:
                case _UNIT:
                case _KEY:
                    bc_code_emit(ctx, BC_OP_PUSH_RCONST, 0,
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
                bc_code_emit(ctx, BC_OP_SUBSTR, sflags, 0, 0, 0);
            }
            return;

        case T_SYS:
        case T_SYSS:
            bc_code_emit(ctx, BC_OP_SYS_VALUE, exp->optype == T_SYSS,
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
                bc_code_emit(ctx, BC_OP_NEG, 0, 0, 0, 0);
                return;
            }

            if (exp->op == _NOT) {
                bc_code_emit(ctx, BC_OP_NOT, 0, 0, 0, 0);
                return;
            }

            bc_code_emit(ctx, BC_OP_UNARY_FUNC, 0, (unsigned long) exp->op,
                         exp->e.exp ? 1 : 0, 0);
            return;

        case T_BINARY:
            if (exp->op == andthenSYM || exp->op == orthenSYM ||
                exp->op == andSYM || exp->op == orSYM) {
                int is_or = exp->op == orthenSYM || exp->op == orSYM;
                int always = exp->op == orthenSYM || exp->op == andthenSYM;
                unsigned long branch;
                bc_compile_expression(ctx, exp->e.twoexp.exp1);
                branch = bc_code_emit(ctx, BC_OP_SHORT, always, 0, is_or, 0);
                bc_compile_expression(ctx, exp->e.twoexp.exp2);
                bc_code_emit(ctx, is_or ? BC_OP_OR : BC_OP_AND, 0, 0, 0, 0);
                bc_code_patch_target(ctx, branch, ctx->out.nr_code);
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

                bc_code_emit(ctx, BC_OP_RND, 0, mode, 0, 0);
                return;
            }

            if (exp->op == getSYM) {
                bc_compile_expression(ctx, exp->e.twoexp.exp1);
                bc_compile_expression(ctx, exp->e.twoexp.exp2);
                bc_code_emit(ctx, BC_OP_GETS, 0, 0, 0, 0);
                return;
            }

            bc_compile_expression(ctx, exp->e.twoexp.exp1);
            bc_compile_expression(ctx, exp->e.twoexp.exp2);
            opcode = bc_binary_opcode(exp->op);

            if (!opcode)
                run_error(COMPILE_ERR,
                          "Unsupported binary operator in bytecode compiler");

            bc_code_emit(ctx, opcode, 0, 0, 0, 0);
            return;

        case T_SUBSTR:
            bc_compile_expression(ctx, exp->e.expsubstr.exp);
            sflags = bc_compile_substr_bounds(ctx, &exp->e.expsubstr.twoexp);
            bc_code_emit(ctx, BC_OP_SUBSTR, sflags, 0, 0, 0);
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
            /* As in RUN, compound assignment evaluates its target for
               the read and again for the store, with the RHS in between. */
            bc_compile_expression(ctx, work->lval);
            bc_compile_expression(ctx, work->exp);
            bc_code_emit(ctx, work->op == becplusSYM ? BC_OP_ADD : BC_OP_SUB, 0, 0, 0, 0);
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
    start = bc_code_emit(ctx, BC_OP_FILE_BEGIN, writing, 0, 0, 0);
    if (file->exp2)
        bc_compile_expression(ctx, file->exp2);
    bc_code_emit(ctx, BC_OP_POSITION, file->exp2 != NULL, 0, 0, 0);
    bc_code_patch_target(ctx, start, ctx->out.nr_code);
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
        bc_code_emit(ctx, BC_OP_USING, 0, 0, 0, 0);
    }
    for (work = p->printroot; work; work = work->next) {
        bc_compile_expression(ctx, work->exp);
        if (mod)
            bc_code_emit(ctx, file ? BC_OP_WRITE : BC_OP_FORMAT, 0, 0, 0, 0);
        else
            bc_code_emit(ctx, BC_OP_PRINT, 0, 1, !work->next && !p->pr_sep, 0);
    }
    if (mod)
        bc_code_emit(ctx, BC_OP_IO_END, 0, 0, 0, 0);
    if (!file && (mod || !p->printroot) && !p->pr_sep)
        bc_code_emit(ctx, BC_OP_PRINT, 0, 0, 1, 0);
}

PRIVATE void bc_compile_input(struct bc_ctx *ctx, struct comal_line *line) {
    struct input_modifier *mod = line->lc.inputrec.modifier;
    struct exp_list *dst;
    int file = mod && mod->type == fileSYM;
    if (file)
        bc_compile_file(ctx, &mod->data.twoexp, 0);
    else
        bc_code_emit(ctx, BC_OP_INPUT_BEGIN, 0,
                     bc_string_index(ctx, mod ? mod->data.str->s : "? "), 0, 0);
    for (dst = line->lc.inputrec.lvalroot; dst; dst = dst->next) {
        struct expression *e = bc_strip_exp_wrapper(dst->exp);
        bc_code_emit(ctx, BC_OP_INPUT, dst->next == NULL, bc_id_index(ctx, e->e.expid.id), 0, 0);
        bc_compile_store_lval(ctx, dst->exp);
    }
    bc_code_emit(ctx, BC_OP_IO_END, 0, 0, 0, 0);
}

PRIVATE void bc_compile_read(struct bc_ctx *ctx, struct comal_line *line) {
    struct exp_list *dst;
    struct two_exp *file = line->lc.readrec.modifier;
    if (file)
        bc_compile_file(ctx, file, 0);
    for (dst = line->lc.readrec.lvalroot; dst; dst = dst->next) {
        struct expression *e = bc_strip_exp_wrapper(dst->exp);
        if (!file) {
            bc_code_emit(ctx, BC_OP_DATA_VALUE, 0, 0, 0, 0);
            bc_compile_store_lval(ctx, dst->exp);
            bc_code_emit(ctx, BC_OP_DATA_NEXT, 0, 0, 0, 0);
        } else {
            struct two_exp *bounds = e->optype == T_SID ? e->e.expsid.twoexp : NULL;
            /* READ FILE selects the destination before consuming a value.
               Substring bounds are evaluated after the read. */
            bc_compile_target(ctx, e);
            bc_code_emit(ctx, BC_OP_READ, bounds ? BC_FILE_SLICE : 0,
                         bc_id_index(ctx, e->e.expid.id), 0, 0);
            if (bounds)
                bc_compile_slice_store(ctx, bounds);
        }
    }
    if (file)
        bc_code_emit(ctx, BC_OP_IO_END, 0, 0, 0, 0);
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
            bc_code_emit(ctx, BC_OP_ASSERT, 0, 0, 0, 0);
        }
        return;
    }

    if (strcmp(cmd->id_name, "env_changed") == 0 && arg->next && !arg->next->next) {
        bc_compile_expression(ctx, arg->next->exp);
        bc_code_emit(ctx, BC_OP_ENV_CHANGED, 0, 0, 0, 0);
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
        bc_code_emit(ctx, BC_OP_SYS_STAT, 0, bc_id_index(ctx, cmd), count, option);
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
                bc_code_emit(ctx, BC_OP_PUSH_CONST, 0, dimbottom_idx, 0, 0);

            bc_compile_expression(ctx, d->top);
            nr_dims++;
        }

        if (dim->strlen)
            bc_compile_expression(ctx, dim->strlen);
        else
            bc_code_emit(ctx, BC_OP_PUSH_CONST, 0, strlen_idx, 0, 0);

        bc_code_emit(ctx, BC_OP_DIM, 0, id_idx, nr_dims,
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
    unsigned long test_pc, body_pc;
    unsigned long end_idx = ctx->out.lines[line_idx].lineptr_idx;

    if (!f->stat && (end_idx == BC_NONE_IDX || ctx->out.lines[end_idx].cmd != endforSYM))
        run_error(COMPILE_ERR, "Malformed FOR block in program");

    loop_id = bc_strip_exp_wrapper(f->lval)->e.expid.id;
    ltype = loop_id->type;

    if (ltype == V_STRING)
        run_error(COMPILE_ERR, "FOR loop variable must be numeric");

    loop_idx = ctx->current->nr_loops++;
    bc_compile_target(ctx, f->lval);
    bc_code_emit(ctx, BC_OP_FOR_VAR, 0, loop_idx, 0, 0);
    bc_compile_expression(ctx, f->from);
    bc_code_emit(ctx, BC_OP_FOR_STORE, 0, loop_idx, 0, 0);
    bc_compile_expression(ctx, f->to);
    bc_code_emit(ctx, BC_OP_FOR_LIMIT, 0, loop_idx, 0, 0);

    if (f->step)
        bc_compile_expression(ctx, f->step);
    else
        bc_code_emit(ctx, BC_OP_PUSH_CONST, 0,
                     bc_const_index_one_for_type(ctx, ltype), 0, 0);

    if (f->mode == downtoSYM)
        bc_code_emit(ctx, BC_OP_NEG, 0, 0, 0, 0);

    bc_code_emit(ctx, BC_OP_FOR_STEP, 0, loop_idx, 0, 0);

    test_pc = bc_code_emit(ctx, BC_OP_FOR_TEST, 0, 0, loop_idx, 0);
    body_pc = ctx->out.nr_code;
    if (f->stat)
        bc_compile_inline_stmt(ctx, f->stat, line_idx);
    else
        bc_compile_range(ctx, line_idx + 1, end_idx);
    bc_code_emit(ctx, BC_OP_FOR_NEXT, 0, body_pc, loop_idx, 0);
    bc_code_patch_target(ctx, test_pc, ctx->out.nr_code);
}

PRIVATE void bc_compile_simple_stmt(struct bc_ctx *ctx, struct comal_line *line,
                                    unsigned long line_idx, int emit_line) {
    unsigned long jfalse = BC_NONE_IDX;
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

            bc_code_emit(ctx, BC_OP_END, 0, 0, 0, 0);
            return;

        case stopSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            if (line->lc.exp) {
                bc_compile_expression(ctx, line->lc.exp);
                bc_code_emit(ctx, BC_OP_STOP, 0, 1, 0, 0);
            } else
                bc_code_emit(ctx, BC_OP_STOP, 0, 0, 0, 0);

            return;

        case runSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_code_emit(ctx, BC_OP_CHECK_RUN, 0, 0, 0, 0);
            bc_compile_expression(ctx, line->lc.exp);
            bc_code_emit(ctx, BC_OP_RUN, 0, 0, 0, 0);
            return;

        case ifSYM:
            if (!line->lc.ifwhilerec.stat)
                run_error(COMPILE_ERR,
                          "Malformed IF statement for bytecode lowering");

            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_compile_expression(ctx, line->lc.ifwhilerec.exp);
            jfalse = bc_code_emit(ctx, BC_OP_JMP_F, 0, 0, 0, 0);
            bc_compile_inline_stmt(ctx, line->lc.ifwhilerec.stat, line_idx);
            bc_code_patch_target(ctx, jfalse, ctx->out.nr_code);
            return;

        case whileSYM:
            if (!line->lc.ifwhilerec.stat)
                run_error(COMPILE_ERR,
                          "Malformed WHILE statement for bytecode lowering");

            loop_pc = ctx->out.nr_code;

            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_compile_expression(ctx, line->lc.ifwhilerec.exp);
            jfalse = bc_code_emit(ctx, BC_OP_JMP_F, 0, 0, 0, 0);
            bc_compile_inline_stmt(ctx, line->lc.ifwhilerec.stat, line_idx);
            bc_code_emit(ctx, BC_OP_JMP, 0, loop_pc, 0, 0);
            bc_code_patch_target(ctx, jfalse, ctx->out.nr_code);
            return;

        case repeatSYM:
            if (!line->lc.ifwhilerec.exp || !line->lc.ifwhilerec.stat)
                run_error(COMPILE_ERR,
                          "Malformed REPEAT/UNTIL statement for bytecode lowering");

            loop_pc = ctx->out.nr_code;

            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_compile_inline_stmt(ctx, line->lc.ifwhilerec.stat, line_idx);
            bc_compile_expression(ctx, line->lc.ifwhilerec.exp);
            bc_code_emit(ctx, BC_OP_JMP_F, 0, loop_pc, 0, 0);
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
                jfalse = bc_code_emit(ctx, BC_OP_JMP_F, 0, 0, 0, 0);
            }
            /* EXIT crosses the lexical ENDTRAPs inside this LOOP only. */
            for (depth = ctx->trap_depth;
                 depth > ctx->loop_scopes[ctx->nr_loop_scopes - 1].trap_depth;
                 depth--)
                bc_code_emit(ctx, BC_OP_TRAP_END, 0, 0, 0, 0);
            loop_pc = bc_code_emit(ctx, BC_OP_JMP, 0, 0, 0, 0);
            bc_ctx_add_loop_exit(ctx, loop_pc);
            if (jfalse != BC_NONE_IDX)
                bc_code_patch_target(ctx, jfalse, ctx->out.nr_code);

            return;

        case trapSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);
            bc_code_emit(ctx, BC_OP_TRAP_ESC, 0, line->lc.traprec.esc == plusSYM, 0, 0);
            return;

        case retrySYM:
            if (!ctx->nr_retry_scopes)
                run_error(COMPILE_ERR, "RETRY outside HANDLER");

            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_code_emit(ctx, BC_OP_RETRY, 0,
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
            bc_code_emit(ctx, line->lc.exp ? BC_OP_RET_VALUE : BC_OP_RET, 0, 0, 0, 0);
            return;

        case importSYM: {
            struct import_list *item;
            struct id_rec *source = line->lc.importrec.id;
            unsigned long from = source ? bc_id_index(ctx, source) : BC_NONE_IDX;

            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);
            for (item = line->lc.importrec.importroot; item; item = item->next)
                bc_code_emit(ctx, BC_OP_IMPORT, item->array != 0,
                             bc_id_index(ctx, item->id), from, 0);
            return;
        }

        case openSYM: {
            struct open_rec *o = &line->lc.openrec;
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);
            bc_compile_expression(ctx, o->filename);
            bc_compile_expression(ctx, o->filenum);
            bc_code_emit(ctx, BC_OP_CHECK_OPEN, 0, 0, 0, 0);
            if (o->type == randomSYM)
                bc_compile_expression(ctx, o->reclen);
            bc_code_emit(ctx, BC_OP_OPEN, o->type == randomSYM && o->read_only, o->type, 0, 0);
            return;
        }
        case closeSYM: {
            struct exp_list *item = line->lc.exproot;
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);
            if (!item)
                bc_code_emit(ctx, BC_OP_CLOSE, 1, 0, 0, 0);
            for (; item; item = item->next) {
                bc_compile_expression(ctx, item->exp);
                bc_code_emit(ctx, BC_OP_CLOSE, 0, 0, 0, 0);
            }
            return;
        }
        case select_inputSYM:
        case select_outputSYM: {
            unsigned int op = line->cmd == select_inputSYM ? BC_OP_SELECT_IN : BC_OP_SELECT_OUT;
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);
            bc_code_emit(ctx, op, 0, 0, 0, 0);
            bc_compile_expression(ctx, line->lc.exp);
            bc_code_emit(ctx, op, 1, 0, 0, 0);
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
                bc_code_emit(ctx, BC_OP_WRITE, 0, 0, 0, 0);
            }
            bc_code_emit(ctx, BC_OP_IO_END, 0, 0, 0, 0);
            return;
        }
        case restoreSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);
            bc_code_emit(ctx, BC_OP_RESTORE, 0,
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
            bc_code_emit(ctx, BC_OP_SYS_FILE, line->lc.exp != NULL, line->cmd, 0, 0);
            return;

        case traceSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_code_emit(ctx, BC_OP_TRACE, 0,
                         (unsigned long) (strcmp(exp_cmd(line->lc.exp), "on") == 0),
                         0, 0);
            return;

        case pageSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);

            bc_code_emit(ctx, BC_OP_PAGE, 0, 0, 0, 0);
            return;

        case copySYM:
        case cursorSYM:
            if (emit_line)
                bc_emit_line_instr(ctx, line_idx);
            bc_compile_expression(ctx, line->lc.twoexp.exp1);
            bc_compile_expression(ctx, line->lc.twoexp.exp2);
            bc_code_emit(ctx, line->cmd == copySYM ? BC_OP_COPY : BC_OP_CURSOR, 0, 0, 0, 0);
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

    tmp = ctx->out.lines[if_idx].lineptr_idx;

    if (tmp == BC_NONE_IDX)
        run_error(COMPILE_ERR, "Malformed IF block in program");

    while (tmp != BC_NONE_IDX && ctx->out.lines[tmp].cmd == elifSYM) {
        cond_count++;
        tmp = ctx->out.lines[tmp].lineptr_idx;
    }

    if (tmp == BC_NONE_IDX)
        run_error(COMPILE_ERR, "Malformed IF/ELIF chain in program");

    if (ctx->out.lines[tmp].cmd == elseSYM) {
        else_idx = tmp;
        endif_idx = ctx->out.lines[tmp].lineptr_idx;
    } else
        endif_idx = tmp;

    if (endif_idx == BC_NONE_IDX || ctx->out.lines[endif_idx].cmd != endifSYM)
        run_error(COMPILE_ERR, "Malformed IF block terminator in program");

    conds = (unsigned long *) calloc(cond_count, sizeof(unsigned long));
    test_pcs = (unsigned long *) calloc(cond_count, sizeof(unsigned long));
    false_jmps = (unsigned long *) calloc(cond_count, sizeof(unsigned long));
    end_jmps = (unsigned long *) calloc(cond_count, sizeof(unsigned long));

    if (!conds || !test_pcs || !false_jmps || !end_jmps)
        run_error(COMPILE_ERR, "Out of memory while compiling IF block");

    conds[0] = if_idx;
    tmp = ctx->out.lines[if_idx].lineptr_idx;

    for (k = 1; k < cond_count; k++) {
        conds[k] = tmp;
        tmp = ctx->out.lines[tmp].lineptr_idx;
    }

    for (k = 0; k < cond_count; k++) {
        struct comal_line *line = ctx->out.lines[conds[k]].line;
        struct expression *cond_exp = (k == 0) ? line->lc.ifwhilerec.exp : line->lc.exp;

        test_pcs[k] = ctx->out.nr_code;
        bc_emit_line_instr(ctx, conds[k]);
        bc_compile_expression(ctx, cond_exp);
        false_jmps[k] = bc_code_emit(ctx, BC_OP_JMP_F, 0, 0, 0, 0);

        body_start = conds[k] + 1;

        if (k + 1 < cond_count)
            body_end = conds[k + 1];
        else if (else_idx != BC_NONE_IDX)
            body_end = else_idx;
        else
            body_end = endif_idx;

        bc_compile_range(ctx, body_start, body_end);
        end_jmps[k] = bc_code_emit(ctx, BC_OP_JMP, 0, 0, 0, 0);
    }

    if (else_idx != BC_NONE_IDX) {
        else_body_pc = ctx->out.nr_code;
        bc_compile_range(ctx, else_idx + 1, endif_idx);
    }

    end_pc = ctx->out.nr_code;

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
    unsigned long end_idx = ctx->out.lines[while_idx].lineptr_idx;
    unsigned long loop_pc;
    unsigned long jfalse;

    if (end_idx == BC_NONE_IDX || ctx->out.lines[end_idx].cmd != endwhileSYM)
        run_error(COMPILE_ERR, "Malformed WHILE block in program");

    loop_pc = ctx->out.nr_code;
    bc_emit_line_instr(ctx, while_idx);
    bc_compile_expression(ctx, ctx->out.lines[while_idx].line->lc.ifwhilerec.exp);
    jfalse = bc_code_emit(ctx, BC_OP_JMP_F, 0, 0, 0, 0);
    bc_compile_range(ctx, while_idx + 1, end_idx);
    bc_code_emit(ctx, BC_OP_JMP, 0, loop_pc, 0, 0);
    bc_code_patch_target(ctx, jfalse, ctx->out.nr_code);
    *next_idx = end_idx + 1;
}

PRIVATE void bc_compile_repeat_block(struct bc_ctx *ctx, unsigned long rep_idx,
                                     unsigned long *next_idx) {
    unsigned long until_idx = ctx->out.lines[rep_idx].lineptr_idx;
    unsigned long loop_pc = ctx->out.nr_code;

    if (until_idx == BC_NONE_IDX || ctx->out.lines[until_idx].cmd != untilSYM)
        run_error(COMPILE_ERR, "Malformed REPEAT block in program");

    bc_emit_line_instr(ctx, rep_idx);
    bc_compile_range(ctx, rep_idx + 1, until_idx);
    bc_emit_line_instr(ctx, until_idx);
    bc_compile_expression(ctx, ctx->out.lines[until_idx].line->lc.exp);
    bc_code_emit(ctx, BC_OP_JMP_F, 0, loop_pc, 0, 0);
    *next_idx = until_idx + 1;
}

PRIVATE void bc_compile_loop_block(struct bc_ctx *ctx, unsigned long loop_idx,
                                   unsigned long *next_idx) {
    unsigned long end_idx = ctx->out.lines[loop_idx].lineptr_idx;
    unsigned long loop_pc;
    unsigned long end_pc;

    if (end_idx == BC_NONE_IDX || ctx->out.lines[end_idx].cmd != endloopSYM)
        run_error(COMPILE_ERR, "Malformed LOOP block in program");

    bc_emit_line_instr(ctx, loop_idx);
    loop_pc = ctx->out.nr_code;
    bc_ctx_push_loop_scope(ctx);
    bc_compile_range(ctx, loop_idx + 1, end_idx);
    bc_code_emit(ctx, BC_OP_JMP, 0, loop_pc, 0, 0);
    end_pc = ctx->out.nr_code;
    bc_ctx_pop_loop_scope(ctx, end_pc);
    *next_idx = end_idx + 1;
}

PRIVATE void bc_compile_procfunc_block(struct bc_ctx *ctx,
                                       unsigned long pf_idx,
                                       unsigned long *next_idx) {
    struct comal_line *line = ctx->out.lines[pf_idx].line;
    unsigned long end_idx;
    int end_cmd;

    if (line->lc.pfrec.external) {
        bc_emit_line_instr(ctx, pf_idx);
        *next_idx = pf_idx + 1;
        return;
    }

    end_cmd = (line->cmd == procSYM) ? endprocSYM : endfuncSYM;
    end_idx = ctx->out.lines[pf_idx].lineptr_idx;

    if (end_idx == BC_NONE_IDX || ctx->out.lines[end_idx].cmd != end_cmd)
        run_error(COMPILE_ERR, "Malformed %s block in program",
                  line->cmd == procSYM ? "PROC" : "FUNC");

    bc_emit_line_instr(ctx, pf_idx);
    *next_idx = end_idx + 1;
}

PRIVATE void bc_compile_trap_block(struct bc_ctx *ctx, unsigned long trap_idx,
                                   unsigned long *next_idx) {
    unsigned long close_idx = ctx->out.lines[trap_idx].lineptr_idx;
    unsigned long handler_idx = BC_NONE_IDX;
    unsigned long end_idx;
    unsigned long enter_pc;
    unsigned long arm_pc;
    unsigned long jskip_handler = BC_NONE_IDX;
    unsigned long handler_pc = BC_NONE_IDX;
    unsigned long trap_end_pc;

    if (close_idx == BC_NONE_IDX)
        run_error(COMPILE_ERR, "Malformed TRAP block in program");

    if (ctx->out.lines[close_idx].cmd == handlerSYM) {
        handler_idx = close_idx;
        end_idx = ctx->out.lines[handler_idx].lineptr_idx;
    } else
        end_idx = close_idx;

    if (end_idx == BC_NONE_IDX || ctx->out.lines[end_idx].cmd != endtrapSYM)
        run_error(COMPILE_ERR, "Malformed TRAP block terminator in program");

    bc_emit_line_instr(ctx, trap_idx);
    enter_pc = bc_code_emit(ctx, BC_OP_TRAP_ENTER, 0,
                            BC_NONE_IDX, BC_NONE_IDX, BC_NONE_IDX);
    arm_pc = bc_code_emit(ctx, BC_OP_TRAP_ARM, 0, 0, 0, 0);
    ctx->trap_depth++;
    bc_compile_range(ctx, trap_idx + 1, handler_idx != BC_NONE_IDX ? handler_idx : end_idx);
    bc_code_emit(ctx, BC_OP_TRAP_DISARM, 0, 0, 0, 0);

    if (handler_idx != BC_NONE_IDX)
        jskip_handler = bc_code_emit(ctx, BC_OP_JMP, 0, 0, 0, 0);

    if (handler_idx != BC_NONE_IDX) {
        handler_pc = ctx->out.nr_code;
        bc_ctx_push_retry_scope(ctx, arm_pc);
        bc_compile_range(ctx, handler_idx + 1, end_idx);
        bc_ctx_pop_retry_scope(ctx);
    }

    ctx->trap_depth--;
    trap_end_pc = ctx->out.nr_code;
    bc_code_emit(ctx, BC_OP_TRAP_END, 0, 0, 0, 0);

    if (jskip_handler != BC_NONE_IDX)
        bc_code_patch_target(ctx, jskip_handler, trap_end_pc);

    if (enter_pc >= ctx->out.nr_code)
        run_error(COMPILE_ERR, "Internal compiler error: TRAP patch out of range");

    ctx->out.code[enter_pc].op0 = handler_pc;
    ctx->out.code[enter_pc].op1 = trap_end_pc;
    ctx->out.code[enter_pc].op2 = arm_pc;
    *next_idx = end_idx + 1;
}

PRIVATE int bc_if_long_supported(struct bc_ctx *ctx, unsigned long if_idx) {
    unsigned long walk = ctx->out.lines[if_idx].lineptr_idx;

    if (!bc_expr_supported(ctx->out.lines[if_idx].line->lc.ifwhilerec.exp))
        return 0;

    if (walk == BC_NONE_IDX)
        return 0;

    while (walk != BC_NONE_IDX && ctx->out.lines[walk].cmd == elifSYM) {
        if (!bc_expr_supported(ctx->out.lines[walk].line->lc.exp))
            return 0;

        walk = ctx->out.lines[walk].lineptr_idx;
    }

    if (walk == BC_NONE_IDX)
        return 0;

    if (ctx->out.lines[walk].cmd == elseSYM)
        walk = ctx->out.lines[walk].lineptr_idx;

    return walk != BC_NONE_IDX && ctx->out.lines[walk].cmd == endifSYM;
}

PRIVATE int bc_while_long_supported(struct bc_ctx *ctx, unsigned long while_idx) {
    unsigned long end_idx = ctx->out.lines[while_idx].lineptr_idx;

    if (!bc_expr_supported(ctx->out.lines[while_idx].line->lc.ifwhilerec.exp))
        return 0;

    return end_idx != BC_NONE_IDX && ctx->out.lines[end_idx].cmd == endwhileSYM;
}

PRIVATE int bc_repeat_long_supported(struct bc_ctx *ctx, unsigned long rep_idx) {
    unsigned long until_idx = ctx->out.lines[rep_idx].lineptr_idx;

    if (until_idx == BC_NONE_IDX || ctx->out.lines[until_idx].cmd != untilSYM)
        return 0;

    return bc_expr_supported(ctx->out.lines[until_idx].line->lc.exp);
}

PRIVATE int bc_loop_long_supported(struct bc_ctx *ctx, unsigned long loop_idx) {
    unsigned long end_idx = ctx->out.lines[loop_idx].lineptr_idx;

    return end_idx != BC_NONE_IDX && ctx->out.lines[end_idx].cmd == endloopSYM;
}

PRIVATE int bc_procfunc_long_supported(struct bc_ctx *ctx,
                                       unsigned long pf_idx) {
    struct comal_line *line = ctx->out.lines[pf_idx].line;
    unsigned long end_idx;
    int end_cmd;

    if (line->lc.pfrec.external)
        return 1;

    end_cmd = (line->cmd == procSYM) ? endprocSYM : endfuncSYM;
    end_idx = ctx->out.lines[pf_idx].lineptr_idx;

    return end_idx != BC_NONE_IDX && ctx->out.lines[end_idx].cmd == end_cmd;
}

PRIVATE int bc_module_long_supported(struct bc_ctx *ctx,
                                     unsigned long module_idx) {
    unsigned long end_idx = ctx->out.lines[module_idx].lineptr_idx;

    return end_idx != BC_NONE_IDX && ctx->out.lines[end_idx].cmd == endmoduleSYM;
}

PRIVATE void bc_compile_module_block(struct bc_ctx *ctx,
                                     unsigned long module_idx,
                                     unsigned long *next_idx) {
    unsigned long end_idx = ctx->out.lines[module_idx].lineptr_idx;

    if (end_idx == BC_NONE_IDX || ctx->out.lines[end_idx].cmd != endmoduleSYM)
        run_error(COMPILE_ERR, "Malformed MODULE block in program");

    bc_emit_line_instr(ctx, module_idx);
    *next_idx = end_idx + 1;
}

PRIVATE int bc_trap_long_supported(struct bc_ctx *ctx, unsigned long trap_idx) {
    unsigned long close_idx;
    unsigned long end_idx;
    struct comal_line *line = ctx->out.lines[trap_idx].line;

    if (line->lc.traprec.esc)
        return 0;

    close_idx = ctx->out.lines[trap_idx].lineptr_idx;

    if (close_idx == BC_NONE_IDX)
        return 0;

    if (ctx->out.lines[close_idx].cmd == handlerSYM)
        end_idx = ctx->out.lines[close_idx].lineptr_idx;
    else
        end_idx = close_idx;

    return end_idx != BC_NONE_IDX && ctx->out.lines[end_idx].cmd == endtrapSYM;
}

PRIVATE int bc_case_when_op_supported(int op) {
    return bc_binary_opcode(op) != 0;
}

PRIVATE int bc_case_long_supported(struct bc_ctx *ctx, unsigned long case_idx) {
    unsigned long walk = ctx->out.lines[case_idx].lineptr_idx;
    struct comal_line *line = ctx->out.lines[case_idx].line;

    if (!line->lc.exp || !bc_expr_supported(line->lc.exp))
        return 0;

    if (walk == BC_NONE_IDX || ctx->out.lines[walk].cmd != whenSYM)
        return 0;

    while (walk != BC_NONE_IDX && ctx->out.lines[walk].cmd == whenSYM) {
        struct when_list *when = ctx->out.lines[walk].line->lc.whenroot;

        if (!when)
            return 0;

        while (when) {
            if (!bc_case_when_op_supported(when->op)
                || !bc_expr_supported(when->exp))
                return 0;

            when = when->next;
        }

        walk = ctx->out.lines[walk].lineptr_idx;
    }

    if (walk == BC_NONE_IDX)
        return 0;

    if (ctx->out.lines[walk].cmd == otherwiseSYM)
        walk = ctx->out.lines[walk].lineptr_idx;

    return walk != BC_NONE_IDX && ctx->out.lines[walk].cmd == endcaseSYM;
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

    walk = ctx->out.lines[case_idx].lineptr_idx;

    while (walk != BC_NONE_IDX && ctx->out.lines[walk].cmd == whenSYM)
        walk = ctx->out.lines[walk].lineptr_idx;

    if (walk == BC_NONE_IDX)
        run_error(COMPILE_ERR, "Malformed CASE block in program");

    if (ctx->out.lines[walk].cmd == otherwiseSYM) {
        otherwise_idx = walk;
        end_idx = ctx->out.lines[walk].lineptr_idx;
    } else
        end_idx = walk;

    if (end_idx == BC_NONE_IDX || ctx->out.lines[end_idx].cmd != endcaseSYM)
        run_error(COMPILE_ERR, "Malformed CASE block terminator in program");

    bc_emit_line_instr(ctx, case_idx);
    bc_compile_expression(ctx, ctx->out.lines[case_idx].line->lc.exp);

    walk = ctx->out.lines[case_idx].lineptr_idx;

    while (walk != BC_NONE_IDX && ctx->out.lines[walk].cmd == whenSYM) {
        struct when_list *when = ctx->out.lines[walk].line->lc.whenroot;
        unsigned long clause_end = ctx->out.lines[walk].lineptr_idx;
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

            bc_code_emit(ctx, BC_OP_DUP, 0, 0, 0, 0);
            bc_compile_expression(ctx, when->exp);
            bc_code_emit(ctx, bc_binary_opcode(when->op), 0, 0, 0, 0);
            true_jmps[nr_true_jmps++] =
                    bc_code_emit(ctx, BC_OP_JMP_T, 0, 0, 0, 0);
            when = when->next;
        }

        jnext = bc_code_emit(ctx, BC_OP_JMP, 0, 0, 0, 0);
        body_pc = ctx->out.nr_code;

        for (k = 0; k < nr_true_jmps; k++)
            bc_code_patch_target(ctx, true_jmps[k], body_pc);

        free(true_jmps);
        true_jmps = NULL;

        bc_code_emit(ctx, BC_OP_POP, 0, 0, 0, 0);
        bc_compile_range(ctx, walk + 1, clause_end);
        jend = bc_code_emit(ctx, BC_OP_JMP, 0, 0, 0, 0);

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
        bc_code_patch_target(ctx, jnext, ctx->out.nr_code);
        walk = clause_end;
    }

    if (otherwise_idx != BC_NONE_IDX) {
        bc_emit_line_instr(ctx, otherwise_idx);
        bc_code_emit(ctx, BC_OP_POP, 0, 0, 0, 0);
        bc_compile_range(ctx, otherwise_idx + 1, end_idx);
    } else
        bc_code_emit(ctx, BC_OP_POP, 0, 0, 0, 0);

    for (k = 0; k < nr_end_jmps; k++)
        bc_code_patch_target(ctx, end_jmps[k], ctx->out.nr_code);

    free(end_jmps);
    *next_idx = end_idx + 1;
}

PRIVATE void bc_compile_range(struct bc_ctx *ctx, unsigned long start,
                              unsigned long end) {
    unsigned long idx = start;

    while (idx < end) {
        struct comal_line *line = ctx->out.lines[idx].line;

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
            idx = ctx->out.lines[idx].lineptr_idx + 1;
        } else {
            bc_compile_simple_stmt(ctx, line, idx, 1);
            idx++;
        }
    }
}

PRIVATE void bc_discover_routines(struct bc_ctx *ctx) {
    struct bc_routine_table *table = &ctx->out.routines;
    unsigned long i, next = 0;

    table->count = 1;  /* main */
    for (i = 0; i < ctx->out.nr_lines; i++) {
        struct bc_line *line = &ctx->out.lines[i];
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
    for (i = 0; i < ctx->out.nr_lines; i++) {
        struct bc_line *line = &ctx->out.lines[i];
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

/* DATA expressions run at READ time, in the reader's environment. The
 * ranges follow HALT, so reaching the DATA statement has no side effects. */
PRIVATE void bc_compile_data(struct bc_ctx *ctx) {
    struct exp_list *item;
    unsigned long i, count = 0;
    for (i = 0; i < ctx->out.nr_lines; i++)
        if (ctx->out.lines[i].cmd == dataSYM)
            count += nr_items((struct my_list *)ctx->out.lines[i].line->lc.exproot);
    if (!count)
        return;
    ctx->out.data = calloc(count, sizeof(*ctx->out.data));
    if (!ctx->out.data)
        run_error(COMPILE_ERR, "Out of memory compiling DATA");
    for (i = 0; i < ctx->out.nr_lines; i++) {
        if (ctx->out.lines[i].cmd != dataSYM)
            continue;
        for (item = ctx->out.lines[i].line->lc.exproot; item; item = item->next) {
            struct bc_data_item *entry = &ctx->out.data[ctx->out.nr_data++];
            entry->line = ctx->out.lines[i].lineno;
            entry->entry = ctx->out.nr_code;
            bc_compile_expression(ctx, item->exp);
            bc_code_emit(ctx, BC_OP_ARG_END, 0, 0, 0, 0);
        }
    }
}

PRIVATE void bc_compile_program(struct bc_ctx *ctx) {
    struct mod_entry *module;
    unsigned long i;

    bc_discover_routines(ctx);
    ctx->current = &ctx->out.routines.items[0];
    /* The scanner registers used modules in initialization order. */
    for (module = mod_first(); module; module = module->next) {
        unsigned long idx = bc_routine_index(ctx, module->line);
        if (idx)
            bc_code_emit(ctx, BC_OP_RESOLVE, BC_MODULE, ctx->out.routines.items[idx].id, idx, 0);
    }
    bc_compile_range(ctx, 0, ctx->out.nr_lines);
    /* Always bind pending branches to a terminator, even after inline END. */
    bc_code_emit(ctx, BC_OP_HALT, 0, 0, 0, 0);
    ctx->late_binding = 1;
    bc_compile_data(ctx);
    ctx->late_binding = 0;
    ctx->out.routines.items[0].end = ctx->out.nr_code;

    for (i = 0; i < ctx->out.nr_lines; i++) {
        struct bc_line *line = &ctx->out.lines[i];
        struct bc_routine *r;
        if (!line->routine_idx)
            continue;
        r = &ctx->out.routines.items[line->routine_idx];
        ctx->declaration = line->line;
        ctx->current = r;
        r->start = ctx->out.nr_code;
        if (r->link) {
            /* Resolve the filename in the caller before binding any actual. */
            ctx->declaration = line->line->lc.pfrec.fatherproc;
            bc_compile_expression(ctx, line->line->lc.pfrec.external->filename);
            bc_code_emit(ctx, BC_OP_LINK, 0, 0, 0, 0);
            r->end = ctx->out.nr_code;
            continue;
        }
        bc_compile_range(ctx, i + 1, line->lineptr_idx);
        bc_emit_line_instr(ctx, line->lineptr_idx);
        /* RET without a value in a function raises NORETURN_ERR. */
        bc_code_emit(ctx, BC_OP_RET, 0, 0, 0, 0);
        r->end = ctx->out.nr_code;
    }
}

PUBLIC struct bc_buf bc_compile_unit(struct comal_line *root, int report,
                                      struct expression *direct, int kind) {
    struct bc_line *lines = NULL;
    unsigned long nr_lines = 0;
    struct bc_buf image;
    struct bc_ctx ctx;
    unsigned long nr_instr = 0;
    unsigned long i;

    lines = bc_collect_lines(root, &nr_lines);
    bc_ctx_init(&ctx, lines, nr_lines);

    for (i = 0; i < nr_lines; i++)
        ctx.out.lines[i].src_str_idx = bc_string_index(&ctx, ctx.out.lines[i].text);

    if (direct) {
        /* A procedure or function entered at STOP is a new call site
         * against the suspended lexical environment. */
        bc_discover_routines(&ctx);
        ctx.current = &ctx.out.routines.items[0];
        ctx.late_binding = 1;
        bc_compile_call(&ctx, direct, kind);
        if (kind == funcSYM)
            bc_code_emit(&ctx, BC_OP_ARG_END, 0, 0, 0, 0);
        bc_code_emit(&ctx, BC_OP_HALT, 0, 0, 0, 0);
        ctx.current->end = ctx.out.nr_code;
    } else
        bc_compile_program(&ctx);

    image = bc_encode(&ctx.out);
    nr_instr = ctx.out.nr_code;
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

/* Only the loader needs a parsed segment. Isolate its allocations and
 * restore the scanner's namespace even if opening or scanning fails. */
PUBLIC struct bc_buf bc_compile_segment(const struct bc_unit *host,
                                        const struct bc_routine *r, char *path) {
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
    curenv->globalproc = host->globals;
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
    for (i = 1; i < host->routines.count; i++) {
        struct bc_routine *export = &host->routines.items[i];
        if (export->exported) {
            struct comal_line *alias = GETCORE_PRIVATE(pool, struct comal_line);
            *alias = export->decl;
            alias->lc.pfrec.proclink = curenv->globalproc;
            curenv->globalproc = alias;
        }
    }
    seg.compiled_caller = 1;
    seg.has_data = host->nr_data != 0;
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

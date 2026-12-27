/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* CLIST formats decoded units. All wire-format reads live in pdcdec.c. */

#include "pdcglob.h"
#include "pdcbyte.h"
#include "pdcimage.h"
#include "pdcexec.h"
#include "pdclexs.h"
#include "pdcmisc.h"

#define BC_CLIST_DETAIL_SIZE 256U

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

PRIVATE const char *bc_id_name_for_list(const struct bc_unit *unit, unsigned long idx) {
    if (idx >= unit->nr_ids || !unit->ids[idx].id)
        return NULL;
    return unit->ids[idx].id->id_name;
}

PRIVATE void bc_format_const_for_list(char *out, size_t out_size,
                                      const struct bc_unit *unit, unsigned long idx) {
    const struct bc_rt_const *value;
    const char *kind_name;
    const char *s;
    unsigned long slen;

    if (idx >= unit->nr_consts) {
        snprintf(out, out_size, "const[%lu]=<out-of-range>", idx);
        return;
    }

    value = &unit->consts[idx];
    kind_name = bc_const_kind_name(value->kind);

    if (value->kind == BC_CONST_INT) {
        snprintf(out, out_size, "const[%lu]=%s %ld",
                 idx, kind_name, value->ival);
        return;
    }

    if (value->kind == BC_CONST_FLOAT) {
        snprintf(out, out_size, "const[%lu]=%s %g",
                 idx, kind_name, value->fval);
        return;
    }

    if (value->kind == BC_CONST_STRING) {
        if (value->str_idx >= unit->nr_strings) {
            snprintf(out, out_size, "const[%lu]=STRING <bad-str-idx:%lu>",
                     idx, value->str_idx);
            return;
        }

        s = unit->strings[value->str_idx] ? unit->strings[value->str_idx] : "";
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
                              const struct bc_unit *unit, const struct bc_instr *op) {
    unsigned int flags = op->flags;
    unsigned long op0 = op->op0, op1 = op->op1, op2 = op->op2;
    const char *id_name;
    const char *mode_name;
    const char *runtime_name;

    out[0] = '\0';

    switch (op->opcode) {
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
            bc_format_const_for_list(out, out_size, unit, op0);
            break;

        case BC_OP_PUSH_RCONST:
            runtime_name = bc_runtime_const_name(op0);
            if (!runtime_name)
                runtime_name = lex_sym((int) op0);
            if (!runtime_name || !*runtime_name)
                runtime_name = "<unknown>";
            snprintf(out, out_size, "runtime_const=%s(%lu)", runtime_name, op0);
            break;

        case BC_OP_FOR_TEST:
        case BC_OP_FOR_NEXT:
            snprintf(out, out_size, "loop[%lu] target_pc=%lu", op1, op0);
            break;

        case BC_OP_FOR_VAR:
        case BC_OP_FOR_STORE:
        case BC_OP_FOR_LIMIT:
        case BC_OP_FOR_STEP:
            snprintf(out, out_size, "loop[%lu]", op0);
            break;

        case BC_OP_TRAP_ESC:
            snprintf(out, out_size, "escape=%s", op0 ? "enabled" : "disabled");
            break;

        case BC_OP_TARGET:
            id_name = bc_id_name_for_list(unit, op0);
            if (id_name)
                snprintf(out, out_size, "id[%lu]=%s dims=%lu",
                         op0, id_name, op1);
            else
                snprintf(out, out_size, "id[%lu] dims=%lu", op0, op1);
            break;

        case BC_OP_SUBSTR:
        case BC_OP_STORE_SUBSTR:
            bc_format_substr_flags(out, out_size, flags);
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
        case BC_OP_STORE:
        case BC_OP_READ:
        case BC_OP_INPUT:
            id_name = bc_id_name_for_list(unit, op0);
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
            id_name = bc_id_name_for_list(unit, op0);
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
            id_name = bc_id_name_for_list(unit, op0);
            snprintf(out, out_size, "%s%s%s target=%lu argc=%lu",
                     flags == BC_PROC ? "PROC " : flags == BC_MODULE ? "MODULE " : "",
                     id_name ? id_name : "?",
                     flags & BC_WHOLE_ARRAY ? "()" : "", op1, op2);
            break;

        case BC_OP_ARG:
            snprintf(out, out_size, "resume=%lu proc=%lu", op0, op1);
            break;

        case BC_OP_IMPORT:
            if (op0 < unit->nr_ids && (op1 == BC_NONE_IDX || op1 < unit->nr_ids))
                snprintf(out, out_size, "%s%s from %s", unit->ids[op0].id->id_name,
                         flags ? "()" : "", op1 == BC_NONE_IDX ? "parent" : unit->ids[op1].id->id_name);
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

PRIVATE void bc_list_code(const struct bc_unit *unit, unsigned long size) {
    unsigned long count = unit->nr_instr;
    unsigned long payload_size = size - 4;
    unsigned long i;

    my_printf(MSG_DIALOG, 1, "CODE (%lu instruction%s):",
              count, count == 1 ? "" : "s");

    for (i = 0; i < count; i++) {
        const struct bc_instr *op = &unit->code[i];
        char detail[BC_CLIST_DETAIL_SIZE];

        bc_opcode_detail(detail, sizeof(detail), unit, op);
        my_printf(MSG_DIALOG, 1,
                  "  %5lu: %-10s op=0x%02x arity=%u flags=0x%04x "
                  "op0=%lu op1=%lu op2=%lu%s%s",
                  i, bc_opcode_name(op->opcode), op->opcode, op->arity, op->flags,
                  op->op0, op->op1, op->op2, detail[0] ? " | " : "", detail);
    }

    if (payload_size > count * BC_INSTR_SIZE)
        my_printf(MSG_DIALOG, 1,
                  "  (CODE section has %lu trailing byte%s)",
                  payload_size - count * BC_INSTR_SIZE,
                  payload_size - count * BC_INSTR_SIZE == 1 ? "" : "s");
}

PRIVATE void bc_list_routines(const struct bc_unit *unit) {
    const struct bc_routine_table *table = &unit->routines;
    unsigned long i;

    my_printf(MSG_DIALOG, 1, "ROUTINES (%lu):", table->count);
    for (i = 0; i < table->count; i++) {
        const struct bc_routine *r = &table->items[i];
        unsigned long j;
        my_printf(MSG_DIALOG, 0, "  [%lu] %s%s(", i,
                  r->kind == BC_FUNC ? "FUNC " : r->kind == BC_PROC ? "PROC " : r->kind == BC_MODULE ? "MODULE " : "",
                  i ? unit->ids[r->id].id->id_name : "main");
        for (j = 0; j < r->param_count; j++) {
            static const char *modes[] = {"", "REF ", "NAME ", "PROC ", "FUNC "};
            const struct bc_param *p = &table->params[r->first_param + j];
            my_printf(MSG_DIALOG, 0, "%s%s%s%s", j ? ", " : "", modes[p->mode],
                      unit->ids[p->id].id->id_name, p->array ? "()" : "");
        }
        my_printf(MSG_DIALOG, 0, ")%s pc=[%lu,%lu) loops=%lu", r->closed ? " CLOSED" : "",
                  r->start, r->end, r->nr_loops);
        if (i)
            my_printf(MSG_DIALOG, 0, " parent=%lu%s%s", r->parent,
                      r->exported ? " EXPORT" : "", r->link == BC_STATIC_LINK ? " STATIC EXTERNAL"
                      : r->link == BC_DYNAMIC_LINK ? " DYNAMIC EXTERNAL" : "");
        my_nl(MSG_DIALOG);
    }
}

PUBLIC void bytecode_list(void) {
    struct bc_unit unit = {0};
    const struct bc_directory *dir = &unit.directory;
    unsigned long i, code_size = 0;

    if (!curenv->bytecode_data || !curenv->bytecode_size)
        run_error(CMD_ERR, "No bytecode in memory (run COMPILE first)");

    bc_decode_unit(&unit, curenv->bytecode_data, curenv->bytecode_size);
    my_printf(MSG_DIALOG, 1, "Bytecode image: %lu bytes", curenv->bytecode_size);
    my_printf(MSG_DIALOG, 1,
              "Format OCB1 v%u.%u flags=0x%08lx header=%lu sections=%lu "
              "entry=%lu:%lu",
              dir->major, dir->minor, dir->flags, dir->header_size, dir->count,
              dir->entry_routine, dir->entry_pc);
    my_printf(MSG_DIALOG, 1, "Sections:");
    for (i = 0; i < dir->count; i++) {
        const struct bc_section_info *sec = &dir->sections[i];
        my_printf(MSG_DIALOG, 1,
                  "  [%2lu] %-8s kind=%lu off=%lu size=%lu align=%lu "
                  "flags=0x%08lx",
                  i, bc_section_name(sec->kind), sec->kind, sec->offset,
                  sec->size, sec->align, sec->flags);
        if (sec->kind == BC_SEC_CODE)
            code_size = sec->size;
    }
    bc_list_routines(&unit);
    bc_list_code(&unit, code_size);
    bc_free_unit(&unit);
}

/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Finalize and verify the common program built by the compiler or CLOAD. */

#include "pdcglob.h"
#include "pdcprogram.h"
#include "pdcexec.h"
#include "pdcid.h"
#include "pdcval.h"

#include <errno.h>
#include <limits.h>
#include <math.h>

PUBLIC struct bc_program *bc_new_program(void) {
    struct bc_program *p = calloc(1, sizeof(*p));
    if (!p)
        run_error(COMPILE_ERR, "Out of memory creating bytecode program");
    p->references = 1;
    return p;
}

PUBLIC struct bc_program *bc_retain_program(struct bc_program *p) {
    p->references++;
    return p;
}

PUBLIC void bc_release_program(struct bc_program *p) {
    unsigned long i;
    if (!p || --p->references)
        return;
    for (i = 0; i < p->nr_strings; i++)
        free(p->strings[i]);
    free(p->strings);
    if (p->source)
        for (i = 0; i < p->nr_lines; i++)
            free(p->source[i].line.lc.source_text);
    free(p->source);
    free(p->routines.items);
    free(p->routines.params);
    free(p->data);
    free(p->code);
    free(p->ids);
    free(p->consts);
    free(p);
}

PRIVATE void check_routines(const struct bc_program *p) {
    const struct bc_routine_table *table = &p->routines;
    unsigned long i, next_pc = 0, next_param = 0;

    for (i = 0; i < table->nr_params; i++) {
        const struct bc_param *param = &table->params[i];
        if (param->id >= p->nr_ids || param->mode > BC_FUNC_PARAM || param->array > 1 ||
            (param->array && param->mode != BC_VALUE && param->mode != BC_REF))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid parameter");
    }
    for (i = 0; i < table->count; i++) {
        const struct bc_routine *r = &table->items[i];
        if (r->exported > 1 || r->link > BC_DYNAMIC_LINK || r->closed > 1 ||
            r->decl_line > BC_NONE_IDX || r->nr_loops > p->nr_code ||
            r->start != next_pc || r->start >= r->end || r->end > p->nr_code ||
            (!i && (r->kind != BC_MAIN || r->parent != BC_NONE_IDX || r->id != BC_NONE_IDX ||
                    r->param_count || r->closed || r->link || r->exported || r->decl_line)) ||
            (i && (r->parent >= i || r->id >= p->nr_ids ||
                   (r->kind != BC_PROC && r->kind != BC_FUNC && r->kind != BC_MODULE))) ||
            (r->kind == BC_MODULE && (r->param_count || r->link || r->parent)) ||
            r->first_param != (r->param_count ? next_param : BC_NONE_IDX) ||
            r->param_count > table->nr_params - next_param)
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid routine %lu", i);
        next_param += r->param_count;
        next_pc = r->end;
    }
    if (!table->count || next_pc != p->nr_code || next_param != table->nr_params)
        run_error(COMPILE_ERR, "Corrupt bytecode: incomplete routine ranges");
}

PRIVATE void check_ids(const struct bc_program *p) {
    unsigned long i;
    for (i = 0; i < p->nr_ids; i++) {
        const struct bc_iddef *id = &p->ids[i];
        if (id->str_idx >= p->nr_strings)
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid IDS string index");
        const char *name = p->strings[id->str_idx];
        size_t len = strlen(name);
        if (!len || len >= MAX_IDLEN || !strchr("abcdefghijklmnopqrstuvwxyz_'", name[0]))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid identifier");
        unsigned int type = name[len - 1] == '#' ? 1 : name[len - 1] == '$' ? 3 : 2;
        if (strspn(name, "abcdefghijklmnopqrstuvwxyz_'0123456789") != len - (type != 2)
            || id->declared_type != type || id->flags != (type == 1 ? 1 : type == 3 ? 2 : 0))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid IDS metadata");
    }
}

PRIVATE void resolve_constants(struct bc_program *p) {
    unsigned long i;
    for (i = 0; i < p->nr_consts; i++) {
        struct bc_const *value = &p->consts[i];
        char *end, *text;
        if (value->str_idx >= p->nr_strings)
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid CONST string index");
        text = p->strings[value->str_idx];
        value->dim_only = 0;
        errno = 0;
        if (value->kind == BC_CONST_INT) {
            value->ival = strtol(text, &end, 10);
            if (errno == ERANGE && !strcmp(text, BC_DEFAULT_STRLEN)) {
                /* On Windows both x86 and x64 have 32-bit longs. The verifier
                 * must reject ordinary numeric uses of this wider value. */
                value->ival = DEFAULT_STRLEN;
                value->dim_only = 1;
            } else if (errno || *end || end == text)
                run_error(COMPILE_ERR, "Corrupt bytecode: invalid integer constant");
        } else if (value->kind == BC_CONST_FLOAT) {
            value->fval = strtod(text, &end);
            if (*end || end == text || !isfinite(value->fval))
                run_error(COMPILE_ERR, "Corrupt bytecode: invalid float constant");
        } else if (value->kind != BC_CONST_STRING)
            run_error(COMPILE_ERR, "Corrupt bytecode: unknown constant kind");
    }
}

PRIVATE void resolve_source(struct bc_program *p) {
    unsigned long i;
    for (i = 0; i < p->nr_code; i++) {
        const struct bc_instr *op = &p->code[i];
        if (op->op0 > BC_NONE_IDX || op->op1 > BC_NONE_IDX || op->op2 > BC_NONE_IDX)
            run_error(COMPILE_ERR, "Bytecode instruction operand out of range");
        if (op->opcode != BC_OP_LINE)
            continue;
        if (op->source_idx >= p->nr_lines || op->op0 > LONG_MAX)
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid LINE record");
        struct bc_source *src = &p->source[op->source_idx];
        if (src->line.ld && src->ld.lineno != (long)op->op0)
            run_error(COMPILE_ERR, "Corrupt bytecode: inconsistent LINE record");
        src->ld.lineno = (long)op->op0;
        src->line.ld = &src->ld;
        src->line.cmd = BC_SOURCE_LINE;
    }
}

/* Annotate only straight-line pairs after full verification. Entering at
 * the second PC still executes that instruction with its ordinary inputs. */
PRIVATE void prepare_pairs(struct bc_program *p) {
    unsigned long pc;
    for (pc = 0; pc < p->nr_code; pc++) {
        struct bc_instr *op = &p->code[pc];
        const struct bc_instr *next = op + 1;
        op->pair = BC_SINGLE;
        if (pc + 1 == p->nr_code)
            break;
        if (op->opcode == BC_OP_PUSH_CONST) {
            const struct bc_const *c = &p->consts[op->op0];
            if (c->kind == BC_CONST_INT && next->opcode == BC_OP_ADD)
                op->pair = BC_ADD_INT;
            else if (c->kind == BC_CONST_STRING && next->opcode == BC_OP_UNARY_FUNC &&
                     next->op0 == _ORD) {
                op->folded = val_ord(p->strings[c->str_idx]);
                op->pair = BC_LITERAL_ORD;
            }
        } else if (op->opcode == BC_OP_TARGET && !op->op1 &&
                   next->opcode == BC_OP_STORE && op->op0 == next->op0)
            op->pair = BC_STORE_VAR;
    }
}

/* Keep incomplete or rejected programs out of the identifier interner.
 * After publication only reference counts may change. */
PUBLIC void bc_finish_program(struct bc_program *p, int direct_func) {
    unsigned long i;
    check_ids(p);
    resolve_constants(p);
    check_routines(p);
    resolve_source(p);
    for (i = 0; i < p->nr_data; i++)
        if (p->data[i].entry >= p->routines.items[0].end || p->data[i].line > BC_NONE_IDX)
            run_error(COMPILE_ERR, "Invalid DATA entry");
    bc_verify(p, direct_func);
    prepare_pairs(p);
    for (i = 0; i < p->nr_ids; i++)
        if (!p->ids[i].id)
            p->ids[i].id = id_search(p->strings[p->ids[i].str_idx]);

    /* Derive storage from the verified signature for both source and
     * saved programs. Ordinary symbols still control visibility. */
    for (i = 1; i < p->routines.count; i++) {
        struct bc_routine *r = &p->routines.items[i];
        unsigned long j;
        for (j = 0; j < r->param_count; j++) {
            struct bc_param *param = &p->routines.params[r->first_param + j];
            if (param->mode == BC_VALUE && !param->array && p->ids[param->id].id->type != V_STRING)
                param->slot = ++r->nr_slots;
        }
    }
}

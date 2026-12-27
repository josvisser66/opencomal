/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Decode OCB1 for both execution and disassembly. Release all unit-owned data here. */

#include "pdcglob.h"
#include "pdcimage.h"
#include "pdcexec.h"
#include "pdcid.h"
#include "pdcsym.h"
#include "pdcmisc.h"

#include <limits.h>
#include <errno.h>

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

/* Validate the header and section directory once for both CRUN and CLIST.
 * Keep only the decoded metadata. No section borrows the image buffer. */
PRIVATE void bc_read_directory(struct bc_directory *dir, const unsigned char *data,
                               unsigned long total) {
    unsigned long table = 0, i;

    if (!bc_can_read(total, 0, BC_HEADER_SIZE))
        run_error(COMPILE_ERR, "Corrupt bytecode: truncated header");
    if (memcmp(data, "OCB1", 4) != 0)
        run_error(COMPILE_ERR, "Corrupt bytecode: bad magic");
    if (!bc_read_u16(data, total, 4, &dir->major)
        || !bc_read_u16(data, total, 6, &dir->minor)
        || !bc_read_u32(data, total, 8, &dir->flags)
        || !bc_read_u32(data, total, 12, &dir->header_size)
        || !bc_read_u32(data, total, 16, &dir->count)
        || !bc_read_u32(data, total, 20, &table)
        || !bc_read_u32(data, total, 24, &dir->entry_routine)
        || !bc_read_u32(data, total, 28, &dir->entry_pc))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid header fields");
    if (dir->major != BC_MAJOR || dir->minor != BC_MINOR)
        run_error(COMPILE_ERR, "Unsupported OCB1 version %u.%u", dir->major, dir->minor);
    if (dir->header_size < BC_HEADER_SIZE || dir->header_size > total)
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid header size");
    if (table > total)
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid section table offset");
    if (dir->count > (total - table) / BC_SECTION_SIZE)
        run_error(COMPILE_ERR, "Corrupt bytecode: section table out of bounds");

    dir->sections = calloc(dir->count, sizeof(*dir->sections));
    if (dir->count && !dir->sections)
        run_error(COMPILE_ERR, "Out of memory loading section table");
    for (i = 0; i < dir->count; i++, table += BC_SECTION_SIZE) {
        struct bc_section_info *sec = &dir->sections[i];
        if (!bc_read_u32(data, total, table, &sec->kind)
            || !bc_read_u32(data, total, table + 4, &sec->flags)
            || !bc_read_u64_u32(data, total, table + 8, &sec->offset)
            || !bc_read_u64_u32(data, total, table + 16, &sec->size)
            || !bc_read_u32(data, total, table + 24, &sec->align))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid section table entry");
        if (!bc_can_read(total, sec->offset, sec->size))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid section bounds");
    }
}

PRIVATE void bc_find_section(const struct bc_directory *dir, unsigned long kind,
                             unsigned long *offset, unsigned long *size) {
    unsigned long i;

    for (i = 0; i < dir->count; i++) {
        const struct bc_section_info *sec = &dir->sections[i];
        if (sec->kind == kind) {
            *offset = sec->offset;
            *size = sec->size;
            return;
        }
    }
    run_error(COMPILE_ERR, "Corrupt bytecode: missing section %lu", kind);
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
                              struct bc_unit *unit) {
    unsigned long nr_ids = unit->nr_ids, nr_instr = unit->nr_instr;
    struct bc_routine_table *table = &unit->routines;
    unsigned long off, size, pos, i, next_pc = 0;
    unsigned int flags;

    bc_find_section(&unit->directory, BC_SEC_PARAMS, &off, &size);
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

    bc_find_section(&unit->directory, BC_SEC_ROUTINES, &off, &size);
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
            || !bc_read_u32(data, total, pos + 36, &r->nr_loops)
            || !bc_read_u32(data, total, pos + 40, &r->decl_line)
            || (i ? r->parent >= i : r->parent != BC_NONE_IDX)
            || r->nr_loops > nr_instr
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

PRIVATE void bc_free_string_table(char **strings, unsigned long n) {
    unsigned long i;

    if (!strings)
        return;

    for (i = 0; i < n; i++)
        if (strings[i])
            free(strings[i]);

    free(strings);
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

PUBLIC void bc_free_unit(struct bc_unit *unit) {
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
    free(unit->directory.sections);
    free(unit->source);
    free(unit->routines.items);
    free(unit->routines.params);
    free(unit->data);
    free(unit->code);
    free(unit->ids);
    free(unit->consts);
    bc_free_string_table(unit->strings, unit->nr_strings);
}

PUBLIC void bc_decode_unit(struct bc_unit *unit, const unsigned char *data,
                            unsigned long total) {
    unsigned long off, size, i, n = 0;
    bc_read_directory(&unit->directory, data, total);
    bc_find_section(&unit->directory, BC_SEC_CODE, &off, &size);
    bc_load_code(data, total, off, size, &unit->code, &unit->nr_instr);
    bc_find_section(&unit->directory, BC_SEC_STRINGS, &off, &size);
    bc_load_strings(data, total, off, size, &unit->strings, &unit->nr_strings);
    bc_find_section(&unit->directory, BC_SEC_IDS, &off, &size);
    bc_load_ids(data, total, off, size, unit->strings, unit->nr_strings,
                &unit->ids, &unit->nr_ids);
    bc_find_section(&unit->directory, BC_SEC_CONST, &off, &size);
    bc_load_consts(data, total, off, size, unit->strings, unit->nr_strings,
                   &unit->consts, &unit->nr_consts);
    bc_load_routines(data, total, unit);
    bc_find_section(&unit->directory, BC_SEC_SRCLINES, &off, &size);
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
    bc_find_section(&unit->directory, BC_SEC_DATA, &off, &size);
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

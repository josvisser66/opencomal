/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Decode the OCB1 wire format into a private program candidate. */

#include "pdcglob.h"
#include "pdcimage.h"
#include "pdcexec.h"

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

/* No program table borrows the image buffer. */
PRIVATE void bc_read_directory(struct bc_directory *dir, const unsigned char *data,
                               unsigned long total) {
    static const unsigned long kinds[BC_SECTION_COUNT] = {
        BC_SEC_STRINGS, BC_SEC_IDS, BC_SEC_CONST, BC_SEC_PARAMS, BC_SEC_ROUTINES,
        BC_SEC_CODE, BC_SEC_DATA, BC_SEC_LINEMAP, BC_SEC_SRCLINES
    };
    unsigned long table = 0, i, cursor;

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
    if (dir->header_size != BC_HEADER_SIZE || table != BC_HEADER_SIZE ||
        dir->count != sizeof(kinds) / sizeof(kinds[0]) ||
        dir->count > (total - table) / BC_SECTION_SIZE || dir->flags ||
        dir->entry_routine || dir->entry_pc || memcmp(data + 32, (unsigned char[16]){0}, 16))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid header or directory");
    cursor = table + dir->count * BC_SECTION_SIZE;
    for (i = 0; i < dir->count; i++, table += BC_SECTION_SIZE) {
        struct bc_section_info *sec = &dir->sections[i];
        if (!bc_read_u32(data, total, table, &sec->kind)
            || !bc_read_u32(data, total, table + 4, &sec->flags)
            || !bc_read_u64_u32(data, total, table + 8, &sec->offset)
            || !bc_read_u64_u32(data, total, table + 16, &sec->size)
            || !bc_read_u32(data, total, table + 24, &sec->align))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid section table entry");
        if (sec->kind != kinds[i] || sec->flags || sec->align != 4 ||
            memcmp(data + table + 28, (unsigned char[4]){0}, 4) ||
            sec->offset < cursor || sec->offset - cursor > 3 || sec->offset % 4 ||
            sec->size < 4 || !bc_can_read(total, sec->offset, sec->size))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid section %lu", i);
        while (cursor < sec->offset)
            if (data[cursor++] != 0)
                run_error(COMPILE_ERR, "Corrupt bytecode: invalid section padding");
        cursor = sec->offset + sec->size;
    }
    if (cursor != total)
        run_error(COMPILE_ERR, "Corrupt bytecode: trailing bytes");
}

/* Check the number of complete records before allocating any tables. */
PRIVATE int bc_records(unsigned long size, unsigned long count, unsigned long width) {
    return size >= 4 && (size - 4) % width == 0 && (size - 4) / width == count;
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

    if (code_size < 4)
        run_error(COMPILE_ERR, "Corrupt bytecode: CODE section too short");

    if (!bc_read_u32(data, total, code_offset, &count))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid CODE section");

    if (!bc_records(code_size, count, BC_INSTR_SIZE))
        run_error(COMPILE_ERR,
                  "Corrupt bytecode: invalid CODE instruction count");

    return count;
}

PRIVATE void bc_load_routines(const unsigned char *data, unsigned long total,
                              struct bc_program *program, const struct bc_directory *dir) {
    struct bc_routine_table *table = &program->routines;
    unsigned long off, size, pos, i;

    bc_find_section(dir, BC_SEC_PARAMS, &off, &size);
    if (size < 4 || !bc_read_u32(data, total, off, &table->nr_params)
        || !bc_records(size, table->nr_params, 8))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid PARAMS count");
    table->params = calloc(table->nr_params ? table->nr_params : 1, sizeof(*table->params));
    if (!table->params)
        run_error(COMPILE_ERR, "Out of memory loading parameters");
    for (i = 0; i < table->nr_params; i++) {
        struct bc_param *p = &table->params[i];
        pos = off + 4 + i * 8;
        if (!bc_read_u32(data, total, pos, &p->id)
            || !bc_read_u16(data, total, pos + 4, &p->mode)
            || !bc_read_u16(data, total, pos + 6, &p->array))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid parameter");
    }

    bc_find_section(dir, BC_SEC_ROUTINES, &off, &size);
    if (size < 4 || !bc_read_u32(data, total, off, &table->count)
        || !table->count || !bc_records(size, table->count, BC_ROUTINE_SIZE))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid ROUTINES count");
    table->items = calloc(table->count, sizeof(*table->items));
    if (!table->items)
        run_error(COMPILE_ERR, "Out of memory loading routines");

    pos = off + 4;
    for (i = 0; i < table->count; i++, pos += BC_ROUTINE_SIZE) {
        struct bc_routine *r = &table->items[i];
        r->kind = data[pos + 4];
        if (!bc_read_u32(data, total, pos, &r->id)
            || !bc_read_u16(data, total, pos + 6, &r->closed)
            || !bc_read_u32(data, total, pos + 8, &r->parent)
            || !bc_read_u32(data, total, pos + 12, &r->first_param)
            || !bc_read_u32(data, total, pos + 16, &r->param_count)
            || !bc_read_u32(data, total, pos + 20, &r->start)
            || !bc_read_u32(data, total, pos + 24, &r->end)
            || !bc_read_u32(data, total, pos + 28, &r->exported)
            || !bc_read_u32(data, total, pos + 32, &r->link)
            || !bc_read_u32(data, total, pos + 36, &r->nr_loops)
            || !bc_read_u32(data, total, pos + 40, &r->decl_line)
            || (r->kind == BC_FUNC && r->id >= program->nr_ids)
            || data[pos + 5] != (r->kind == BC_FUNC ? program->ids[r->id].declared_type : 0))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid routine %lu", i);
    }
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

    *out = code;
    *out_count = count;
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

        if (code[i].opcode == BC_OP_OPEN || code[i].opcode == BC_OP_SYS_FILE)
            code[i].op0 = bc_read_sym(code[i].op0);
        if (code[i].opcode == BC_OP_DIM)
            code[i].op2 = bc_read_sym(code[i].op2);
        pos += BC_INSTR_SIZE;
    }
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

    if (count > (size - 4) / 4)
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid STRINGS count");
    table = (char **) calloc(count ? count : 1, sizeof(char *));

    if (!table)
        run_error(COMPILE_ERR, "Out of memory while loading bytecode strings");

    *out = table;
    *out_count = count;
    pos = offset + 4;

    for (i = 0; i < count; i++) {
        if (!bc_read_u32(data, offset + size, pos, &len))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid STRINGS entry");

        pos += 4;

        if (!bc_can_read(offset + size, pos, len) || memchr(data + pos, 0, len))
            run_error(COMPILE_ERR, "Corrupt bytecode: truncated string payload");

        table[i] = (char *) malloc(len + 1);

        if (!table[i])
            run_error(COMPILE_ERR, "Out of memory while loading bytecode strings");

        memcpy(table[i], data + pos, len);
        table[i][len] = '\0';
        pos += len;
    }

    if (pos != offset + size)
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid STRINGS size");
}

PRIVATE void bc_load_ids(const unsigned char *data, unsigned long total,
                         unsigned long offset, unsigned long size,
                         struct bc_iddef **out, unsigned long *out_count) {
    unsigned long count;
    unsigned long i;
    unsigned long pos;
    unsigned long str_idx;
    struct bc_iddef *ids;

    if (size < 4)
        run_error(COMPILE_ERR, "Corrupt bytecode: IDS section too short");

    if (!bc_read_u32(data, total, offset, &count))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid IDS section");

    if (!bc_records(size, count, 8))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid IDS count");
    ids = (struct bc_iddef *) calloc(count ? count : 1, sizeof(struct bc_iddef));

    if (!ids)
        run_error(COMPILE_ERR, "Out of memory while loading bytecode ids");

    *out = ids;
    *out_count = count;
    pos = offset + 4;

    for (i = 0; i < count; i++) {
        if (!bc_can_read(total, pos, 8))
            run_error(COMPILE_ERR, "Corrupt bytecode: IDS entry out of bounds");

        if (!bc_read_u32(data, total, pos, &str_idx))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid IDS entry");

        if (data[pos + 6] || data[pos + 7])
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid IDS metadata");
        ids[i].str_idx = str_idx;
        ids[i].declared_type = data[pos + 4];
        ids[i].flags = data[pos + 5];
        pos += 8;
    }
}

PRIVATE void bc_load_consts(const unsigned char *data, unsigned long total,
                            unsigned long offset, unsigned long size,
                            struct bc_const **out,
                            unsigned long *out_count) {
    unsigned long count;
    unsigned long i;
    unsigned long pos;
    unsigned long str_idx;
    struct bc_const *consts;

    if (size < 4)
        run_error(COMPILE_ERR, "Corrupt bytecode: CONST section too short");

    if (!bc_read_u32(data, total, offset, &count))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid CONST section");

    if (!bc_records(size, count, 8))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid CONST count");
    consts = (struct bc_const *) calloc(count ? count : 1,
                                           sizeof(struct bc_const));

    if (!consts)
        run_error(COMPILE_ERR, "Out of memory while loading bytecode consts");

    *out = consts;
    *out_count = count;
    pos = offset + 4;

    for (i = 0; i < count; i++) {
        if (!bc_can_read(total, pos, 8))
            run_error(COMPILE_ERR, "Corrupt bytecode: CONST entry out of bounds");

        consts[i].kind = data[pos];

        if (!bc_read_u32(data, total, pos + 4, &str_idx))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid CONST entry");

        if (data[pos + 1] || data[pos + 2] || data[pos + 3])
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid CONST flags");
        consts[i].str_idx = str_idx;
        pos += 8;
    }
}

PRIVATE void bc_load_sources(struct bc_program *program, const unsigned char *data,
                             unsigned long total, const struct bc_directory *dir) {
    unsigned long off, size, count, i, index, pos, pc, line, cmd, str;
    unsigned long last_line = 0, last_str = BC_NONE_IDX;
    bc_find_section(dir, BC_SEC_SRCLINES, &off, &size);
    if (!bc_read_u32(data, total, off, &count) || !bc_records(size, count, 4))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid source map");
    program->nr_lines = count;
    program->source = calloc(count ? count : 1, sizeof(*program->source));
    if (!program->source)
        run_error(COMPILE_ERR, "Out of memory loading source map");
    for (i = 0; i < count; i++)
        if (!bc_read_u32(data, total, off + 4 + i * 4, &program->source[i].src_str_idx))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid source text");

    bc_find_section(dir, BC_SEC_LINEMAP, &off, &size);
    if (!bc_read_u32(data, total, off, &index) || !bc_records(size, index, 16))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid LINEMAP");
    pos = off + 4;
    for (i = 0; i < program->nr_code; i++) {
        struct bc_instr *op = &program->code[i];
        if (op->opcode == BC_OP_LINE) {
            last_line = op->op0;
            last_str = op->op1;
        } else if (op->opcode != BC_OP_HALT)
            continue;
        if (pos == off + size || !bc_read_u32(data, total, pos, &pc) || pc != i
            || !bc_read_u32(data, total, pos + 4, &line) || line != last_line
            || !bc_read_u32(data, total, pos + 8, &cmd)
            || !bc_read_u32(data, total, pos + 12, &str) || str != last_str)
            run_error(COMPILE_ERR, "Corrupt bytecode: inconsistent LINEMAP");
        op->line_cmd = bc_read_sym(cmd);
        if (op->line_cmd != endSYM && op->opcode == BC_OP_HALT)
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid HALT record");
        pos += 16;
    }
    if (pos != off + size)
        run_error(COMPILE_ERR, "Corrupt bytecode: extra LINEMAP entries");
}

PRIVATE void bc_decode_tables(struct bc_program *program, const unsigned char *data,
                            unsigned long total) {
    unsigned long off, size, i;
    struct bc_directory dir;
    bc_read_directory(&dir, data, total);
    bc_find_section(&dir, BC_SEC_CODE, &off, &size);
    bc_load_code(data, total, off, size, &program->code, &program->nr_code);
    bc_find_section(&dir, BC_SEC_STRINGS, &off, &size);
    bc_load_strings(data, total, off, size, &program->strings, &program->nr_strings);
    bc_find_section(&dir, BC_SEC_IDS, &off, &size);
    bc_load_ids(data, total, off, size,
                &program->ids, &program->nr_ids);
    bc_find_section(&dir, BC_SEC_CONST, &off, &size);
    bc_load_consts(data, total, off, size,
                   &program->consts, &program->nr_consts);
    bc_load_routines(data, total, program, &dir);
    bc_load_sources(program, data, total, &dir);
    bc_find_section(&dir, BC_SEC_DATA, &off, &size);
    if (size < 4 || !bc_read_u32(data, total, off, &program->nr_data)
        || !bc_records(size, program->nr_data, 8))
        run_error(COMPILE_ERR, "Invalid DATA section");
    if (!program->nr_data)
        return;
    program->data = calloc(program->nr_data, sizeof(*program->data));
    if (!program->data)
        run_error(COMPILE_ERR, "Out of memory loading DATA");
    off += 4;
    for (i = 0; i < program->nr_data; i++, off += 8) {
        if (!bc_read_u32(data, total, off, &program->data[i].line)
            || !bc_read_u32(data, total, off + 4, &program->data[i].entry))
            run_error(COMPILE_ERR, "Invalid DATA entry");
    }
}

PUBLIC struct bc_program *bc_decode(unsigned char *data, unsigned long total) {
    struct bc_program *volatile program = NULL;
    jmp_buf saved;
    memcpy(saved, ERRBUF, sizeof(saved));
    if (setjmp(ERRBUF)) {
        memcpy(ERRBUF, saved, sizeof(saved));
        bc_release_program(program);
        free(data);
        longjmp(ERRBUF, ERR_FATAL);
    }
    program = bc_new_program();
    bc_decode_tables(program, data, total);
    bc_finish_program(program, 0);
    free(data);
    memcpy(ERRBUF, saved, sizeof(saved));
    return program;
}

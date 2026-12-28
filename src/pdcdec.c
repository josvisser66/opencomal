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
    static const unsigned long kinds[BC_LEGACY_SECTIONS] = {
        BC_SEC_STRINGS, BC_SEC_IDS, BC_SEC_CONST, BC_SEC_PARAMS, BC_SEC_ROUTINES,
        BC_SEC_CODE, BC_SEC_DATA, BC_SEC_LINEMAP, BC_SEC_SRCLINES
    };
    unsigned long table = 0, i, cursor, expected;
    int legacy;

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
    legacy = dir->minor == BC_LEGACY_MINOR;
    if (dir->major != BC_MAJOR || (!legacy && dir->minor != BC_MINOR))
        run_error(COMPILE_ERR, "Unsupported OCB1 version %u.%u", dir->major, dir->minor);
    expected = legacy ? BC_LEGACY_SECTIONS : BC_SECTION_COUNT + !!(dir->flags & BC_HAS_DEBUG);
    if (dir->header_size != BC_HEADER_SIZE || table != BC_HEADER_SIZE ||
        dir->count != expected || (legacy ? dir->flags != 0 : dir->flags & ~BC_HAS_DEBUG) ||
        dir->count > (total - table) / BC_SECTION_SIZE ||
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
        unsigned long kind = !legacy && i == BC_SECTION_COUNT ? BC_SEC_DEBUG : kinds[i];
        if (sec->kind != kind || sec->flags || sec->align != 4 ||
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

/* Reject truncated, overlong and overflowing values before shifting.
 * The fifth byte can supply only bits 28 through 31. */
PRIVATE unsigned long bc_read_varint(const unsigned char *data, unsigned long end,
                                      unsigned long *pos) {
    unsigned long value = 0;
    unsigned int shift;
    for (shift = 0; shift <= 28; shift += 7) {
        if (*pos >= end)
            run_error(COMPILE_ERR, "Corrupt bytecode: truncated varint");
        unsigned int byte = data[(*pos)++];
        if ((shift == 28 && byte > 15) || (shift && !byte))
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid varint");
        value |= (unsigned long) (byte & 0x7f) << shift;
        if (!(byte & 0x80))
            return value;
    }
    run_error(COMPILE_ERR, "Corrupt bytecode: invalid varint");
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
                          struct bc_program *p, const struct bc_directory *dir) {
    unsigned long off, size, count, pos, end, i;
    int legacy = dir->minor == BC_LEGACY_MINOR;
    bc_find_section(dir, BC_SEC_CODE, &off, &size);
    if (!bc_read_u32(data, total, off, &count) || !count ||
        (legacy ? !bc_records(size, count, BC_LEGACY_INSTR_SIZE) : count > size - 4))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid CODE instruction count");

    p->code = calloc(count, sizeof(*p->code));
    if (!p->code)
        run_error(COMPILE_ERR, "Out of memory loading bytecode instructions");
    p->nr_code = count;
    pos = off + 4;
    end = off + size;
    for (i = 0; i < count; i++) {
        struct bc_instr *op = &p->code[i];
        if (legacy) {
            op->opcode = data[pos];
            op->arity = data[pos + 1];
            if (!bc_read_u16(data, end, pos + 2, &op->flags) ||
                !bc_read_u32(data, end, pos + 4, &op->op0) ||
                !bc_read_u32(data, end, pos + 8, &op->op1) ||
                !bc_read_u32(data, end, pos + 12, &op->op2))
                run_error(COMPILE_ERR, "Corrupt bytecode: invalid instruction");
            pos += BC_LEGACY_INSTR_SIZE;
            /* Normalize the original 1.7 encoding of TRACE OFF. */
            if (op->opcode == BC_OP_TRACE && !op->arity && !op->op0)
                op->arity = 1;
        } else {
            unsigned long tag = bc_read_varint(data, end, &pos);
            if (tag > 0xffffffUL)
                run_error(COMPILE_ERR, "Corrupt bytecode: invalid instruction tag");
            op->opcode = tag & 0xff;
            op->flags = tag >> 8;
            op->arity = bc_opcode_arity(op->opcode);
            if (op->arity >= 1) op->op0 = bc_read_varint(data, end, &pos);
            if (op->arity >= 2) op->op1 = bc_read_varint(data, end, &pos);
            if (op->arity == 3) op->op2 = bc_read_varint(data, end, &pos);
            if (op->opcode == BC_OP_LINE)
                op->source_idx = p->nr_lines++;
        }
        if (op->opcode == BC_OP_OPEN || op->opcode == BC_OP_SYS_FILE)
            op->op0 = bc_read_sym(op->op0);
        if (op->opcode == BC_OP_DIM)
            op->op2 = bc_read_sym(op->op2);
    }
    if (pos != end)
        run_error(COMPILE_ERR, "Corrupt bytecode: trailing CODE bytes");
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

PRIVATE void bc_alloc_sources(struct bc_program *p) {
    if (!p->nr_lines)
        return;
    p->source = calloc(p->nr_lines, sizeof(*p->source));
    if (!p->source)
        run_error(COMPILE_ERR, "Out of memory loading source map");
}

PRIVATE void bc_set_text(struct bc_source *source, const void *bytes, unsigned long len) {
    if (len >= MAX_LINELEN || memchr(bytes, 0, len))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid source text");
    char *text = malloc(len + 1);
    if (!text)
        run_error(COMPILE_ERR, "Out of memory loading debug text");
    memcpy(text, bytes, len);
    text[len] = 0;
    source->line.lc.source_text = text;
}

PRIVATE void bc_load_debug(struct bc_program *p, const unsigned char *data,
                           unsigned long total, const struct bc_directory *dir) {
    unsigned long off, size, count, pos, i;
    bc_alloc_sources(p);
    if (!(dir->flags & BC_HAS_DEBUG))
        return;
    p->debug_image = 1;
    bc_find_section(dir, BC_SEC_DEBUG, &off, &size);
    if (!bc_read_u32(data, total, off, &count) || count != p->nr_lines)
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid DEBUG count");
    pos = off + 4;
    for (i = 0; i < count; i++) {
        unsigned long len = bc_read_varint(data, off + size, &pos);
        if (!bc_can_read(off + size, pos, len))
            run_error(COMPILE_ERR, "Corrupt bytecode: truncated DEBUG text");
        bc_set_text(&p->source[i], data + pos, len);
        pos += len;
    }
    if (pos != off + size)
        run_error(COMPILE_ERR, "Corrupt bytecode: trailing DEBUG bytes");
}

/* Validate both original 1.7 tables before reducing LINE to its number.
 * Source strings must never leak into an ordinary CSAVE after CLOAD. */
PRIVATE void bc_load_legacy_sources(struct bc_program *p, const unsigned char *data,
                                    unsigned long total, const struct bc_directory *dir) {
    unsigned long off, size, count, i, pos, pc, line, cmd, str, sources;
    unsigned long last_line = 0, last_str = BC_NONE_IDX;
    bc_find_section(dir, BC_SEC_SRCLINES, &sources, &size);
    if (!bc_read_u32(data, total, sources, &p->nr_lines) || !bc_records(size, p->nr_lines, 4))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid source map");
    bc_alloc_sources(p);
    for (i = 0; i < p->nr_lines; i++) {
        if (!bc_read_u32(data, total, sources + 4 + i * 4, &str) || str >= p->nr_strings)
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid source index");
        bc_set_text(&p->source[i], p->strings[str], strlen(p->strings[str]));
    }

    bc_find_section(dir, BC_SEC_LINEMAP, &off, &size);
    if (!bc_read_u32(data, total, off, &count) || !bc_records(size, count, 16))
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid LINEMAP");
    pos = off + 4;
    for (i = 0; i < p->nr_code; i++) {
        struct bc_instr *op = &p->code[i];
        if (op->opcode == BC_OP_LINE) {
            if (op->arity != 3 || op->op2 >= p->nr_lines ||
                !bc_read_u32(data, total, sources + 4 + op->op2 * 4, &str) || str != op->op1)
                run_error(COMPILE_ERR, "Corrupt bytecode: inconsistent LINE record");
            last_line = op->op0;
            last_str = op->op1;
            op->source_idx = op->op2;
            op->arity = 1;
            op->op1 = op->op2 = 0;
        } else if (op->opcode != BC_OP_HALT)
            continue;
        if (pos == off + size || !bc_read_u32(data, total, pos, &pc) || pc != i
            || !bc_read_u32(data, total, pos + 4, &line) || line != last_line
            || !bc_read_u32(data, total, pos + 8, &cmd)
            || !bc_read_u32(data, total, pos + 12, &str) || str != last_str)
            run_error(COMPILE_ERR, "Corrupt bytecode: inconsistent LINEMAP");
        if (bc_read_sym(cmd) != endSYM && op->opcode == BC_OP_HALT)
            run_error(COMPILE_ERR, "Corrupt bytecode: invalid HALT record");
        pos += 16;
    }
    if (pos != off + size)
        run_error(COMPILE_ERR, "Corrupt bytecode: extra LINEMAP entries");
}

/* Legacy images interned source and live strings together. A literal
 * can equal a formatted line, so retain all runtime references. Only
 * perform this pass after the verifier has checked every string index. */
PRIVATE void bc_repack_strings(struct bc_program *p) {
    unsigned long i, n = 0;
    if (!p->nr_strings)
        return;
    unsigned long *map = calloc(p->nr_strings, sizeof(*map));
    if (!map)
        run_error(COMPILE_ERR, "Out of memory converting legacy strings");
    for (i = 0; i < p->nr_ids; i++)
        map[p->ids[i].str_idx] = 1;
    for (i = 0; i < p->nr_consts; i++)
        map[p->consts[i].str_idx] = 1;
    for (i = 0; i < p->nr_code; i++)
        if (p->code[i].opcode == BC_OP_INPUT_BEGIN)
            map[p->code[i].op0] = 1;
    for (i = 0; i < p->nr_strings; i++) {
        if (map[i]) {
            map[i] = n;
            p->strings[n++] = p->strings[i];
        } else
            free(p->strings[i]);
    }
    p->nr_strings = n;
    for (i = 0; i < p->nr_ids; i++)
        p->ids[i].str_idx = map[p->ids[i].str_idx];
    for (i = 0; i < p->nr_consts; i++)
        p->consts[i].str_idx = map[p->consts[i].str_idx];
    for (i = 0; i < p->nr_code; i++)
        if (p->code[i].opcode == BC_OP_INPUT_BEGIN)
            p->code[i].op0 = map[p->code[i].op0];
    free(map);
}

PRIVATE int bc_decode_tables(struct bc_program *program, const unsigned char *data,
                            unsigned long total) {
    unsigned long off, size, i;
    struct bc_directory dir;
    bc_read_directory(&dir, data, total);
    bc_load_code(data, total, program, &dir);
    bc_find_section(&dir, BC_SEC_STRINGS, &off, &size);
    bc_load_strings(data, total, off, size, &program->strings, &program->nr_strings);
    bc_find_section(&dir, BC_SEC_IDS, &off, &size);
    bc_load_ids(data, total, off, size,
                &program->ids, &program->nr_ids);
    bc_find_section(&dir, BC_SEC_CONST, &off, &size);
    bc_load_consts(data, total, off, size,
                   &program->consts, &program->nr_consts);
    bc_load_routines(data, total, program, &dir);
    int legacy = dir.minor == BC_LEGACY_MINOR;
    if (legacy)
        bc_load_legacy_sources(program, data, total, &dir);
    else
        bc_load_debug(program, data, total, &dir);
    bc_find_section(&dir, BC_SEC_DATA, &off, &size);
    if (size < 4 || !bc_read_u32(data, total, off, &program->nr_data)
        || !bc_records(size, program->nr_data, 8))
        run_error(COMPILE_ERR, "Invalid DATA section");
    if (!program->nr_data)
        return legacy;
    program->data = calloc(program->nr_data, sizeof(*program->data));
    if (!program->data)
        run_error(COMPILE_ERR, "Out of memory loading DATA");
    off += 4;
    for (i = 0; i < program->nr_data; i++, off += 8) {
        if (!bc_read_u32(data, total, off, &program->data[i].line)
            || !bc_read_u32(data, total, off + 4, &program->data[i].entry))
            run_error(COMPILE_ERR, "Invalid DATA entry");
    }
    return legacy;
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
    int legacy = bc_decode_tables(program, data, total);
    bc_finish_program(program, 0);
    if (legacy)
        bc_repack_strings(program);
    free(data);
    memcpy(ERRBUF, saved, sizeof(saved));
    return program;
}

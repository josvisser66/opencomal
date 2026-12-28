/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Compute the OCB1 layout for COMPILE and CLIST. Only CSAVE writes bytes. */

#include "pdcglob.h"
#include "pdcimage.h"
#include "pdcexec.h"

#include <limits.h>

PRIVATE void bc_buf_put(struct bc_buf *buf, const void *data, unsigned long n) {
    if (n > buf->cap - buf->size)
        run_error(COMPILE_ERR, "Internal bytecode section overflow");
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

PRIVATE void bc_emit_instruction(struct bc_buf *buf, const struct bc_instr *instr) {
    bc_buf_put_u8(buf, instr->opcode);
    bc_buf_put_u8(buf, instr->arity);
    bc_buf_put_u16(buf, instr->flags);
    bc_buf_put_u32_checked(buf, instr->opcode == BC_OP_OPEN || instr->opcode == BC_OP_SYS_FILE
                                 ? bc_wire_sym(instr->op0) : instr->op0, "instruction operand");
    bc_buf_put_u32_checked(buf, instr->op1, "instruction operand");
    bc_buf_put_u32_checked(buf, instr->opcode == BC_OP_DIM
                                 ? bc_wire_sym(instr->op2) : instr->op2, "instruction operand");
}

PRIVATE void bc_build_strings(struct bc_buf *buf, const struct bc_program *program) {
    unsigned long i;
    unsigned long len;

    bc_buf_put_u32_checked(buf, program->nr_strings, "string count");

    for (i = 0; i < program->nr_strings; i++) {
        len = (unsigned long) strlen(program->strings[i]);
        bc_buf_put_u32_checked(buf, len, "string length");
        bc_buf_put(buf, program->strings[i], len);
    }
}

PRIVATE void bc_build_ids(struct bc_buf *buf, const struct bc_program *program) {
    unsigned long i;

    bc_buf_put_u32_checked(buf, program->nr_ids, "id count");

    for (i = 0; i < program->nr_ids; i++) {
        bc_buf_put_u32_checked(buf, program->ids[i].str_idx, "id string index");
        bc_buf_put_u8(buf, program->ids[i].declared_type);
        bc_buf_put_u8(buf, program->ids[i].flags);
        bc_buf_put_u16(buf, 0);
    }
}

PRIVATE void bc_build_consts(struct bc_buf *buf, const struct bc_program *program) {
    unsigned long i;

    bc_buf_put_u32_checked(buf, program->nr_consts, "const count");

    for (i = 0; i < program->nr_consts; i++) {
        bc_buf_put_u8(buf, program->consts[i].kind);
        bc_buf_put_u8(buf, 0);
        bc_buf_put_u8(buf, 0);
        bc_buf_put_u8(buf, 0);
        bc_buf_put_u32_checked(buf, program->consts[i].str_idx,
                               "const string index");
    }
}

PRIVATE void bc_build_params(struct bc_buf *buf, const struct bc_program *program) {
    const struct bc_routine_table *table = &program->routines;
    unsigned long i;

    bc_buf_put_u32_checked(buf, table->nr_params, "parameter count");
    for (i = 0; i < table->nr_params; i++) {
        bc_buf_put_u32_checked(buf, table->params[i].id, "parameter id");
        bc_buf_put_u16(buf, table->params[i].mode);
        bc_buf_put_u16(buf, table->params[i].array);
    }
}

PRIVATE void bc_build_routines(struct bc_buf *buf, const struct bc_program *program) {
    const struct bc_routine_table *table = &program->routines;
    unsigned long i;

    bc_buf_put_u32_checked(buf, table->count, "routine count");
    for (i = 0; i < table->count; i++) {
        const struct bc_routine *r = &table->items[i];
        bc_buf_put_u32_checked(buf, r->id, "routine id");
        bc_buf_put_u8(buf, r->kind);
        bc_buf_put_u8(buf, r->kind == BC_FUNC ? program->ids[r->id].declared_type : 0);
        bc_buf_put_u16(buf, r->closed);
        bc_buf_put_u32_checked(buf, r->parent, "lexical parent");
        bc_buf_put_u32_checked(buf, r->first_param, "first parameter");
        bc_buf_put_u32_checked(buf, r->param_count, "parameter count");
        bc_buf_put_u32_checked(buf, r->start, "code start");
        bc_buf_put_u32_checked(buf, r->end, "code end");
        bc_buf_put_u32(buf, r->exported);
        bc_buf_put_u32(buf, r->link);
        bc_buf_put_u32_checked(buf, r->nr_loops, "FOR state count");
        bc_buf_put_u32_checked(buf, r->decl_line, "declaration line");
    }
}

PRIVATE void bc_build_code(struct bc_buf *buf, const struct bc_program *program) {
    unsigned long i;

    bc_buf_put_u32_checked(buf, program->nr_code, "instruction count");

    for (i = 0; i < program->nr_code; i++)
        bc_emit_instruction(buf, &program->code[i]);
}

PRIVATE void bc_build_data(struct bc_buf *buf, const struct bc_program *program) {
    unsigned long i;

    bc_buf_put_u32_checked(buf, program->nr_data, "DATA count");
    for (i = 0; i < program->nr_data; i++) {
        bc_buf_put_u32_checked(buf, program->data[i].line, "DATA line");
        bc_buf_put_u32_checked(buf, program->data[i].entry, "DATA entry");
    }
}

PRIVATE void bc_build_linemap(struct bc_buf *buf, const struct bc_program *program) {
    unsigned long i;
    unsigned long count = 0;
    unsigned long cmd = 0;
    unsigned long src_idx = BC_NONE_IDX;
    unsigned long line_no = 0;

    for (i = 0; i < program->nr_code; i++)
        if (program->code[i].opcode == BC_OP_LINE || program->code[i].opcode == BC_OP_HALT)
            count++;

    bc_buf_put_u32_checked(buf, count, "linemap count");

    for (i = 0; i < program->nr_code; i++) {
        if (program->code[i].opcode == BC_OP_LINE) {
            src_idx = program->code[i].op1;
            line_no = program->code[i].op0;
            cmd = program->code[i].line_cmd;
        } else if (program->code[i].opcode == BC_OP_HALT) {
            /* Main's final HALT now precedes the routine bodies. */
            cmd = endSYM;
        } else
            continue;

        bc_buf_put_u32_checked(buf, i, "linemap pc");
        bc_buf_put_u32_checked(buf, line_no, "linemap line");
        bc_buf_put_u32(buf, bc_wire_sym(cmd));
        bc_buf_put_u32_checked(buf, src_idx, "linemap source index");
    }
}

PRIVATE void bc_build_srclines(struct bc_buf *buf, const struct bc_program *program) {
    unsigned long i;

    bc_buf_put_u32_checked(buf, program->nr_lines, "srcline count");

    for (i = 0; i < program->nr_lines; i++)
        bc_buf_put_u32_checked(buf, program->source[i].src_str_idx,
                               "srcline string index");
}

/* Fixed-width sections have a count followed by records. STRINGS
 * additionally carries the text itself. All file offsets fit in 32 bits. */
PRIVATE const struct {
    unsigned long kind, width;
    void (*build)(struct bc_buf *, const struct bc_program *);
} layout[BC_SECTION_COUNT] = {
    {BC_SEC_STRINGS,  4,               bc_build_strings},
    {BC_SEC_IDS,      8,               bc_build_ids},
    {BC_SEC_CONST,    8,               bc_build_consts},
    {BC_SEC_PARAMS,   8,               bc_build_params},
    {BC_SEC_ROUTINES, BC_ROUTINE_SIZE, bc_build_routines},
    {BC_SEC_CODE,     BC_INSTR_SIZE,   bc_build_code},
    {BC_SEC_DATA,     8,               bc_build_data},
    {BC_SEC_LINEMAP,  16,              bc_build_linemap},
    {BC_SEC_SRCLINES, 4,               bc_build_srclines}
};

PUBLIC unsigned long bc_image_layout(const struct bc_program *p, struct bc_directory *dir) {
    unsigned long i, pos = BC_HEADER_SIZE + BC_SECTION_COUNT * BC_SECTION_SIZE;
    unsigned long counts[BC_SECTION_COUNT] = {
        p->nr_strings, p->nr_ids, p->nr_consts, p->routines.nr_params, p->routines.count,
        p->nr_code, p->nr_data, 0, p->nr_lines
    };
    unsigned long text_size = 0, map_count = 0;
    for (i = 0; i < p->nr_strings; i++) {
        size_t len = strlen(p->strings[i]);
        if (len > BC_NONE_IDX - text_size)
            run_error(COMPILE_ERR, "Bytecode string table too large");
        text_size += len;
    }
    for (i = 0; i < p->nr_code; i++)
        if (p->code[i].opcode == BC_OP_LINE || p->code[i].opcode == BC_OP_HALT)
            map_count++;

    *dir = (struct bc_directory){.major = BC_MAJOR, .minor = BC_MINOR,
                                 .header_size = BC_HEADER_SIZE, .count = BC_SECTION_COUNT};
    for (i = 0; i < dir->count; i++) {
        struct bc_section_info *sec = &dir->sections[i];
        unsigned long count = layout[i].kind == BC_SEC_LINEMAP ? map_count : counts[i];
        sec->kind = layout[i].kind;
        sec->align = 4;
        sec->offset = bc_align_up(pos, sec->align);
        if (count > (BC_NONE_IDX - 4) / layout[i].width)
            run_error(COMPILE_ERR, "Bytecode section too large");
        sec->size = 4 + count * layout[i].width;
        if (sec->kind == BC_SEC_STRINGS) {
            if (text_size > BC_NONE_IDX - sec->size)
                run_error(COMPILE_ERR, "Bytecode string table too large");
            sec->size += text_size;
        }
        if (sec->offset > BC_NONE_IDX - sec->size)
            run_error(COMPILE_ERR, "Bytecode image too large");
        pos = sec->offset + sec->size;
    }
    return pos;
}

PRIVATE void bc_write_image(struct bc_buf *image, const struct bc_directory *dir,
                            const struct bc_program *program) {
    unsigned long i;
    bc_buf_put(image, "OCB1", 4);
    bc_buf_put_u16(image, dir->major);
    bc_buf_put_u16(image, dir->minor);
    bc_buf_put_u32(image, dir->flags);
    bc_buf_put_u32(image, dir->header_size);
    bc_buf_put_u32(image, dir->count);
    bc_buf_put_u32(image, BC_HEADER_SIZE);
    bc_buf_put_u32(image, dir->entry_routine);
    bc_buf_put_u32(image, dir->entry_pc);
    image->size = BC_HEADER_SIZE; /* calloc zeroed reserved fields and padding */
    for (i = 0; i < dir->count; i++) {
        const struct bc_section_info *sec = &dir->sections[i];
        bc_buf_put_u32(image, sec->kind);
        bc_buf_put_u32(image, sec->flags);
        bc_buf_put_u64_u32(image, sec->offset);
        bc_buf_put_u64_u32(image, sec->size);
        bc_buf_put_u32(image, sec->align);
        bc_buf_put_u32(image, 0);
    }
    for (i = 0; i < dir->count; i++) {
        const struct bc_section_info *sec = &dir->sections[i];
        image->size = sec->offset;
        layout[i].build(image, program);
        if (image->size != sec->offset + sec->size)
            run_error(COMPILE_ERR, "Internal bytecode section size mismatch");
    }
}

PUBLIC struct bc_buf bc_encode(const struct bc_program *program) {
    struct bc_directory dir;
    unsigned long size = bc_image_layout(program, &dir);
    unsigned char *data = calloc(size, 1);
    struct bc_buf image = {data, 0, size};
    jmp_buf saved;

    if (!data)
        run_error(COMPILE_ERR, "Out of memory saving bytecode");
    memcpy(saved, ERRBUF, sizeof(saved));
    if (setjmp(ERRBUF)) {
        memcpy(ERRBUF, saved, sizeof(saved));
        free(data);
        longjmp(ERRBUF, ERR_FATAL);
    }
    bc_write_image(&image, &dir, program);
    memcpy(ERRBUF, saved, sizeof(saved));
    return image;
}

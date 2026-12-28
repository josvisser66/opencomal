/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Encode the compiler tables as a self-contained OCB1 image. */

#include "pdcglob.h"
#include "pdccomp.h"
#include "pdcexec.h"

#include <limits.h>

struct bc_section {
    unsigned long kind;
    unsigned long flags;
    unsigned long align;
    unsigned long offset;
    struct bc_buf buf;
};

PRIVATE void bc_buf_init(struct bc_buf *buf) {
    buf->data = NULL;
    buf->size = 0;
    buf->cap = 0;
}

PUBLIC void bc_buf_free(struct bc_buf *buf) {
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

PRIVATE void bc_build_strings(struct bc_section *sec, const struct bc_program *program) {
    unsigned long i;
    unsigned long len;

    bc_buf_put_u32_checked(&sec->buf, program->nr_strings, "string count");

    for (i = 0; i < program->nr_strings; i++) {
        len = (unsigned long) strlen(program->strings[i]);
        bc_buf_put_u32_checked(&sec->buf, len, "string length");
        bc_buf_put(&sec->buf, program->strings[i], len);
    }
}

PRIVATE void bc_build_ids(struct bc_section *sec, const struct bc_program *program) {
    unsigned long i;

    bc_buf_put_u32_checked(&sec->buf, program->nr_ids, "id count");

    for (i = 0; i < program->nr_ids; i++) {
        bc_buf_put_u32_checked(&sec->buf, program->ids[i].str_idx, "id string index");
        bc_buf_put_u8(&sec->buf, program->ids[i].declared_type);
        bc_buf_put_u8(&sec->buf, program->ids[i].flags);
        bc_buf_put_u16(&sec->buf, 0);
    }
}

PRIVATE void bc_build_consts(struct bc_section *sec, const struct bc_program *program) {
    unsigned long i;

    bc_buf_put_u32_checked(&sec->buf, program->nr_consts, "const count");

    for (i = 0; i < program->nr_consts; i++) {
        bc_buf_put_u8(&sec->buf, program->consts[i].kind);
        bc_buf_put_u8(&sec->buf, 0);
        bc_buf_put_u8(&sec->buf, 0);
        bc_buf_put_u8(&sec->buf, 0);
        bc_buf_put_u32_checked(&sec->buf, program->consts[i].str_idx,
                               "const string index");
    }
}

PRIVATE void bc_build_params(struct bc_section *params, const struct bc_program *program) {
    const struct bc_routine_table *table = &program->routines;
    unsigned long i;

    bc_buf_put_u32_checked(&params->buf, table->nr_params, "parameter count");
    for (i = 0; i < table->nr_params; i++) {
        bc_buf_put_u32_checked(&params->buf, table->params[i].id, "parameter id");
        bc_buf_put_u16(&params->buf, table->params[i].mode);
        bc_buf_put_u16(&params->buf, table->params[i].array);
    }
}

PRIVATE void bc_build_routines(struct bc_section *routines, const struct bc_program *program) {
    const struct bc_routine_table *table = &program->routines;
    struct bc_buf *buf = &routines->buf;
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

PRIVATE void bc_build_code(struct bc_section *sec, const struct bc_program *program) {
    unsigned long i;

    bc_buf_put_u32_checked(&sec->buf, program->nr_code, "instruction count");

    for (i = 0; i < program->nr_code; i++)
        bc_emit_instruction(&sec->buf, &program->code[i]);
}

PRIVATE void bc_build_data(struct bc_section *sec, const struct bc_program *program) {
    unsigned long i;

    bc_buf_put_u32_checked(&sec->buf, program->nr_data, "DATA count");
    for (i = 0; i < program->nr_data; i++) {
        bc_buf_put_u32_checked(&sec->buf, program->data[i].line, "DATA line");
        bc_buf_put_u32_checked(&sec->buf, program->data[i].entry, "DATA entry");
    }
}

PRIVATE void bc_build_linemap(struct bc_section *sec, const struct bc_program *program) {
    unsigned long i;
    unsigned long count = 0;
    unsigned long cmd = 0;
    unsigned long src_idx = BC_NONE_IDX;
    unsigned long line_no = 0;

    for (i = 0; i < program->nr_code; i++)
        if (program->code[i].opcode == BC_OP_LINE)
            count++;

    bc_buf_put_u32_checked(&sec->buf, count + 1, "linemap count");

    for (i = 0; i < program->nr_code; i++) {
        if (program->code[i].opcode == BC_OP_LINE) {
            src_idx = program->code[i].op1;
            line_no = program->code[i].op0;
            cmd = program->lines[program->code[i].op2].cmd;
        } else if (program->code[i].opcode == BC_OP_HALT) {
            /* Main's final HALT now precedes the routine bodies. */
            cmd = endSYM;
        } else
            continue;

        bc_buf_put_u32_checked(&sec->buf, i, "linemap pc");
        bc_buf_put_u32_checked(&sec->buf, line_no, "linemap line");
        bc_buf_put_u32(&sec->buf, bc_wire_sym(cmd));
        bc_buf_put_u32_checked(&sec->buf, src_idx, "linemap source index");
    }
}

PRIVATE void bc_build_srclines(struct bc_section *sec, const struct bc_program *program) {
    unsigned long i;

    bc_buf_put_u32_checked(&sec->buf, program->nr_lines, "srcline count");

    for (i = 0; i < program->nr_lines; i++)
        bc_buf_put_u32_checked(&sec->buf, program->lines[i].src_str_idx,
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

    section_table_offset = BC_HEADER_SIZE;
    pos = section_table_offset + nr_secs * BC_SECTION_SIZE;

    for (i = 0; i < nr_secs; i++) {
        pos = bc_align_up(pos, secs[i].align);
        secs[i].offset = pos;

        if (secs[i].buf.size > ULONG_MAX - pos)
            run_error(COMPILE_ERR, "Bytecode image too large");

        pos += secs[i].buf.size;
    }

    bc_buf_init(image);
    bc_buf_put(image, "OCB1", 4);
    bc_buf_put_u16(image, BC_MAJOR);  /* major */
    bc_buf_put_u16(image, BC_MINOR);  /* minor */
    bc_buf_put_u32(image, 0);  /* flags */
    bc_buf_put_u32(image, BC_HEADER_SIZE);  /* header_size */
    bc_buf_put_u32_checked(image, nr_secs, "section count");
    bc_buf_put_u32(image, section_table_offset);
    bc_buf_put_u32_checked(image, entry_routine, "entry routine");
    bc_buf_put_u32_checked(image, entry_pc, "entry pc");
    bc_buf_put_u32(image, 0);  /* crc32 */
    bc_buf_put_u32(image, 0);  /* reserved */
    bc_buf_put_u32(image, 0);  /* reserved */
    bc_buf_put_u32(image, 0);  /* reserved */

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

    cursor = section_table_offset + nr_secs * BC_SECTION_SIZE;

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

PUBLIC struct bc_buf bc_encode(const struct bc_program *program) {
    /* Directory order and payload order are identical. */
    static const struct {
        unsigned long kind;
        void (*build)(struct bc_section *, const struct bc_program *);
    } layout[] = {
        {BC_SEC_STRINGS,  bc_build_strings},
        {BC_SEC_IDS,      bc_build_ids},
        {BC_SEC_CONST,    bc_build_consts},
        {BC_SEC_PARAMS,   bc_build_params},
        {BC_SEC_ROUTINES, bc_build_routines},
        {BC_SEC_CODE,     bc_build_code},
        {BC_SEC_DATA,     bc_build_data},
        {BC_SEC_LINEMAP,  bc_build_linemap},
        {BC_SEC_SRCLINES, bc_build_srclines}
    };
    enum { nr_secs = sizeof(layout) / sizeof(layout[0]) };
    struct bc_section secs[nr_secs];
    struct bc_buf image;
    unsigned long i;

    for (i = 0; i < nr_secs; i++) {
        bc_section_init(&secs[i], layout[i].kind);
        layout[i].build(&secs[i], program);
    }
    bc_build_image(&image, secs, nr_secs, 0, 0);
    for (i = 0; i < nr_secs; i++)
        bc_section_free(&secs[i]);

    return image;
}

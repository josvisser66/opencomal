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
    if (buf->data)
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

/* Canonical unsigned LEB128, bounded to the same 32-bit domain as 1.7. */
PRIVATE void bc_put_varint(struct bc_buf *buf, unsigned long value) {
    bc_u32_checked(value, "compact operand");
    do {
        unsigned int byte = value & 0x7f;
        value >>= 7;
        bc_buf_put_u8(buf, byte | (value ? 0x80 : 0));
    } while (value);
}

/* A tag combines the opcode (low byte) and flags. Arity follows from
 * the opcode. Branch targets remain instruction numbers, never offsets. */
PRIVATE void bc_emit_instruction(struct bc_buf *buf, const struct bc_instr *op) {
    bc_put_varint(buf, op->opcode | ((unsigned long) op->flags << 8));
    if (op->arity >= 1)
        bc_put_varint(buf, op->opcode == BC_OP_OPEN || op->opcode == BC_OP_SYS_FILE
                           ? bc_wire_sym(op->op0) : op->op0);
    if (op->arity >= 2)
        bc_put_varint(buf, op->op1);
    if (op->arity == 3)
        bc_put_varint(buf, op->opcode == BC_OP_DIM ? bc_wire_sym(op->op2) : op->op2);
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

/* LINE already supplies the location. Debug text follows LINE order
 * without a second PC table or any indices in the runtime string pool. */
PRIVATE void bc_build_debug(struct bc_buf *buf, const struct bc_program *p) {
    unsigned long i, count = 0;
    for (i = 0; i < p->nr_code; i++)
        count += p->code[i].opcode == BC_OP_LINE;
    bc_buf_put_u32_checked(buf, count, "debug line count");
    for (i = 0; i < p->nr_code; i++) {
        const struct bc_instr *op = &p->code[i];
        if (op->opcode == BC_OP_LINE) {
            const char *text = p->source[op->source_idx].line.lc.source_text;
            if (!text)
                run_error(CMD_ERR, "No source text available for CSAVE DEBUG");
            size_t len = strlen(text);
            bc_put_varint(buf, len);
            bc_buf_put(buf, text, len);
        }
    }
}

PRIVATE const struct {
    unsigned long kind;
    void (*build)(struct bc_buf *, const struct bc_program *);
} layout[] = {
    {BC_SEC_STRINGS,  bc_build_strings},
    {BC_SEC_IDS,      bc_build_ids},
    {BC_SEC_CONST,    bc_build_consts},
    {BC_SEC_PARAMS,   bc_build_params},
    {BC_SEC_ROUTINES, bc_build_routines},
    {BC_SEC_CODE,     bc_build_code},
    {BC_SEC_DATA,     bc_build_data},
    {BC_SEC_DEBUG,    bc_build_debug}
};

/* Measure with the actual encoders. COMPILE and CLIST need no image
 * allocation, and CSAVE can allocate its exact output size once. */
PUBLIC unsigned long bc_image_layout(const struct bc_program *p, struct bc_directory *dir,
                                     int debug) {
    unsigned long i, pos;
    *dir = (struct bc_directory){.major = BC_MAJOR, .minor = BC_MINOR,
                                 .flags = debug ? BC_HAS_DEBUG : 0,
                                 .header_size = BC_HEADER_SIZE,
                                 .count = BC_SECTION_COUNT + (debug ? 1 : 0)};
    pos = BC_HEADER_SIZE + dir->count * BC_SECTION_SIZE;
    for (i = 0; i < dir->count; i++) {
        struct bc_section_info *sec = &dir->sections[i];
        struct bc_buf measure = {.cap = BC_NONE_IDX};
        sec->kind = layout[i].kind;
        sec->align = 4;
        sec->offset = bc_align_up(pos, sec->align);
        layout[i].build(&measure, p);
        sec->size = measure.size;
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

PUBLIC struct bc_buf bc_encode(const struct bc_program *program, int debug) {
    struct bc_directory dir;
    unsigned long size = bc_image_layout(program, &dir, debug);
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

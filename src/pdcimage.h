/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Internal OCB1 format, decoded units and their ownership boundaries. */

#ifndef PDCIMAGE_H
#define PDCIMAGE_H

#include "pdcops.h"

#define BC_MAJOR 1
#define BC_MINOR 7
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

/* An encoded buffer owns its bytes until released or transferred to an
 * environment. Neither the compiler nor the decoder retains its input. */
struct bc_buf {
    unsigned char *data;
    unsigned long size;
    unsigned long cap;
};

struct bc_routine {
    unsigned long id;
    unsigned int kind;
    unsigned int closed;
    unsigned long parent;
    unsigned long nr_loops;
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

enum bc_param_mode { BC_VALUE = 0, BC_REF = 1, BC_NAME = 2, BC_PROC_PARAM = 3, BC_FUNC_PARAM = 4 };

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

struct bc_rt_id {
    char *name;  /* borrowed from STRINGS before interning */
    unsigned int declared_type;
    struct id_rec *id;
};

struct bc_rt_const {
    unsigned char kind;
    unsigned long str_idx;
    long ival;
    double fval;
};

struct bc_data_item {
    unsigned long line, entry;
};

/* A diagnostic record shares the line-printing interface with RUN. It
 * contains only a line number and already formatted text from the image. */
struct bc_source {
    struct comal_line line;
    struct comal_line_data ld;
};

struct bc_section_info {
    unsigned long kind, flags, offset, size, align;
};

struct bc_directory {
    unsigned int major, minor;
    unsigned long flags, header_size, entry_routine, entry_pc;
    unsigned long count;
    struct bc_section_info *sections;
};

/* A unit owns its decoded tables, diagnostic lines, routine metadata and
 * cached external units. Identifier handles belong to the interner. */
struct bc_unit {
    struct bc_directory directory;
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

extern unsigned long bc_wire_sym(int sym);
extern int bc_read_sym(unsigned long code);
extern void bc_check_image(const unsigned char *data, unsigned long total);
extern void bc_verify(const struct bc_unit *unit);
extern int bc_compile_current(int report);
extern struct bc_buf bc_compile_unit(struct comal_line *root, int report,
                                     struct expression *direct, int kind);
extern struct bc_buf bc_compile_segment(const struct bc_unit *host,
                                        const struct bc_routine *routine, char *path);
extern void bc_buf_free(struct bc_buf *buf);

/* Decode into a zero-initialized unit. The bytes may be freed immediately
 * afterwards. Release the unit after its last execution or listing. */
extern void bc_decode_unit(struct bc_unit *unit, const unsigned char *data,
                           unsigned long total);
extern void bc_free_unit(struct bc_unit *unit);

#endif

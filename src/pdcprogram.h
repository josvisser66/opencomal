/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Shared executable tables. Only builders may change their contents. */

#ifndef PDCPROGRAM_H
#define PDCPROGRAM_H

#include "pdcops.h"

#define BC_NONE_IDX        0xFFFFFFFFUL

#define BC_MAIN            0
#define BC_PROC            1
#define BC_FUNC            2
#define BC_MODULE          3
#define BC_STATIC_LINK     1
#define BC_DYNAMIC_LINK    2

#define BC_CONST_INT       1
#define BC_CONST_FLOAT     2
#define BC_CONST_STRING    3

/* Existing OCB1 images from LP64 hosts use this decimal spelling for
 * an omitted OF clause. Keep it independent of the compiler's long. */
#define BC_DEFAULT_STRLEN "9223372036854775807"

struct bc_routine {
    unsigned long id;
    unsigned int kind;
    unsigned int closed;
    unsigned long parent;
    unsigned long nr_loops;
    unsigned long first_param;
    unsigned long param_count;
    unsigned long nr_slots;   /* derived after verification */
    unsigned long start;
    unsigned long end;          /* exclusive */
    unsigned long decl_line;
    unsigned long exported, link;
};

enum bc_param_mode { BC_VALUE = 0, BC_REF = 1, BC_NAME = 2, BC_PROC_PARAM = 3, BC_FUNC_PARAM = 4 };

struct bc_param {
    unsigned long id;
    unsigned int mode;
    unsigned int array;
    unsigned long slot;       /* one-based numeric value slot, zero otherwise */
};

struct bc_routine_table {
    struct bc_routine *items;
    unsigned long count;
    struct bc_param *params;
    unsigned long nr_params;
};

struct bc_iddef {
    struct id_rec *id;
    unsigned long str_idx;
    unsigned char declared_type;
    unsigned char flags;
};

struct bc_const {
    unsigned char kind;
    unsigned char dim_only; /* derived on load if the limit exceeds LONG_MAX */
    unsigned long str_idx;
    long ival;
    double fval;
};

struct bc_data_item {
    unsigned long line, entry;
};

/* A diagnostic record owns optional formatted text separately from the
 * executable string pool. The editor keeps it even after a stripped save. */
struct bc_source {
    struct comal_line line;
    struct comal_line_data ld;
};

/* The environment and active VM each hold a reference. The identifier
 * interner outlives all programs. No field points into parsed source. */
struct bc_program {
    unsigned long references;
    int debug_image;  /* CLIST describes the optional debug section on load. */
    struct bc_routine_table routines;
    struct bc_source *source;
    struct bc_data_item *data;
    struct bc_instr *code;
    struct bc_iddef *ids;
    struct bc_const *consts;
    char **strings;
    unsigned long nr_lines, nr_code, nr_ids, nr_consts, nr_strings, nr_data;
};

extern struct bc_program *bc_new_program(void);
extern struct bc_program *bc_retain_program(struct bc_program *program);
extern void bc_release_program(struct bc_program *program);
extern void bc_finish_program(struct bc_program *program, int direct_func);
extern void bc_verify(const struct bc_program *program, int direct_func);

#endif

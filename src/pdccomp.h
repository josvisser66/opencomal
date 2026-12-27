/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Compiler output borrowed by the image encoder, private to these two modules. */

#ifndef PDCCOMP_H
#define PDCCOMP_H

#include "pdcimage.h"

struct bc_line {
    struct comal_line *line;
    unsigned long lineno;
    int cmd;
    unsigned long lineptr_idx;
    unsigned long src_str_idx;
    unsigned long routine_idx;  /* zero for non-declarations */
    char *text;
};

struct bc_const {
    unsigned char kind;
    unsigned long str_idx;
};

struct bc_iddef {
    struct id_rec *id;
    unsigned long str_idx;
    unsigned char declared_type;
    unsigned char flags;
};

struct bc_program {
    struct bc_routine_table routines;
    struct bc_line *lines;
    struct bc_instr *code;
    char **strings;
    struct bc_const *consts;
    struct bc_iddef *ids;
    struct bc_data_item *data;
    unsigned long nr_lines, nr_code, nr_strings, nr_consts, nr_ids, nr_data;
};

extern struct bc_buf bc_encode(const struct bc_program *program);

#endif

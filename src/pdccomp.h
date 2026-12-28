/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* A running unit binds one verified program to fresh declarations.
 * Segment compilation borrows the caller's declarations for scanning. */

#ifndef PDCCOMP_H
#define PDCCOMP_H

#include "pdcprogram.h"

struct bc_binding {
    const struct bc_routine *def;
    struct bc_unit *unit, *cached;
    struct comal_line decl;
};

struct bc_unit {
    struct bc_program *program;
    struct comal_line *globals;
    struct bc_binding bindings[];
};

extern int bc_compile_current(int report);
extern struct bc_program *bc_compile_unit(struct comal_line *root,
                                          struct expression *direct, int kind);
extern struct bc_program *bc_compile_segment(const struct bc_unit *host,
                                             const struct bc_binding *binding, char *path);

#endif

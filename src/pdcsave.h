/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Editable programs, shared by the editor, launcher and external segments. */
#ifndef PDCSAVE_H
#define PDCSAVE_H

struct saved_program {
    struct mem_pool *pool;
    struct comal_line *root;
    int legacy;
};

extern void source_save(const char *path);
extern struct saved_program source_load(const char *path);
extern struct comal_line *source_segment(const char *path);

#endif

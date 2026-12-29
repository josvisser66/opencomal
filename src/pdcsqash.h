/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Internal codec interface. SQ_* values belong to the native legacy reader. */
#ifndef PDCSQASH_H
#define PDCSQASH_H

#include "pdcsave.h"

#define SOURCE_MAGIC "OCS1"
struct source_blob {
    unsigned char *data;
    size_t size;
};

extern struct source_blob source_encode(struct mem_pool *scratch, struct comal_line *root,
                                        int obfuscate);
extern void source_decode(struct saved_program *program, struct mem_pool *scratch,
                          struct source_blob file);
extern unsigned int source_wire_sym(int sym);
extern int source_read_sym(unsigned int code);

#endif

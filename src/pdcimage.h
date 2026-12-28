/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* OCB1 is the on-disk representation of a verified program. */

#ifndef PDCIMAGE_H
#define PDCIMAGE_H

#include "pdcprogram.h"

#define BC_MAJOR 1
#define BC_MINOR 8
#define BC_LEGACY_MINOR 7
#define BC_SECTION_COUNT 7
#define BC_LEGACY_SECTIONS 9
#define BC_HAS_DEBUG 1
#define BC_ROUTINE_SIZE    44UL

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
#define BC_SEC_DEBUG       11

#define BC_HEADER_SIZE     48UL
#define BC_SECTION_SIZE    32UL
#define BC_LEGACY_INSTR_SIZE      16UL

struct bc_buf {
    unsigned char *data;
    unsigned long size;
    unsigned long cap;
};

struct bc_section_info {
    unsigned long kind, flags, offset, size, align;
};

struct bc_directory {
    unsigned int major, minor;
    unsigned long flags, header_size, entry_routine, entry_pc;
    unsigned long count;
    struct bc_section_info sections[BC_LEGACY_SECTIONS];
};

extern unsigned long bc_wire_sym(int sym);
extern int bc_read_sym(unsigned long code);
extern unsigned long bc_image_layout(const struct bc_program *program, struct bc_directory *dir, int debug);
extern struct bc_buf bc_encode(const struct bc_program *program, int debug);
/* Takes ownership of the input bytes, including on failure. */
extern struct bc_program *bc_decode(unsigned char *data, unsigned long total);

#endif

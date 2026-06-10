/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

extern int cmd_scan(struct comal_line *line);

extern int cmd_exec(struct comal_line *line, int *result);

extern void renum_horse(long start, long step);

extern int do_enter(const char *filename);

extern void do_list(const char *filename, long from, long to);

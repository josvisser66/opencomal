/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* OpenComal program control header file */

extern void prog_addline(struct comal_line *line);

extern int prog_del(struct comal_line **root, long from, long to,
                    int mainprog);

extern long prog_highest_line(void);

extern void prog_total_scan(void);

extern void prog_new(void);

extern int prog_load(const char *fn);

extern int prog_run(void);

extern void prog_run_recursive(void);

extern void prog_obfuscate(void);

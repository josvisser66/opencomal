/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

extern char *sys_interpreter(void);

extern char *lex_sym(int sym);

extern void line_list(char **buf, struct comal_line *line);

extern void comal_loop(int newstate);

extern void pdc_go(int argc, char **argv);

/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Header file for lex support routines */

extern int lex_string_flatten(void);

extern int lex_floatnum(void);

extern int lex_intnum(void);

extern int lex_id(int sym);

extern int lex_rem(void);

extern int lex_keyword(const char *name, int *func);

extern char *lex_sym(int sym);

extern char *lex_opsym(int sym);

/* These are defined in pdclex.l */

extern int yylex();

extern int lex_pos();

extern void lex_setinput(char *line);

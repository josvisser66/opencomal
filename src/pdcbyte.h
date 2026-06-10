/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* OpenComal bytecode compiler */

extern void bytecode_invalidate(struct comal_env *env);

extern void bytecode_compiler(void);

extern void bytecode_list(void);

extern void bytecode_save(const char *filename);

extern void bytecode_run(void);

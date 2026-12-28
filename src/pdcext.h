/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

extern void ext_init(void);

extern void ext_tini(void);

extern int ext_call_scan(struct id_rec *id, struct exp_list *exproot,
                         char *errtext);

extern int ext_call(struct id_rec *id, struct exp_list *exproot,
                    int calltype, void **result, enum VAL_TYPE *type);

extern int ext_number(char *cmd, int has_args, void **result, enum VAL_TYPE *type);
extern int ext_string(char *cmd, int has_args, struct string **result, enum VAL_TYPE *type);
extern int ext_flag(char *cmd, char *setting);
extern int ext_string_command(const char *cmd);
extern void ext_set_string(char *cmd, struct string *name);

extern int ext_sys_exp(struct exp_list *exproot, void **result,
                       enum VAL_TYPE *type);

extern int ext_syss_exp(struct exp_list *exproot, struct string **result,
                        enum VAL_TYPE *type);

extern int ext_sys_stat(struct exp_list *exproot);

extern int ext_get(int stream, char *line, int maxlen, char *prompt);

extern void ext_nl(void);

extern void ext_put(int stream, char *buf, long len);

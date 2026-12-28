/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Line execution routines header file */

/* Validation failures transfer control to ERRBUF via longjmp. */
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
_Noreturn
#endif
extern void run_error(int error, char *s, ...);

extern void exec_call(struct expression *exp, int calltype, void **result,
                      enum VAL_TYPE *type);

extern void exec_proc_call(struct comal_line *line);

extern int exec_return_stmt(struct comal_line *line);

extern void import_item(struct id_rec *source, struct id_rec *id, int array);

extern void check_run_changes(void);

extern void exec_import_stmt(struct comal_line *line);

extern void exec_run(struct comal_line *line);

extern int exec_trap(struct comal_line *line);

extern struct file_rec *fsearch(long i);

extern void do_readfile(struct two_exp *twoexp, struct exp_list *lvalroot);

extern void read_data(struct comal_line *line);

/* Value-based services shared by RUN and the VM. */
extern int file_eof(long number);
extern struct string *file_get_string(long number, long count);
extern void file_check_open(long number);
extern void file_open_value(char *name, long number, int mode, long length, int readonly);
extern void file_close_value(int all, long number);
extern struct file_rec *file_lookup(long number);
extern void file_position(struct file_rec *file, int has_record, long record);
extern void file_read_value(struct file_rec *f, struct id_rec *id, void **data,
                            enum VAL_TYPE *type, long *totsize);
extern void file_write_value(struct file_rec *f, void *data, enum VAL_TYPE type, long *totsize);
extern void format_using(char *u, char *p);
extern void file_select(int output, char *path);
extern void file_copy_value(char *from, char *to);
extern void system_file_value(int cmd, char *path);
extern int input_line(char *line, char *prompt);
extern void input_field(char **cursor, enum VAL_TYPE type, int last, void *out);

extern void exec_open(struct comal_line *line);

extern void exec_close(struct comal_line *line);

extern void exec_select_output(struct comal_line *line);

extern void exec_select_input(struct comal_line *line);

extern void exec_input(struct comal_line *line);

extern void exec_read(struct comal_line *line);

extern void exec_write(struct comal_line *line);

extern void exec_print(struct comal_line *line);

extern void exec_restore(struct comal_line *line);

extern void exec_sysfile(struct comal_line *line);

extern void exec_trace(struct comal_line *line);

extern void exec_copy(struct two_exp *exp);

extern void print_file(struct two_exp *twoexp,
                       struct print_list *printroot);

extern void input_file(struct two_exp *twoexp, struct exp_list *lvalroot);

extern int exec_line(struct comal_line *line);

extern void exec_seq(struct comal_line *line);

extern void exec_mod_init(struct comal_line *line);

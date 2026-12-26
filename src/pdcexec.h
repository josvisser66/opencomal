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

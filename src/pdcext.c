/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* OpenComal 'default' extensions */

#include "pdcglob.h"
#include "pdcstr.h"
#include "pdcmisc.h"
#include "pdcexec.h"
#include "pdcexp.h"
#include "pdcext.h"
#include "pdcval.h"
#include "pdcsym.h"
#include "pdcprog.h"
#include "version.h"

#include <errno.h>
#include <time.h>

struct inpfile_stkent {
    struct inpfile_stkent *next;
    FILE *inpfile;
};

PRIVATE struct inpfile_stkent *inpfile_root = NULL;
PRIVATE FILE *sys_inpfile = NULL;
PRIVATE FILE *sys_outfile = NULL;
extern char *autolist_file;


PUBLIC void ext_init() {
}


PUBLIC void ext_tini() {
}


PUBLIC int ext_call_scan(struct id_rec *id, struct exp_list *exproot,
                         char *errtext) {
    return -1;
}


PUBLIC int ext_call(struct id_rec *id, struct exp_list *exproot, int
calltype, void **result, enum VAL_TYPE *type) {
    return 0;
}


PRIVATE int *is_flag(char *cmd) {
    extern int comal_debug;
    extern int yydebug;
    extern int show_exec;
    extern int short_circuit;

    if (strcmp(cmd, "debug") == 0)
        return &comal_debug;

    if (strcmp(cmd, "yydebug") == 0)
        return &yydebug;

    if (strcmp(cmd, "show_exec") == 0)
        return &show_exec;

    if (strcmp(cmd, "prog_trace") == 0)
        return &curenv->trace;

    if (strcmp(cmd, "short_circuit") == 0)
        return &short_circuit;

    return NULL;
}


PUBLIC int ext_sys_exp(struct exp_list *exproot, void **result, enum VAL_TYPE *type) {
    return ext_number(exp_cmd(exproot->exp), exproot->next != NULL, result, type);
}

PUBLIC int ext_number(char *cmd, int has_args, void **result, enum VAL_TYPE *type) {
    int *flag;
    if (strcmp(cmd, "version") == 0) {
        if (has_args)
            run_error(SYS_ERR,
                      "SYS(version) takes no parameters");

        *result = cell_alloc(FLOAT_CPOOL);
        **(double **) result = OPENCOMAL_VERSION_NUMBER;
        *type = V_FLOAT;
    } else if (strcmp(cmd, "build") == 0) {
        if (has_args)
            run_error(SYS_ERR, "SYS(build) takes no parameters");

        *result = cell_alloc(INT_CPOOL);
        **(long **) result = OPENCOMAL_BUILD;
        *type = V_INT;
    } else if (strcmp(cmd, "now") == 0) {
        if (has_args)
            run_error(SYS_ERR,
                      "SYS(now) takes no parameters");

        *result = cell_alloc(INT_CPOOL);
        **(long **) result = (long) time(NULL);
        *type = V_INT;
    } else {
        flag = is_flag(cmd);

        if (!flag)
            return -1;

        *result = cell_alloc(INT_CPOOL);
        **(long **) result = *flag;
        *type = V_INT;
    }

    return 0;
}


PUBLIC int ext_syss_exp(struct exp_list *exproot, struct string **result, enum VAL_TYPE *type) {
    return ext_string(exp_cmd(exproot->exp), exproot->next != NULL, result, type);
}

PUBLIC int ext_string(char *cmd, int has_args, struct string **result, enum VAL_TYPE *type) {
    int *flag;
    const char *s;
    extern char *sys_interpreter();

    if (strcmp(cmd, "host") == 0) {
        if (has_args)
            run_error(SYS_ERR,
                      "SYS$(host) takes no parameters");

        s = HOST_OS;
    } else if (strcmp(cmd, "interpreter") == 0) {
        if (has_args)
            run_error(SYS_ERR,
                      "SYS$(interpreter) takes no parameters");

        s = sys_interpreter();
    } else if (strcmp(cmd, "version") == 0) {
        if (has_args)
            run_error(SYS_ERR,
                      "SYS$(version) takes no parameters");

        s = OPENCOMAL_VERSION;
    } else if (strcmp(cmd, "build") == 0) {
        if (has_args)
            run_error(SYS_ERR, "SYS$(build) takes no parameters");

        s = OPENCOMAL_BUILD_STRING;
    } else if (strcmp(cmd, "autolist") == 0) {
        if (has_args)
            run_error(SYS_ERR,
                      "SYS$(autolist) takes no parameters");

        s = autolist_file ? autolist_file : "";
    } else {
        flag = is_flag(cmd);

        if (!flag)
            return -1;

        s = *flag ? "on" : "off";
    }

    *result = str_make(RUN_POOL, (char *) s, 0);
    *type = V_STRING;

    return 0;
}


PRIVATE void push_inpfile() {
    struct inpfile_stkent *work = GETCORE(MISC_POOL, struct inpfile_stkent);

    work->inpfile = sys_inpfile;
    work->next = inpfile_root;
    inpfile_root = work;
}


PRIVATE void pop_inpfile() {
    struct inpfile_stkent *work = inpfile_root;

    if (!work)
        return;

    inpfile_root = work->next;
    sys_inpfile = work->inpfile;
    mem_free(work);
}


PRIVATE void pop_all_inpfiles() {
    do {
        if (sys_inpfile)
            fclose(sys_inpfile);

        pop_inpfile();
    } while (sys_inpfile);
}

PUBLIC int ext_flag(char *cmd, char *setting) {
    int *flag = is_flag(cmd);
    if (!flag)
        return 0;
    if (!setting)
        run_error(SYS_ERR, "Expected 'on' or 'off'");
    if (strcmp(setting, "on") == 0)
        *flag = 1;
    else if (strcmp(setting, "off") == 0)
        *flag = 0;
    else
        run_error(SYS_ERR, "Specify 'on' or 'off' please");
    return 1;
}

PRIVATE struct string *string_arg(struct exp_list *exproot) {
    struct string *name;
    enum VAL_TYPE type;

    if (!exproot->next)
        run_error(SYS_ERR,
                  "Too few parameters");

    if (exproot->next->next)
        run_error(SYS_ERR,
                  "Too many parameters");

    calc_exp(exproot->next->exp, (void **) &name, &type);

    if (type != V_STRING)
        run_error(TYPE_ERR,
                  "Parameter should be a string");

    return name;
}

PRIVATE long int_arg(struct exp_list *exproot) {
    void *result;
    enum VAL_TYPE type;
    long val;

    if (!exproot->next)
        run_error(SYS_ERR,
                  "Too few parameters");

    if (exproot->next->next)
        run_error(SYS_ERR,
                  "Too many parameters");

    calc_exp(exproot->next->exp, &result, &type);

    if (type != V_INT)
        run_error(TYPE_ERR,
                  "Parameter should be an integer");

    val = *(long *) result;
    cell_free(result);

    return val;
}

PUBLIC int ext_string_command(const char *cmd) {
    return !strcmp(cmd, "sysin") || !strcmp(cmd, "sysout") || !strcmp(cmd, "autolist");
}

PUBLIC void ext_set_string(char *cmd, struct string *name) {
    if (!strcmp(cmd, "sysin")) {
        if (!name->len)
            pop_all_inpfiles();
        else {
            push_inpfile();
            sys_inpfile = fopen(name->s, "rt");
            if (!sys_inpfile) {
                pop_inpfile();
                run_error(SYS_ERR, "Error opening sysin: %s", strerror(errno));
            }
        }
    } else if (!strcmp(cmd, "sysout")) {
        if (sys_outfile)
            fclose(sys_outfile);
        sys_outfile = name->len ? fopen(name->s, "wt") : NULL;
        if (!sys_outfile && name->len)
            run_error(SYS_ERR, "Error opening sysout: %s", strerror(errno));
    } else {
        free(autolist_file);
        autolist_file = strdup(name->s);
    }
}

PRIVATE int sys_assert(struct exp_list *exproot) {
    void *result;
    enum VAL_TYPE type;

    for (exproot = exproot->next; exproot; exproot = exproot->next) {
        calc_exp(exproot->exp, &result, &type);

        if (type != V_INT || !*(long *) result) {
            cell_free(result);
            run_error(SYS_ERR, "Assertion failed");
        }

        cell_free(result);
    }

    return 0;
}

PRIVATE int sys_env_changed(struct exp_list *exproot) {
    curenv->changed = int_arg(exproot);
    return 0;
}

PUBLIC int ext_sys_stat(struct exp_list *exproot) {
    char *cmd = exp_cmd(exproot->exp);
    long result;
    enum VAL_TYPE type;

    if (is_flag(cmd))
        return ext_flag(cmd, exproot->next ? exp_cmd(exproot->next->exp) : NULL) ? 0 : -1;

    if (ext_string_command(cmd)) {
        struct string *str = string_arg(exproot);
        ext_set_string(cmd, str);
        val_free(str, V_STRING);
        return 0;
    }

    if (strcmp(cmd, "assert") == 0)
        return sys_assert(exproot);

    if (strcmp(cmd, "env_changed") == 0)
        return sys_env_changed(exproot);

    if (strcmp(cmd, "memdump") == 0) {
        if (!exproot->next)
            run_error(SYS_ERR,
                      "Too few parameters for SYS memdump");

        if (exproot->next->next)
            run_error(SYS_ERR,
                      "Too many  parameters for SYS memdump");

        calc_exp(exproot->next->exp, (void **) &result, &type);

        if (type != V_INT)
            run_error(TYPE_ERR, "Integer expected");

        mem_debug((int) (*(long *) result));
        val_free((void *) result, type);

        return 0;
    } else if (strcmp(cmd, "listvars") == 0) {
        if (exproot->next)
            run_error(SYS_ERR, "No parameters allowed for SYS listvars");

        sym_list(curenv->curenv, 1);

        return 0;
    } else if (strcmp(cmd, "obfuscate") == 0) {
        if (exproot->next)
            run_error(SYS_ERR, "No parameters allowed for SYS obfuscate");

        prog_obfuscate();

        return 0;
    }

    return -1;
}


PUBLIC int ext_get(int stream, char *line, int maxlen, char *prompt) {
    int eof;

    line[0] = '\0';

    if (sys_inpfile) {
        if (fgets(line, maxlen, sys_inpfile)) {
            long len = strlen(line);
            if (line[len - 1] == '\n') line[len - 1] = 0;
            return 1;
        }

        eof = feof(sys_inpfile);
        fclose(sys_inpfile);
        pop_inpfile();

        if (!eof)
            run_error(SYS_ERR, "Error reading sysin: %s",
                      strerror(errno));

        return ext_get(stream, line, maxlen, prompt);
    }

    return 0;
}


PUBLIC void ext_nl() {
    if (sys_outfile)
        fputc('\n', sys_outfile);
}


PUBLIC void ext_put(int stream, char *buf, long len) {
    if (sys_outfile)
        fputs(buf, sys_outfile);
}

/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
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


PUBLIC int ext_sys_exp(struct exp_list *exproot, void **result, enum
        VAL_TYPE *type) {
    char *cmd;
    int *flag;

    cmd = exp_cmd(exproot->exp);
    exproot = exproot->next;

    if (strcmp(cmd, "version") == 0) {
        if (exproot)
            run_error(SYS_ERR,
                      "SYS(version) takes no parameters");

        *result = cell_alloc(FLOAT_CPOOL);
        sscanf(VERSION, "%lG", *(double **) result);
        *type = V_FLOAT;
    } else if (strcmp(cmd, "now") == 0) {
        if (exproot)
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


PUBLIC int ext_syss_exp(struct exp_list *exproot, struct string
**result, enum VAL_TYPE *type) {
    char *cmd;
    int *flag;
    const char *s;
    extern char *sys_interpreter();

    cmd = exp_cmd(exproot->exp);
    exproot = exproot->next;

    if (strcmp(cmd, "host") == 0) {
        if (exproot)
            run_error(SYS_ERR,
                      "SYS$(host) takes no parameters");

        s = HOST_OS;
    } else if (strcmp(cmd, "interpreter") == 0) {
        if (exproot)
            run_error(SYS_ERR,
                      "SYS$(interpreter) takes no parameters");

        s = sys_interpreter();
    } else if (strcmp(cmd, "version") == 0) {
        if (exproot)
            run_error(SYS_ERR,
                      "SYS$(version) takes no parameters");

        s = OPENCOMAL_VERSION;
    } else if (strcmp(cmd, "autolist") == 0) {
        if (exproot)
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

PRIVATE int sys_flag(struct exp_list *exproot) {
    int *flag;
    char *cmd;

    flag = is_flag(exp_cmd(exproot->exp));

    if (flag) {
        exproot = exproot->next;

        if (!exproot)
            run_error(SYS_ERR, "Expected 'on' or 'off'");

        cmd = exp_cmd(exproot->exp);

        if (strcmp(cmd, "on") == 0)
            *flag = 1;
        else if (strcmp(cmd, "off") == 0)
            *flag = 0;
        else
            run_error(SYS_ERR, "Specify 'on' or 'off' please");

        return 1;
    }

    return 0;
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

PRIVATE int sys_sysin(struct exp_list *exproot) {
    struct string *name = string_arg(exproot);

    if (name->len == 0)
        pop_all_inpfiles();
    else {
        push_inpfile();

        sys_inpfile = fopen(name->s, "rt");

        if (!sys_inpfile) {
            pop_inpfile();
            run_error(SYS_ERR,
                      "Error opening sysin: %s",
                      strerror(errno));
        }
    }

    val_free(name, V_STRING);

    return 0;
}

PRIVATE int sys_sysout(struct exp_list *exproot) {
    struct string *name = string_arg(exproot);

    if (name->s[0] == '\0') {
        fclose(sys_outfile);
        sys_outfile = NULL;
    } else
        sys_outfile = fopen(name->s, "wt");

    if (!sys_outfile && name->s[0])
        run_error(SYS_ERR, "Error opening sysout: %s",
                  strerror(errno));

    val_free(name, V_STRING);

    return 0;
}

PRIVATE int sys_autolist(struct exp_list *exproot) {
    struct string *name = string_arg(exproot);

    if (autolist_file)
        free(autolist_file);

    autolist_file = strdup(name->s);
    val_free(name, V_STRING);

    return 0;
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
    const char *cmd;
    long result;
    enum VAL_TYPE type;

    if (sys_flag(exproot))
        return 0;

    cmd = exp_cmd(exproot->exp);

    if (strcmp(cmd, "sysin") == 0)
        return sys_sysin(exproot);

    if (strcmp(cmd, "sysout") == 0)
        return sys_sysout(exproot);

    if (strcmp(cmd, "autolist") == 0)
        return sys_autolist(exproot);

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

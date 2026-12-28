/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Main file of OpenComal Command loop */

#include "pdcglob.h"
#include "pdcsym.h"
#include "pdcmisc.h"
#include "pdcparss.h"
#include "pdcprog.h"
#include "pdccmd.h"
#include "pdcexec.h"
#include "pdclexs.h"
#include "pdcenv.h"

/* Should the program be listed before showing the command line
 * prompt? 
 */
PUBLIC char *autolist_file;

PUBLIC char *sys_interpreter() {
    return "OpenComal";
}


PUBLIC int process_comal_line(struct comal_line *line) {
    int result = 0;

    if (!line)
        return 0;

    if (line->cmd >= 0) {
        if (line->ld) {
            prog_addline(line);
            mem_shiftmem(PARSE_POOL, curenv->program_pool);
        } else if (line->cmd != 0) {
            if (setjmp(ERRBUF) == 0)
                if (!cmd_exec(line, &result)) {
                    if (!curenv->curenv)
                        curenv->curenv = ROOTENV;

                    exec_line(line);
                }

            give_run_err(NULL);
        }
    }

    mem_freepool(PARSE_POOL);

    return result;
}


PUBLIC struct comal_line *crunch_line(char *line) {
    int rc;
    int errpos;
    extern struct comal_line c_line;
    struct comal_line *work;

    while (1 == 1) {
        lex_setinput(line);
        rc = yyparse();

        if (rc)
            pars_error("Arfle Barfle Gloop?");

        errpos = pars_handle_error();

        if (!errpos) {
            work = stat_dup(&c_line);

            return work;
        }

        remove_trailing(line, "\n", "");
        remove_trailing(line, "\r", "");

        if (sys_edit(MSG_DIALOG, line, MAX_LINELEN, errpos)) {
            my_printf(MSG_DIALOG, 1, "Escape");
            return NULL;
        }
    }
}

PRIVATE void autolist() {
    char filename[PATH_MAX];

    if (!autolist_file)
        return;

    snprintf(filename, sizeof(filename), autolist_file, curenv->envname);
    do_list(filename, 0, LONG_MAX);
}

PUBLIC void comal_loop(int newstate) {
    char line[MAX_LINELEN];
    struct comal_line *aline;
    int ret = 0;
    char *prompt = "$ ";

    curenv->running = newstate;

    do {
        prompt = curenv->running == HALTED ? "(halted)$ " : "$ ";

        autolist();

        if (!sys_get(MSG_DIALOG, line, MAX_LINELEN, prompt)) {
            aline = crunch_line(line);
            ret = process_comal_line(aline);

            if (curenv->con_inhibited) {
                curenv->con_inhibited = 0;
                longjmp(RESTART, JUST_RESTART);
            }
        } else
            my_printf(MSG_DIALOG, 1, "Escape");
    } while (ret == 0);

    curenv->running = RUNNING;
}


PUBLIC void pdc_go(int argc, char *argv[]) {
    int restart_err;

    restart_err = setjmp(RESTART);

    if (comal_debug)
        my_printf(MSG_DEBUG, 1, "Interpreter restart code: %d",
                  restart_err);

    if (restart_err == PROG_END)
        clean_runenv(curenv);

    if (restart_err == RUN) {
        if (setjmp(ERRBUF))
            give_run_err(curenv->errline);
        else if (argc == 2 && !strcmp(argv[1], "--recursive"))
            prog_run_recursive();
        else
            prog_run();
    }

    if (restart_err != QUIT)
        comal_loop(curenv->vm && curenv->running == HALTED ? HALTED : CMDLOOP);
}

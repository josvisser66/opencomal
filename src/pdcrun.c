/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Main file of OpenComal Command loop -- runtime only version */

#include "pdcglob.h"
#include "pdcstr.h"
#include "pdcprog.h"
#include "pdcbyte.h"
#include "pdcmisc.h"

PUBLIC int yydebug = 0;        /* To replace YACC's yydebug */
PUBLIC char *autolist_file;


PUBLIC char *sys_interpreter() {
    return "OpenComalRun";
}


PUBLIC void comal_loop(int newstate) {
    my_printf(MSG_ERROR, 1, "Aborting...");
    longjmp(RESTART, QUIT);
}

PRIVATE char *get_runfilename() {
    char buf[128];

    if (sys_get
            (MSG_DIALOG, buf, sizeof(buf),
             "Enter filename of program to execute: "))
        return NULL;

    return my_strdup(MISC_POOL, buf);
}

PUBLIC void pdc_go(int argc, char *argv[]) {
    int recursive = argc > 1 && !strcmp(argv[1], "--recursive");
    int image = argc > 1 && !strcmp(argv[1], "--bytecode");
    int first = recursive || image || (argc > 1 && !strcmp(argv[1], "--vm")) ? 2 : 1;
    int restart;

    if (argc > first + 1 || (argc > first && !strncmp(argv[first], "--", 2))) {
        my_printf(MSG_ERROR, 1, "Usage: opencomalrun [--vm|--recursive] [program.sq] or --bytecode program.ocb");
        comal_status = 2;
        return;
    }
    runfilename = argc == first ? get_runfilename() : my_strdup(MISC_POOL, argv[first]);
    if (!runfilename)
        return;
    if (!recursive && !image) {
        /* SAVE and CSAVE accept arbitrary filenames. Keep the explicit
         * --bytecode and --recursive paths strict. */
        unsigned char magic[4];
        FILE *fp = fopen(runfilename, "rb");
        if (fp) {
            image = fread(magic, 1, sizeof(magic), fp) == sizeof(magic) &&
                    !memcmp(magic, "OCB1", sizeof(magic));
            fclose(fp);
        }
    }

    restart = setjmp(RESTART);
    if (restart == PROG_END)
        return;
    if (restart == QUIT) {
        comal_status = 1;
        return;
    }
    if (setjmp(ERRBUF)) {
        give_run_err(curenv->errline);
        comal_status = 1;
        return;
    }
    if (recursive) {
        prog_run_recursive();
        if (!curenv->scan_ok)
            comal_status = 1;
        return;
    }
    if (image) {
        bytecode_load(runfilename);
        mem_free(runfilename);
        runfilename = NULL;
    }
    if (!(image ? bytecode_run() : prog_run())) {
        my_printf(MSG_ERROR, 1, "Aborting...");
        comal_status = 1;
    }
    if (curenv->running == HALTED)
        comal_loop(HALTED);  /* No interactive continuation in the launcher. */
}

PUBLIC void renum_horse(long start, long step) {
}

PUBLIC int do_enter(const char *filename) {
    return 1;
}

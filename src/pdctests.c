/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2024 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

#define EXTERN

#include "pdcglob.h"
#include "pdcenv.h"
#include "pdccmd.h"
#include "pdcprog.h"
#include "pdcsqash.h"

#include <dirent.h>

#define TEST_DIR "."

PRIVATE void save_all_prc() {
    struct dirent *de;
    char *dot;
    char buf[256];
    DIR *dir = opendir(TEST_DIR);

    while ((de = readdir(dir)) != NULL) {
        dot = strrchr(de->d_name, '.');

        if (dot == NULL || strcmp(dot, ".prl") != 0)
            continue;

        sprintf(buf, "%s/%s", TEST_DIR, de->d_name);
        puts(buf);
        do_enter(buf);
        do_list(NULL, 1, LONG_MAX);

        dot = strrchr(buf, '.');
        strcpy(dot, ".prc");
        puts(buf);
        sqash_2file(buf);
        prog_new();
        mem_freepool(PARSE_POOL);
    }

    closedir(dir);
}

PRIVATE int run_test(char *filename) {
    int restart_code;
    int fail = 0;

    do_enter(filename);
    do_list(NULL, 1, LONG_MAX);

    if ((restart_code = setjmp(RESTART)) == 0)
        prog_run();
    else if (restart_code != PROG_END) {
        fprintf(stderr, "Unexpected restart code: %d\n", restart_code);
        fail = 1;
    }

    prog_new();
    mem_freepool(PARSE_POOL);

    return fail;
}

PUBLIC int main(int argc, char *argv[]) {
    struct dirent *de;
    const char *dot;
    char buf[256];
    int restart_code;
    int fail = 0;
    DIR *dir;
    int i;

    comal_testing = 1;
    sys_init();
    mem_init();
    copyright = "(c) Copyright 1992-2024  Jos Visser <josvisser66@gmail.com>";
    curenv = env_new("tests");
    curenv->trace = 1;
    save_all_prc();

    if (argc > 1) {
        for (i = 1; i < argc; i++)
            fail |= run_test(argv[i]);

        return fail;
    }

    dir = opendir(TEST_DIR);

    while ((de = readdir(dir)) != NULL) {
        dot = strrchr(de->d_name, '.');

        if (dot == NULL || strcmp(dot, ".lst") != 0)
            continue;

        sprintf(buf, "%s/%s", TEST_DIR, de->d_name);
        puts(buf);
        fail |= run_test(buf);
    }

    closedir(dir);

    return fail;
}
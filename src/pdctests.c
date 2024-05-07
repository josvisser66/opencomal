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
#include <unistd.h>

#define INPUT_DIR "."

PRIVATE void save_all(char *testdir) {
    struct dirent *de;
    char *dot;
    char buf[256];
    DIR *dir = opendir(INPUT_DIR);

    puts("Entering and saving all programs");

    while ((de = readdir(dir)) != NULL) {
        dot = strrchr(de->d_name, '.');

        if (dot == NULL || (strcmp(dot, ".prl") != 0 && strcmp(dot, ".lst") != 0))
            continue;

        sprintf(buf, "%s/%s", INPUT_DIR, de->d_name);
        puts(buf);
        do_enter(buf);
        // do_list(NULL, 1, LONG_MAX);

        sprintf(buf, "%s/%s", testdir, de->d_name);
        dot = strrchr(buf, '.');
        strcpy(dot, ".sq");
        puts(buf);
        sqash_2file(buf);
        prog_new();
        mem_freepool(PARSE_POOL);
    }

    closedir(dir);
}

PRIVATE void remove_testdir(char *testdir) {
    struct dirent *de;
    char buf[256];
    DIR *dir = opendir(testdir);

    while ((de = readdir(dir)) != NULL) {
        if (de->d_name[0] == '.')
            continue;

        sprintf(buf, "%s/%s", testdir, de->d_name);
        unlink(buf);
    }

    closedir(dir);
    rmdir(testdir);
}

PRIVATE int run_test(char *filename) {
    int restart_code;
    int fail = 0;

    printf("Running %s\n", filename);
    prog_load(filename);
    // do_list(NULL, 1, LONG_MAX);

    restart_code = setjmp(RESTART);

    if (restart_code == 0 || restart_code == RUN)
        prog_run();
    else if (restart_code != PROG_END) {
        fprintf(stderr, "Unexpected restart code: %d\n", restart_code);
        fail = 1;
    }

    prog_new();
    mem_freepool(PARSE_POOL);

    return fail;
}

PRIVATE int run_all(char *testdir) {
    DIR *dir = opendir(testdir);
    struct dirent *de;
    char *dot;
    char buf[128];
    int fail = 0;

    while ((de = readdir(dir)) != NULL) {
        dot = strrchr(de->d_name, '.');

        if (dot == NULL || strcmp(dot, ".sq") != 0)
            continue;

        sprintf(buf, "%s/%s", testdir, de->d_name);
        fail |= run_test(buf);
    }

    closedir(dir);

    return fail;
}

PUBLIC int main(int argc, char *argv[]) {
    int fail = 0;
    int i;
    char testdir_template[] = "/tmp/tmpdir.XXXXXXXX";
    char *test_dir = mkdtemp(testdir_template);

    sys_init();
    mem_init();
    copyright = "(c) Copyright 1992-2024  Jos Visser <josvisser66@gmail.com>";
    curenv = env_new("tests");

    comal_testing = 1;
    /*
        curenv->trace = 1;
        comal_debug = 1;
    */

    save_all(test_dir);

    if (argc > 1) {
        for (i = 1; i < argc; i++)
            fail |= run_test(argv[i]);

        remove_testdir(test_dir);
        return fail;
    }

    if (chdir(test_dir) < 0) {
        perror("chdir");
        exit(1);
    }

    fail = run_all(test_dir);
    remove_testdir(test_dir);

    return fail;
}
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
#include "pdcscan.h"
#include "pdcsqash.h"
#include "pdcbyte.h"

#ifdef MSDOS
#include <io.h>
#else
#include <unistd.h>
#include <sys/time.h>
#endif

#include <dirent.h>
#include <time.h>

#define EXIT_WHEN(b, t, f) if (b) { \
	char buf[80]; \
	sprintf(buf, "%s %s at %s:%s", t, f, __FILE__, __LINE__); \
	perror(t); \
	exit(1); \
}

#ifdef TURBOC
unsigned int _stklen = 32768;
#endif

#ifdef MSDOS
PUBLIC int strcasecmp(char *s1, char *s2) {
	int result;

	if (s1 == s2) return 0;

	while ( (result = TOLOWER(*s1) - TOLOWER(*s2++)) == 0 )
		if (*s1++ == '\0') break;
	
	return result;
}
#endif

PRIVATE char **skip_names = NULL;
PRIVATE int nr_skip_names = 0;
PRIVATE int cap_skip_names = 0;

struct test_report {
    char *name;
    double run_seconds;
    int run_fail;
    double crun_seconds;
    int crun_fail;
    int skipped;
};

PRIVATE const char *base_name(const char *path) {
    const char *slash = strrchr(path, '/');

    if (slash)
        return slash + 1;

    return path;
}

PRIVATE void add_skip_name(const char *name) {
    char **new_names;

    if (nr_skip_names == cap_skip_names) {
        cap_skip_names = cap_skip_names ? cap_skip_names * 2 : 16;
        new_names = (char **) realloc(skip_names,
                                      cap_skip_names * sizeof(char *));
        EXIT_WHEN(!new_names, "realloc", "skip_names");
        skip_names = new_names;
    }

    skip_names[nr_skip_names] = strdup(name);
    EXIT_WHEN(!skip_names[nr_skip_names], "strdup", name);
    nr_skip_names++;
}

PRIVATE int skip_run_name(const char *path) {
    const char *name = base_name(path);
    int i;

    for (i = 0; i < nr_skip_names; i++)
        if (strcasecmp(name, skip_names[i]) == 0)
            return 1;

    return 0;
}

PRIVATE void free_skip_names(void) {
    int i;

    for (i = 0; i < nr_skip_names; i++)
        free(skip_names[i]);

    free(skip_names);
    skip_names = NULL;
    nr_skip_names = 0;
    cap_skip_names = 0;
}

PRIVATE double now_seconds(void) {
#ifdef MSDOS
    return (double) clock() / (double) CLOCKS_PER_SEC;
#else
    struct timeval tv;

    if (gettimeofday(&tv, NULL) < 0) {
        perror("gettimeofday");
        exit(1);
    }

    return (double) tv.tv_sec + (double) tv.tv_usec / 1000000.0;
#endif
}

PRIVATE const char *status_str(int fail) {
    return fail ? "FAIL" : "OK";
}

PRIVATE void print_report(struct test_report *reports, int nr_reports) {
    int i;

    puts("");
    puts("Test execution report");
    puts("Test                      RUN (s)    RUN   CRUN (s)   CRUN");
    puts("------------------------------------------------------------");

    for (i = 0; i < nr_reports; i++) {
        if (reports[i].skipped) {
            printf("%-24s %8s %6s %10s %6s\n",
                   reports[i].name, "-", "SKIP", "-", "SKIP");
        } else {
            printf("%-24s %8.3f %6s %10.3f %6s\n",
                   reports[i].name,
                   reports[i].run_seconds,
                   status_str(reports[i].run_fail),
                   reports[i].crun_seconds,
                   status_str(reports[i].crun_fail));
        }
    }
}

PRIVATE void free_reports(struct test_report *reports, int nr_reports) {
    int i;

    for (i = 0; i < nr_reports; i++)
        free(reports[i].name);
}

PRIVATE void save_all(char *input_dir, char *test_dir) {
    struct dirent *de;
    char *dot;
    char *dot2;
    char buf[256];
    char sqname[256];
    DIR *dir = opendir(input_dir);

    puts("Entering and saving all programs");
    EXIT_WHEN(!dir, "opendir", input_dir);

    while ((de = readdir(dir)) != NULL) {
        dot = strrchr(de->d_name, '.');

        if (dot == NULL || (strcasecmp(dot, ".prl") != 0 && strcasecmp(dot, ".lst") != 0))
            continue;

        sprintf(buf, "%s/%s", input_dir, de->d_name);
        puts(buf);
        do_enter(buf);
        // do_list(NULL, 1, LONG_MAX);

        strcpy(sqname, de->d_name);
        dot2 = strrchr(sqname, '.');
        strcpy(dot2, ".sq");

        if (strcasecmp(dot, ".prl") == 0)
            add_skip_name(sqname);

        sprintf(buf, "%s/%s", test_dir, de->d_name);
        dot = strrchr(buf, '.');
        strcpy(dot, ".sq");
        puts(buf);
        sqash_2file(buf);
        prog_new();
        mem_freepool(PARSE_POOL);
    }

    EXIT_WHEN(closedir(dir) < 0, "closedir", input_dir);
}

PRIVATE void remove_test_dir(char *test_dir) {
    struct dirent *de;
    char buf[256];
    DIR *dir = opendir(test_dir);

    EXIT_WHEN(!dir, test_dir, "opendir")

    while ((de = readdir(dir)) != NULL) {
        if (de->d_name[0] == '.')
            continue;

        sprintf(buf, "%s/%s", test_dir, de->d_name);
        EXIT_WHEN(unlink(buf) < 0, buf, "unlink");
    }

    EXIT_WHEN(closedir(dir) < 0, test_dir, "closedir");
#ifndef MSDOS
    EXIT_WHEN(chdir("..") < 0, "..", "chdir");
#endif
    EXIT_WHEN(rmdir(test_dir) < 0, test_dir, "rmdir");
}

PRIVATE int run_loaded(int bytecode_mode) {
    int restart_code;
    int fail = 0;

    restart_code = setjmp(RESTART);

    if (restart_code == 0 || restart_code == RUN) {
        if (bytecode_mode) {
            if (runfilename) {
                prog_load(runfilename);
                prog_structure_scan();
                mem_free(runfilename);
                runfilename = NULL;
            }

            bytecode_compiler();
            bytecode_run();
        } else
            prog_run();
    }
    else if (restart_code != PROG_END) {
        fprintf(stderr, "Unexpected restart code: %d\n", restart_code);
        fail = 1;
    }

    return fail;
}

PRIVATE int run_test(char *filename, struct test_report *report) {
    int fail = 0;
    double started;
    const char *name = base_name(filename);

    report->name = strdup(name);
    EXIT_WHEN(!report->name, "strdup", name);
    report->run_seconds = 0;
    report->crun_seconds = 0;
    report->run_fail = 0;
    report->crun_fail = 0;
    report->skipped = 0;

    if (skip_run_name(filename)) {
        printf("Skipping %s (procedure library)\n", filename);
        report->skipped = 1;
        return 0;
    }

    printf("Running %s\n", filename);
    prog_load(filename);
    do_list(NULL, 1, LONG_MAX);
    started = now_seconds();
    report->run_fail = run_loaded(0);
    report->run_seconds = now_seconds() - started;
    fail |= report->run_fail;

    prog_new();
    mem_freepool(PARSE_POOL);

    prog_load(filename);
    started = now_seconds();
    report->crun_fail = run_loaded(1);
    report->crun_seconds = now_seconds() - started;
    fail |= report->crun_fail;

    prog_new();
    mem_freepool(PARSE_POOL);

    return fail;
}

PRIVATE int cmp_test_names(const void *a, const void *b) {
    const char *name_a = *(const char *const *) a;
    const char *name_b = *(const char *const *) b;

    return strcmp(name_a, name_b);
}

PRIVATE int run_all(char *test_dir) {
    DIR *dir = opendir(test_dir);
    struct dirent *de;
    char *dot;
    char buf[128];
    char **names = NULL;
    int nr_names = 0;
    int cap_names = 0;
    struct test_report *reports = NULL;
    int i;
    int fail = 0;

    puts("Running all test programs");
    EXIT_WHEN(!dir, test_dir, "opendir");

    while ((de = readdir(dir)) != NULL) {
        dot = strrchr(de->d_name, '.');

        if (dot == NULL || strcmp(dot, ".sq") != 0)
            continue;

        if (skip_run_name(de->d_name))
            continue;

        if (nr_names == cap_names) {
            char **new_names;

            cap_names = cap_names ? cap_names * 2 : 16;
            new_names = (char **) realloc(names, cap_names * sizeof(char *));
            EXIT_WHEN(!new_names, "realloc", "names");
            names = new_names;
        }

        names[nr_names] = strdup(de->d_name);
        EXIT_WHEN(!names[nr_names], "strdup", de->d_name);
        nr_names++;
    }

    EXIT_WHEN(closedir(dir) < 0, test_dir, "closedir");

    qsort(names, nr_names, sizeof(char *), cmp_test_names);
    reports = (struct test_report *) calloc(nr_names ? nr_names : 1,
                                            sizeof(struct test_report));
    EXIT_WHEN(!reports, "calloc", "reports");

    for (i = 0; i < nr_names; i++) {
        sprintf(buf, "%s/%s", test_dir, names[i]);
        fail |= run_test(buf, &reports[i]);
        free(names[i]);
    }

    print_report(reports, nr_names);
    free_reports(reports, nr_names);
    free(reports);
    free(names);

    return fail;
}

#ifdef MSDOS

PRIVATE char *mkdtemp(char *ignored_template) {
    static char tempdir[L_tmpnam];

    if (tmpnam(tempdir) < 0) {
        perror("tmpnam");
        exit(1);
    }

    EXIT_WHEN(mkdir(tempdir) < 0, tempdir, "mkdir");

    return tempdir;
}

#endif

PUBLIC int main(int argc, char *argv[]) {
    int fail = 0;
    int i;
    struct test_report *reports = NULL;
    char test_dir_template[] = "/tmp/tmpdir.XXXXXXXX";
    char *test_dir = mkdtemp(test_dir_template);
    char *input_dir;

    if (argc <= 1) {
        fputs("Please provide directory with test programs as an argument\n", stderr);
        exit(1);
    }

    input_dir = argv[1];
    EXIT_WHEN(!test_dir, "", "mkdtemp");
    sys_init();
    mem_init();
    copyright = "(c) Copyright 1992-2024  Jos Visser <josvisser66@gmail.com>";
    curenv = env_new("tests");
    comal_testing = 1;
    /*
        curenv->trace = 1;
        comal_debug = 1;
    */

    save_all(input_dir, test_dir);

    if (argc > 2) {
        reports = (struct test_report *) calloc(argc - 2,
                                                sizeof(struct test_report));
        EXIT_WHEN(!reports, "calloc", "reports");

        for (i = 2; i < argc; i++)
            fail |= run_test(argv[i], &reports[i - 2]);

        print_report(reports, argc - 2);
        free_reports(reports, argc - 2);
        free(reports);

        free_skip_names();
        remove_test_dir(test_dir);
        return fail;
    }

    EXIT_WHEN(chdir(test_dir) < 0, test_dir, "chdir");
    fail = run_all(".");
    free_skip_names();
    remove_test_dir(test_dir);

    return fail;
}

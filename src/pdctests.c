/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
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
#include "pdccloop.h"
#include "pdcext.h"

#ifdef MSDOS
#include <io.h>
#else
#include <unistd.h>
#include <sys/time.h>
#endif

#include <dirent.h>
#include <ctype.h>
#include <fcntl.h>
#include <time.h>

#define EXIT_WHEN(b, t, f) if (b) { \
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

struct diff_report {
    char *name;
    int run_fail;
    int run_error;
    long run_error_line;
    int crun_fail;
    int crun_error;
    long crun_error_line;
    int output_match;
    int error_match;
    int skipped;
};

struct bench_report {
    const char *mode;
    int iterations;
    int failures;
    double total_seconds;
    double min_seconds;
    double max_seconds;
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

PRIVATE int skip_diff_name(const char *path) {
    const char *name = base_name(path);
    static const char *nondeterministic[] = {
            "end1.sq",
            "eof()1.sq",
            "random1.sq",
            "selin1.sq",
            "selout1.sq",
            "sysinout.sq",
            "write1.sq"
    };
    size_t i;

    if (skip_run_name(path))
        return 1;

    for (i = 0; i < sizeof(nondeterministic) / sizeof(nondeterministic[0]); i++)
        if (strcmp(name, nondeterministic[i]) == 0)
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

PRIVATE int has_suffix_ci(const char *name, const char *suffix) {
    long name_len = (long) strlen(name);
    long suffix_len = (long) strlen(suffix);

    if (suffix_len > name_len)
        return 0;

    return strcasecmp(name + name_len - suffix_len, suffix) == 0;
}

PRIVATE void sanitize_name(const char *name, char *safe, int safe_size) {
    int i = 0;

    while (*name && i < safe_size - 1) {
        if (isalnum((unsigned char) *name) || *name == '.' ||
            *name == '_' || *name == '-')
            safe[i++] = *name;
        else
            safe[i++] = '_';

        name++;
    }

    safe[i] = '\0';
}

PRIVATE void resolve_diff_test_filename(const char *arg, const char *test_dir,
                                        char *out_path, int out_size) {
    const char *name = base_name(arg);
    char sq_name[256];
    char *dot;

    if (strchr(arg, '/') && has_suffix_ci(arg, ".sq")) {
        EXIT_WHEN((int) strlen(arg) >= out_size, "filename-too-long", arg);
        strcpy(out_path, arg);
        return;
    }

    EXIT_WHEN((int) strlen(name) >= (int) sizeof(sq_name), "name-too-long",
              name);
    strcpy(sq_name, name);
    dot = strrchr(sq_name, '.');

    if (dot && (strcasecmp(dot, ".lst") == 0 || strcasecmp(dot, ".prl") == 0
                || strcasecmp(dot, ".sq") == 0))
        strcpy(dot, ".sq");
    else
        strcat(sq_name, ".sq");

    EXIT_WHEN((int) (strlen(test_dir) + strlen(sq_name) + 2) >= out_size,
              "filename-too-long", sq_name);
    sprintf(out_path, "%s/%s", test_dir, sq_name);
}

PRIVATE char *read_whole_file(const char *filename) {
    FILE *fp;
    char *buf;
    long size;
    size_t read_size;

    fp = fopen(filename, "rb");
    EXIT_WHEN(!fp, "fopen", filename);
    EXIT_WHEN(fseek(fp, 0, SEEK_END) < 0, "fseek", filename);

    size = ftell(fp);
    EXIT_WHEN(size < 0, "ftell", filename);
    EXIT_WHEN(fseek(fp, 0, SEEK_SET) < 0, "fseek", filename);

    buf = (char *) malloc((size_t) size + 1);
    EXIT_WHEN(!buf, "malloc", filename);

    read_size = fread(buf, 1, (size_t) size, fp);

    if (read_size != (size_t) size) {
        free(buf);
        fclose(fp);
        EXIT_WHEN(1, "fread", filename);
    }

    buf[size] = '\0';
    EXIT_WHEN(fclose(fp) < 0, "fclose", filename);

    return buf;
}

PRIVATE int line_is_compile_banner(const char *line, long len) {
    char *tmp;
    int is_compile_line;

    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
        len--;

    if (len < 10)
        return 0;

    tmp = (char *) malloc((size_t) len + 1);
    EXIT_WHEN(!tmp, "malloc", "compile-line");
    memcpy(tmp, line, (size_t) len);
    tmp[len] = '\0';

    is_compile_line =
            strncmp(tmp, "Compiled ", 9) == 0 &&
            strstr(tmp, " into ") != NULL &&
            strstr(tmp, " instruction") != NULL &&
            strstr(tmp, " bytes)") != NULL;

    free(tmp);
    return is_compile_line;
}

PRIVATE char *normalize_diff_output(const char *input) {
    long input_len = (long) strlen(input);
    char *normalized = (char *) malloc((size_t) input_len + 1);
    char *dst = normalized;
    const char *walk = input;

    EXIT_WHEN(!normalized, "malloc", "normalize-output");

    while (*walk) {
        const char *line_start = walk;
        long line_len;

        while (*walk && *walk != '\n')
            walk++;

        if (*walk == '\n')
            walk++;

        line_len = (long) (walk - line_start);

        if (!line_is_compile_banner(line_start, line_len)) {
            memcpy(dst, line_start, (size_t) line_len);
            dst += line_len;
        }
    }

    *dst = '\0';
    return normalized;
}

PRIVATE void cleanup_capture_dir(const char *capture_dir) {
    DIR *dir;
    struct dirent *de;
    char buf[PATH_MAX];

    dir = opendir(capture_dir);
    EXIT_WHEN(!dir, "opendir", capture_dir);

    while ((de = readdir(dir)) != NULL) {
        if (de->d_name[0] == '.')
            continue;

        EXIT_WHEN((int) (strlen(capture_dir) + strlen(de->d_name) + 2)
                  >= (int) sizeof(buf), "filename-too-long", de->d_name);
        sprintf(buf, "%s/%s", capture_dir, de->d_name);
        EXIT_WHEN(unlink(buf) < 0, "unlink", buf);
    }

    EXIT_WHEN(closedir(dir) < 0, "closedir", capture_dir);
    EXIT_WHEN(rmdir(capture_dir) < 0, "rmdir", capture_dir);
}

PRIVATE int parse_positive_int(const char *text, int *out) {
    char *end;
    long value = strtol(text, &end, 10);

    if (!text || !*text || *end || value <= 0 || value > 100000)
        return 0;

    *out = (int) value;
    return 1;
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

PRIVATE void save_bigstr_bench(char *input_dir, char *test_dir) {
    struct dirent *de;
    char *dot;
    char *dot2;
    char buf[256];
    char sqname[256];
    int found_bigstr = 0;
    DIR *dir = opendir(input_dir);

    puts("Entering and saving benchmark programs");
    EXIT_WHEN(!dir, "opendir", input_dir);

    while ((de = readdir(dir)) != NULL) {
        dot = strrchr(de->d_name, '.');

        if (dot == NULL || (strcasecmp(dot, ".prl") != 0 &&
                            strcasecmp(dot, ".lst") != 0))
            continue;

        if (strcasecmp(dot, ".lst") == 0 &&
            strcasecmp(de->d_name, "bigstr.lst") != 0)
            continue;

        sprintf(buf, "%s/%s", input_dir, de->d_name);
        puts(buf);
        do_enter(buf);

        strcpy(sqname, de->d_name);
        dot2 = strrchr(sqname, '.');
        strcpy(dot2, ".sq");

        if (strcasecmp(dot, ".prl") == 0)
            add_skip_name(sqname);
        else
            found_bigstr = 1;

        sprintf(buf, "%s/%s", test_dir, de->d_name);
        dot = strrchr(buf, '.');
        strcpy(dot, ".sq");
        puts(buf);
        sqash_2file(buf);
        prog_new();
        mem_freepool(PARSE_POOL);
    }

    EXIT_WHEN(closedir(dir) < 0, "closedir", input_dir);

    if (!found_bigstr) {
        fprintf(stderr, "Could not find bigstr.lst in %s\n", input_dir);
        exit(1);
    }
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

/* Strict runs exercise the exact bytes written by CSAVE. Destroy both
 * compiler output and parsed source before loading the saved image. */
PRIVATE void reload_image(void) {
    const char *path = "strict.ocb";
    unsigned long size = curenv->bytecode_size;
    FILE *file;
    bytecode_save(path);
    prog_new();
    file = fopen(path, "rb");
    EXIT_WHEN(!file, "fopen", path);
    curenv->bytecode_data = malloc(size);
    EXIT_WHEN(!curenv->bytecode_data, "malloc", path);
    EXIT_WHEN(fread(curenv->bytecode_data, 1, size, file) != size || fgetc(file) != EOF,
              "invalid CSAVE size", path);
    curenv->bytecode_size = size;
    EXIT_WHEN(fclose(file) || unlink(path), "remove test image", path);
}

PRIVATE int run_loaded(int bytecode_mode, int *restart_code_out,
                       double *compile_seconds_out) {
    int restart_code;
    int fail = 0;
    double compile_seconds = 0.0;
    double started;
    jmp_buf saved_errbuf;
    int errcode;

    /* A RESTART longjmp (for END/RUN/STOP) can bypass ERRBUF restoration in
     * lower layers; isolate each harness run from stale error jump targets. */
    memcpy(saved_errbuf, ERRBUF, sizeof(ERRBUF));
    curenv->error = 0;

    errcode = setjmp(ERRBUF);

    if (errcode != 0) {
        fail = 1;
        if (restart_code_out)
            *restart_code_out = 0;
        if (compile_seconds_out)
            *compile_seconds_out = compile_seconds;
        memcpy(ERRBUF, saved_errbuf, sizeof(ERRBUF));
        return fail;
    }

    restart_code = setjmp(RESTART);

    if (restart_code_out)
        *restart_code_out = restart_code;

    if (restart_code == 0 || restart_code == RUN) {
        if (bytecode_mode) {
            if (runfilename) {
                prog_load(runfilename);
                prog_structure_scan();
                mem_free(runfilename);
                runfilename = NULL;
            }

            started = now_seconds();
            bytecode_compiler();
            compile_seconds += now_seconds() - started;
            if (bytecode_stats)
                reload_image();
            bytecode_run();
            /* Use the same command path as the prompt. Strict programs get
             * an automatic CON, ordinary tests supply commands via SYSIN. */
            while (curenv->vm && curenv->running == HALTED) {
                jmp_buf command_errbuf;
                char input[MAX_LINELEN] = "con";
                if (!bytecode_stats && !ext_get(MSG_DIALOG, input, sizeof(input), NULL)) {
                    fail = 1;
                    break;
                }
                memcpy(command_errbuf, ERRBUF, sizeof(ERRBUF));
                process_comal_line(crunch_line(input));
                memcpy(ERRBUF, command_errbuf, sizeof(ERRBUF));
            }
        } else
            prog_run();
    }
    else if (restart_code != PROG_END) {
        fprintf(stderr, "Unexpected restart code: %d\n", restart_code);
        fail = 1;
    }

    if (compile_seconds_out)
        *compile_seconds_out = compile_seconds;

    memcpy(ERRBUF, saved_errbuf, sizeof(ERRBUF));

    return fail;
}

PRIVATE int run_test(char *filename, struct test_report *report) {
    int fail = 0;
    double started;
    double compile_seconds;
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
    report->run_fail = run_loaded(0, NULL, &compile_seconds);
    report->run_seconds = now_seconds() - started - compile_seconds;
    if (report->run_seconds < 0.0)
        report->run_seconds = 0.0;
    fail |= report->run_fail;

    prog_new();
    mem_freepool(PARSE_POOL);

    prog_load(filename);
    started = now_seconds();
    report->crun_fail = run_loaded(1, NULL, &compile_seconds);
    report->crun_seconds = now_seconds() - started - compile_seconds;
    if (report->crun_seconds < 0.0)
        report->crun_seconds = 0.0;
    fail |= report->crun_fail;

    prog_new();
    mem_freepool(PARSE_POOL);

    return fail;
}

PRIVATE void bench_report_init(struct bench_report *report,
                               const char *mode, int iterations) {
    report->mode = mode;
    report->iterations = iterations;
    report->failures = 0;
    report->total_seconds = 0.0;
    report->min_seconds = -1.0;
    report->max_seconds = 0.0;
}

PRIVATE void bench_report_add(struct bench_report *report, double seconds,
                              int failed) {
    report->total_seconds += seconds;

    if (report->min_seconds < 0.0 || seconds < report->min_seconds)
        report->min_seconds = seconds;

    if (seconds > report->max_seconds)
        report->max_seconds = seconds;

    if (failed)
        report->failures++;
}

PRIVATE int run_benchmark_mode(char *filename, int bytecode_mode,
                               int iterations, struct bench_report *report) {
    int fail = 0;
    int i;

    for (i = 0; i < iterations; i++) {
        double started = now_seconds();
        double compile_seconds = 0.0;
        double measured_seconds;
        int run_fail;

        prog_load(filename);
        run_fail = run_loaded(bytecode_mode, NULL, &compile_seconds);
        measured_seconds = now_seconds() - started - compile_seconds;
        if (measured_seconds < 0.0)
            measured_seconds = 0.0;
        bench_report_add(report, measured_seconds, run_fail);

        if (run_fail)
            fail = 1;

        prog_new();
        mem_freepool(PARSE_POOL);
    }

    return fail;
}

PRIVATE void print_bigstr_bench_report(const char *test_name,
                                       struct bench_report *run_report,
                                       struct bench_report *crun_report) {
    double run_avg = run_report->total_seconds / run_report->iterations;
    double crun_avg = crun_report->total_seconds / crun_report->iterations;

    puts("");
    printf("Benchmark report for %s (%d iterations)\n",
           test_name, run_report->iterations);
    puts("Mode      AVG (s)    MIN (s)    MAX (s)   FAIL");
    puts("------------------------------------------------");
    printf("%-6s %10.3f %10.3f %10.3f %6d\n",
           run_report->mode,
           run_avg,
           run_report->min_seconds,
           run_report->max_seconds,
           run_report->failures);
    printf("%-6s %10.3f %10.3f %10.3f %6d\n",
           crun_report->mode,
           crun_avg,
           crun_report->min_seconds,
           crun_report->max_seconds,
           crun_report->failures);

    if (run_avg > 0.0)
        printf("CRUN/RUN average ratio: %.3f\n", crun_avg / run_avg);
}

PRIVATE int run_bigstr_benchmark(char *test_dir, int iterations) {
    char filename[PATH_MAX];
    struct bench_report run_report;
    struct bench_report crun_report;
    int fail = 0;

    resolve_diff_test_filename("bigstr.lst", test_dir, filename,
                               sizeof(filename));
    bench_report_init(&run_report, "RUN", iterations);
    bench_report_init(&crun_report, "CRUN", iterations);

    printf("Benchmarking %s\n", filename);
    fail |= run_benchmark_mode(filename, 0, iterations, &run_report);
    fail |= run_benchmark_mode(filename, 1, iterations, &crun_report);

    print_bigstr_bench_report(base_name(filename), &run_report, &crun_report);
    return fail;
}

PRIVATE int capture_test_run(char *filename, int bytecode_mode,
                             char *capture_file, int *run_fail,
                             int *error_code, long *error_line) {
    int saved_stdout;
    int saved_stderr;
    int output_fd;
    int fail;

    fflush(stdout);
    fflush(stderr);

    saved_stdout = dup(1);
    EXIT_WHEN(saved_stdout < 0, "dup", "stdout");

    saved_stderr = dup(2);
    EXIT_WHEN(saved_stderr < 0, "dup", "stderr");

    output_fd = open(capture_file, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    EXIT_WHEN(output_fd < 0, "open", capture_file);

    EXIT_WHEN(dup2(output_fd, 1) < 0, "dup2", "stdout");
    EXIT_WHEN(dup2(output_fd, 2) < 0, "dup2", "stderr");
    EXIT_WHEN(close(output_fd) < 0, "close", capture_file);

    prog_load(filename);
    fail = run_loaded(bytecode_mode, NULL, NULL);

    if (run_fail)
        *run_fail = fail;
    if (error_code)
        *error_code = curenv->lasterr;
    if (error_line)
        *error_line = curenv->lasterrline;

    prog_new();
    mem_freepool(PARSE_POOL);

    fflush(stdout);
    fflush(stderr);

    EXIT_WHEN(dup2(saved_stdout, 1) < 0, "dup2", "restore-stdout");
    EXIT_WHEN(dup2(saved_stderr, 2) < 0, "dup2", "restore-stderr");
    EXIT_WHEN(close(saved_stdout) < 0, "close", "saved-stdout");
    EXIT_WHEN(close(saved_stderr) < 0, "close", "saved-stderr");

    return fail;
}

PRIVATE void free_diff_reports(struct diff_report *reports, int nr_reports) {
    int i;

    for (i = 0; i < nr_reports; i++)
        free(reports[i].name);
}

PRIVATE void print_diff_report(struct diff_report *reports, int nr_reports) {
    int i;

    puts("");
    puts("Deterministic RUN/CRUN differential report");
    puts("Test                      OUTPUT   ERRORS   RESULT");
    puts("--------------------------------------------------");

    for (i = 0; i < nr_reports; i++) {
        if (reports[i].skipped) {
            printf("%-24s %8s %8s %8s\n",
                   reports[i].name, "SKIP", "SKIP", "SKIP");
        } else {
            printf("%-24s %8s %8s %8s\n",
                   reports[i].name,
                   reports[i].output_match ? "MATCH" : "DIFF",
                   reports[i].error_match ? "MATCH" : "DIFF",
                   (reports[i].output_match && reports[i].error_match) ?
                   "OK" : "FAIL");
        }
    }
}

PRIVATE int run_diff_test(char *filename, char *capture_dir,
                          struct diff_report *report) {
    char safe_name[128];
    char run_capture[PATH_MAX];
    char crun_capture[PATH_MAX];
    char *run_raw;
    char *crun_raw;
    char *run_norm;
    char *crun_norm;
    int fail = 0;
    const char *name = base_name(filename);

    report->name = strdup(name);
    EXIT_WHEN(!report->name, "strdup", name);
    report->run_fail = 0;
    report->run_error = 0;
    report->run_error_line = 0;
    report->crun_fail = 0;
    report->crun_error = 0;
    report->crun_error_line = 0;
    report->output_match = 1;
    report->error_match = 1;
    report->skipped = 0;

    if (skip_diff_name(filename)) {
        report->skipped = 1;
        return 0;
    }

    sanitize_name(report->name, safe_name, sizeof(safe_name));

    if (safe_name[0] == '\0')
        strcpy(safe_name, "test");

    EXIT_WHEN((int) (strlen(capture_dir) + strlen(safe_name) + 12)
              >= (int) sizeof(run_capture), "filename-too-long", safe_name);
    EXIT_WHEN((int) (strlen(capture_dir) + strlen(safe_name) + 13)
              >= (int) sizeof(crun_capture), "filename-too-long", safe_name);
    sprintf(run_capture, "%s/%s.run.txt", capture_dir, safe_name);
    sprintf(crun_capture, "%s/%s.crun.txt", capture_dir, safe_name);

    capture_test_run(filename, 0, run_capture,
                     &report->run_fail, &report->run_error,
                     &report->run_error_line);
    capture_test_run(filename, 1, crun_capture,
                     &report->crun_fail, &report->crun_error,
                     &report->crun_error_line);

    run_raw = read_whole_file(run_capture);
    crun_raw = read_whole_file(crun_capture);
    run_norm = normalize_diff_output(run_raw);
    crun_norm = normalize_diff_output(crun_raw);

    report->output_match = strcmp(run_norm, crun_norm) == 0;
    report->error_match =
            report->run_fail == report->crun_fail &&
            report->run_error == report->crun_error &&
            report->run_error_line == report->crun_error_line;

    if (!report->output_match || !report->error_match)
        fail = 1;

    free(run_raw);
    free(crun_raw);
    free(run_norm);
    free(crun_norm);

    return fail;
}

/* Inject one escape while masked and one after TRAP ESC+. */
PRIVATE int escape_phase;

PRIVATE int test_escape(void) {
    if ((escape_phase == 0 && !curenv->escallowed) ||
        (escape_phase == 1 && curenv->escallowed)) {
        escape_phase++;
        return 1;
    }
    return 0;
}

/* Run only the compiled program so recursion tests can exceed the C stack.
 * Sample depths before the VM's final cleanup, including on a failed run. */
PRIVATE int run_vm_only(char *test_dir, int argc, char *argv[]) {
    int i, fail = 0;
    char old_cwd[PATH_MAX];
    int inject = strcmp(argv[3], "--escape") == 0;

    if (inject && argc < 5) {
        fputs("Please specify a program for --escape\n", stderr);
        return 1;
    }

    EXIT_WHEN(!getcwd(old_cwd, sizeof(old_cwd)), "getcwd", "run_vm_only");
    EXIT_WHEN(chdir(test_dir) < 0, test_dir, "chdir");
    for (i = 3 + inject; i < argc; i++) {
        struct bc_run_stats stats = {0};
        char filename[PATH_MAX];
        int failed;

        resolve_diff_test_filename(argv[i], test_dir, filename, sizeof(filename));
        prog_load(filename);
        if (inject) {
            escape_phase = 0;
            stats.poll_escape = test_escape;
        }
        bytecode_stats = &stats;
        failed = run_loaded(1, NULL, NULL);
        bytecode_stats = NULL;
        if (inject)
            failed |= escape_phase != 2 || stats.escapes != 1;
        failed |= curenv->vm != NULL || curenv->running == HALTED;
        failed |= !stats.halted || stats.exec_line || stats.exec_call || stats.calc_exp
                  || stats.final_values || stats.final_frames || stats.final_traps;
        printf("%s %s calls=%lu returns=%lu peak=%lu values=%lu frames=%lu traps=%lu "
               "exec_line=%lu exec_call=%lu calc_exp=%lu stops=%lu escapes=%lu chains=%lu "
               "name_reads=%lu indirect=%lu links=%lu\n",
               argv[i], failed ? "FAIL" : "OK", stats.calls, stats.returns,
               stats.peak_frames, stats.final_values, stats.final_frames,
               stats.final_traps, stats.exec_line, stats.exec_call, stats.calc_exp,
               stats.stops, stats.escapes, stats.chains, stats.name_reads, stats.indirect_calls, stats.links);
        fail |= failed;
        prog_new();
        mem_freepool(PARSE_POOL);
    }
    EXIT_WHEN(chdir(old_cwd) < 0, old_cwd, "chdir");
    return fail;
}

PRIVATE int run_diff_selected(char *test_dir, int argc, char *argv[],
                              int first_arg) {
    struct diff_report *reports;
    char capture_dir_template[] = "/tmp/oc-diff.XXXXXXXX";
    char *capture_dir;
    char old_cwd[PATH_MAX];
    int nr_reports = argc - first_arg;
    int fail = 0;
    int i;

    reports = (struct diff_report *) calloc(nr_reports ? nr_reports : 1,
                                            sizeof(struct diff_report));
    EXIT_WHEN(!reports, "calloc", "diff reports");

    capture_dir = mkdtemp(capture_dir_template);
    EXIT_WHEN(!capture_dir, "mkdtemp", "diff");
    EXIT_WHEN(!getcwd(old_cwd, sizeof(old_cwd)), "getcwd", "run_diff_selected");
    EXIT_WHEN(chdir(test_dir) < 0, test_dir, "chdir");

    for (i = first_arg; i < argc; i++) {
        char filename[PATH_MAX];

        resolve_diff_test_filename(argv[i], test_dir, filename,
                                   sizeof(filename));
        fail |= run_diff_test(filename, capture_dir,
                              &reports[i - first_arg]);
    }

    EXIT_WHEN(chdir(old_cwd) < 0, old_cwd, "chdir");

    print_diff_report(reports, nr_reports);

    if (fail)
        printf("Captured RUN/CRUN output files kept in %s\n", capture_dir);
    else
        cleanup_capture_dir(capture_dir);

    free_diff_reports(reports, nr_reports);
    free(reports);

    return fail;
}

PRIVATE int cmp_test_names(const void *a, const void *b) {
    const char *name_a = *(const char *const *) a;
    const char *name_b = *(const char *const *) b;

    return strcmp(name_a, name_b);
}

PRIVATE void collect_test_names(char *test_dir, char ***names_out,
                                int *nr_names_out) {
    DIR *dir = opendir(test_dir);
    struct dirent *de;
    char *dot;
    char **names = NULL;
    int nr_names = 0;
    int cap_names = 0;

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
    *names_out = names;
    *nr_names_out = nr_names;
}

PRIVATE int run_all(char *test_dir) {
    char buf[128];
    char **names = NULL;
    int nr_names = 0;
    struct test_report *reports = NULL;
    int i;
    int fail = 0;

    puts("Running all test programs");
    collect_test_names(test_dir, &names, &nr_names);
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

PRIVATE int run_diff_all(char *test_dir) {
    struct diff_report *reports;
    char capture_dir_template[] = "/tmp/oc-diff.XXXXXXXX";
    char *capture_dir;
    char old_cwd[PATH_MAX];
    char **names = NULL;
    int nr_names = 0;
    int fail = 0;
    int i;

    collect_test_names(test_dir, &names, &nr_names);
    reports = (struct diff_report *) calloc(nr_names ? nr_names : 1,
                                            sizeof(struct diff_report));
    EXIT_WHEN(!reports, "calloc", "diff reports");

    capture_dir = mkdtemp(capture_dir_template);
    EXIT_WHEN(!capture_dir, "mkdtemp", "diff");
    EXIT_WHEN(!getcwd(old_cwd, sizeof(old_cwd)), "getcwd", "run_diff_all");
    EXIT_WHEN(chdir(test_dir) < 0, test_dir, "chdir");

    for (i = 0; i < nr_names; i++) {
        char filename[PATH_MAX];

        sprintf(filename, "%s/%s", test_dir, names[i]);
        fail |= run_diff_test(filename, capture_dir, &reports[i]);
        free(names[i]);
    }

    EXIT_WHEN(chdir(old_cwd) < 0, old_cwd, "chdir");

    print_diff_report(reports, nr_names);

    if (fail)
        printf("Captured RUN/CRUN output files kept in %s\n", capture_dir);
    else
        cleanup_capture_dir(capture_dir);

    free_diff_reports(reports, nr_names);
    free(reports);
    free(names);

    return fail;
}

PRIVATE int run_asan_repeat(char *test_dir, int iterations) {
    int i;
    int fail = 0;

    puts("Running repeated ASan validation passes");

    for (i = 0; i < iterations; i++) {
        printf("\nASan pass %d/%d\n", i + 1, iterations);
        fail |= run_all(test_dir);

        if (fail)
            break;
    }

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
    int vm_only = 0;
    int diff_mode = 0;
    int diff_all_mode = 0;
    int asan_repeat_mode = 0;
    int asan_repeat_iterations = 3;
    int bench_mode = 0;
    int bench_iterations = 5;
    int first_arg = 2;
    struct test_report *reports = NULL;
    char test_dir_template[] = "/tmp/tmpdir.XXXXXXXX";
    char *test_dir = mkdtemp(test_dir_template);
    char *input_dir;

    if (argc <= 1) {
        fputs("Please provide directory with test programs as an argument\n", stderr);
        exit(1);
    }

    input_dir = argv[1];

    if (argc > 2 && strcmp(argv[2], "--vm-only") == 0) {
        if (argc < 4) {
            fputs("Usage: opencomal_tests <dir> --vm-only [--escape] <test> ...\n", stderr);
            return 1;
        }
        vm_only = 1;
    } else if (argc > 2 && strcmp(argv[2], "--diff") == 0) {
        diff_mode = 1;
        first_arg = 3;

        if (argc <= first_arg) {
            fputs("Please provide selected tests after --diff\n", stderr);
            exit(1);
        }
    } else if (argc > 2 && strcmp(argv[2], "--diff-all") == 0) {
        diff_mode = 1;
        diff_all_mode = 1;
        first_arg = 3;

        if (argc > first_arg) {
            fputs("Usage: opencomal_tests <dir> --diff-all\n", stderr);
            exit(1);
        }
    } else if (argc > 2 && strcmp(argv[2], "--bench-bigstr") == 0) {
        bench_mode = 1;
        first_arg = 3;

        if (argc > 4) {
            fputs("Usage: opencomal_tests <dir> --bench-bigstr [iterations]\n",
                  stderr);
            exit(1);
        }

        if (argc == 4 &&
            !parse_positive_int(argv[3], &bench_iterations)) {
            fputs("Iterations must be a positive integer\n", stderr);
            exit(1);
        }
    } else if (argc > 2 && strcmp(argv[2], "--asan-repeat") == 0) {
        asan_repeat_mode = 1;
        first_arg = 3;

        if (argc > 4) {
            fputs("Usage: opencomal_tests <dir> --asan-repeat [iterations]\n",
                  stderr);
            exit(1);
        }

        if (argc == 4 &&
            !parse_positive_int(argv[3], &asan_repeat_iterations)) {
            fputs("Iterations must be a positive integer\n", stderr);
            exit(1);
        }
    }

    EXIT_WHEN(!test_dir, "", "mkdtemp");
    sys_init();
    mem_init();
    copyright = "(c) Copyright 1992-2026  Jos Visser <josvisser66@gmail.com>";
    curenv = env_new("tests");
    comal_testing = 1;
    /*
        curenv->trace = 1;
        comal_debug = 1;
    */

    if (bench_mode)
        save_bigstr_bench(input_dir, test_dir);
    else
        save_all(input_dir, test_dir);

    if (bench_mode) {
        fail = run_bigstr_benchmark(test_dir, bench_iterations);
        free_skip_names();
        remove_test_dir(test_dir);
        return fail;
    }

    if (vm_only) {
        fail = run_vm_only(test_dir, argc, argv);
        free_skip_names();
        remove_test_dir(test_dir);
        return fail;
    }

    if (diff_mode) {
        if (diff_all_mode)
            fail = run_diff_all(test_dir);
        else
            fail = run_diff_selected(test_dir, argc, argv, first_arg);
        free_skip_names();
        remove_test_dir(test_dir);
        return fail;
    }

    if (asan_repeat_mode) {
        EXIT_WHEN(chdir(test_dir) < 0, test_dir, "chdir");
        fail = run_asan_repeat(".", asan_repeat_iterations);
        free_skip_names();
        remove_test_dir(test_dir);
        return fail;
    }

    if (argc > first_arg) {
        reports = (struct test_report *) calloc(argc - first_arg,
                                                sizeof(struct test_report));
        EXIT_WHEN(!reports, "calloc", "reports");

        for (i = first_arg; i < argc; i++)
            fail |= run_test(argv[i], &reports[i - first_arg]);

        print_report(reports, argc - first_arg);
        free_reports(reports, argc - first_arg);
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

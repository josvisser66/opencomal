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
#include "pdcprogram.h"
#include "pdccloop.h"
#include "pdcext.h"
#include "pdcmisc.h"
#include "pdctestmem.h"
#include "version.h"

#include <errno.h>
#include <sys/stat.h>
#include <sys/wait.h>

#ifdef MSDOS
#include <io.h>
#else
#include <unistd.h>
#include <sys/time.h>
#endif

#include <dirent.h>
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

long test_vm_blocks;
PRIVATE const char *fixture_dir;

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
    struct timespec ts;

    EXIT_WHEN(clock_gettime(CLOCK_MONOTONIC, &ts), "clock_gettime", "timer");
    return (double) ts.tv_sec + (double) ts.tv_nsec / 1000000000.0;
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

/* Staged programs are loaded from the child's own directory. Preserve the
 * option to load an explicit external .sq path relative to the caller. */
PRIVATE void resolve_test_filename(const char *arg, char *out) {
    const char *name = base_name(arg);
    const char *dot = strrchr(name, '.');
    int stem = strlen(name);

    if (strchr(arg, '/') && has_suffix_ci(arg, ".sq")) {
        EXIT_WHEN(!realpath(arg, out), "realpath", arg);
        return;
    }
    if (dot && (!strcasecmp(dot, ".lst") || !strcasecmp(dot, ".prl") ||
                !strcasecmp(dot, ".sq")))
        stem = dot - name;
    EXIT_WHEN(snprintf(out, PATH_MAX, "%.*s.sq", stem, name) >= PATH_MAX,
              "filename-too-long", name);
}

PRIVATE int files_equal(const char *a, const char *b) {
    FILE *left = fopen(a, "rb"), *right = fopen(b, "rb");
    int x, y;
    EXIT_WHEN(!left || !right, "fopen", a);
    do {
        x = fgetc(left);
        y = fgetc(right);
    } while (x == y && x != EOF);
    EXIT_WHEN(ferror(left) || ferror(right), "read", a);
    EXIT_WHEN(fclose(left) || fclose(right), "fclose", a);
    return x == y;
}

PRIVATE void join_path(char *path, const char *dir, const char *name) {
    int n = snprintf(path, PATH_MAX, "%s/%s", dir, name);
    EXIT_WHEN(n < 0 || n >= PATH_MAX, "filename-too-long", name);
}

PRIVATE void remove_test_dir(const char *path) {
    DIR *dir = opendir(path);
    struct dirent *de;
    EXIT_WHEN(!dir, "opendir", path);

    while ((de = readdir(dir)) != NULL) {
        char buf[PATH_MAX];
        struct stat st;
        if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, ".."))
            continue;
        join_path(buf, path, de->d_name);
        EXIT_WHEN(lstat(buf, &st), "lstat", buf);
        if (S_ISDIR(st.st_mode))
            remove_test_dir(buf);
        else
            EXIT_WHEN(unlink(buf), "unlink", buf);
    }
    EXIT_WHEN(closedir(dir), "closedir", path);
    EXIT_WHEN(rmdir(path), "rmdir", path);
}

PRIVATE int parse_positive_int(const char *text, int *out) {
    char *end;
    long value = strtol(text, &end, 10);

    if (!text || !*text || *end || value <= 0 || value > 100000)
        return 0;

    *out = (int) value;
    return 1;
}

/* Build one set of immutable programs and their external libraries.
 * A failed ENTER must not silently leave us testing a partial listing. */
PRIVATE int save_all(const char *input_dir, int bigstr_only) {
    struct dirent *de;
    DIR *dir = opendir(input_dir);
    int programs = 0;
    EXIT_WHEN(!dir, "opendir", input_dir);
    puts("Entering and saving test programs");
    if (setjmp(RESTART)) {
        closedir(dir);
        return 1;
    }
    if (setjmp(ERRBUF)) {
        give_run_err(NULL);
        closedir(dir);
        return 1;
    }
    while ((de = readdir(dir)) != NULL) {
        char path[PATH_MAX], sqname[PATH_MAX];
        int library = has_suffix_ci(de->d_name, ".prl");
        if (!library && (!has_suffix_ci(de->d_name, ".lst") ||
                         (bigstr_only && strcasecmp(de->d_name, "bigstr.lst"))))
            continue;

        join_path(path, input_dir, de->d_name);
        puts(path);
        do_enter(path);
        if (comal_test_errors) {
            closedir(dir);
            return 1;
        }
        resolve_test_filename(de->d_name, sqname);
        if (library)
            add_skip_name(sqname);
        else
            programs++;
        join_path(path, fixture_dir, sqname);
        sqash_2file(path);
        prog_new();
        mem_freepool(PARSE_POOL);
    }
    EXIT_WHEN(closedir(dir), "closedir", input_dir);
    if (bigstr_only && !programs) {
        fprintf(stderr, "Could not find bigstr.lst in %s\n", input_dir);
        return 1;
    }
    return 0;
}

/* Strict runs exercise the exact bytes written by CSAVE. Destroy both
 * compiler output and parsed source before loading the saved image. */
PRIVATE void reload_image(void) {
    const char *path = "strict.ocb";
    bytecode_save(path, 0);
    prog_new();
    bytecode_load(path);
    EXIT_WHEN(unlink(path), "remove test image", path);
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

#define WARM_RUNS 1000
enum engine { INTERPRET, COMPILED, STRICT, ESCAPE, RETENTION, REPEATED, REUSE };

struct result {
    double seconds, compile_seconds;
    int status;
    int diagnostics;
    int error;
    long line;
};

/* Use the same pathname for DIR$ on both runs, but never reuse the
 * contents. A test may change, delete or create any of its local files. */
PRIVATE void prepare_work_dir(char *work) {
    struct dirent *de;
    DIR *dir = opendir(fixture_dir);
    EXIT_WHEN(!dir, "opendir", fixture_dir);
    join_path(work, fixture_dir, "work");
    EXIT_WHEN(mkdir(work, 0700), "mkdir", work);
    while ((de = readdir(dir)) != NULL) {
        char src[PATH_MAX], dst[PATH_MAX], buf[16384];
        FILE *in, *out;
        size_t n;
        if (!has_suffix_ci(de->d_name, ".sq"))
            continue;
        join_path(src, fixture_dir, de->d_name);
        join_path(dst, work, de->d_name);
        in = fopen(src, "rb");
        out = fopen(dst, "wb");
        EXIT_WHEN(!in || !out, "copy fixture", src);
        while ((n = fread(buf, 1, sizeof(buf), in)) > 0)
            EXIT_WHEN(fwrite(buf, 1, n, out) != n, "write", dst);
        EXIT_WHEN(ferror(in) || fclose(in) || fclose(out), "copy fixture", src);
    }
    EXIT_WHEN(closedir(dir), "closedir", fixture_dir);
}

/* process_comal_line installs its own ERRBUF for immediate commands. */
PRIVATE int prompt_command(char *input) {
    jmp_buf saved;
    int errors = comal_test_errors;
    int reject_con = curenv->running == CMDLOOP && !strcasecmp(input, "con");

    memcpy(saved, ERRBUF, sizeof(saved));
    process_comal_line(crunch_line(input));
    memcpy(ERRBUF, saved, sizeof(saved));
    if (reject_con)
        return comal_test_errors != errors + 1 || curenv->lasterr != CMD_ERR ||
               curenv->lasterrline != 0;
    return comal_test_errors != errors;
}

PRIVATE int drive_vm(enum engine mode) {
    long pool = 0, misc = 0, blocks = 0;
    int stops = 0;

    bytecode_run();
    while (curenv->vm && curenv->running == HALTED) {
        char input[MAX_LINELEN] = "con";
        if (mode == RETENTION) {
            /* Measure at the same STOP after warmup and after the loop. */
            if (++stops == 1) {
                pool = mem_pool_size(RUN_POOL);
                misc = mem_pool_size(MISC_POOL);
                blocks = test_vm_blocks;
            } else if (mem_pool_size(RUN_POOL) > pool || mem_pool_size(MISC_POOL) > misc ||
                       test_vm_blocks > blocks) {
                fprintf(stderr, "Retained after errors: %+ld RUN_POOL bytes, "
                        "%+ld MISC_POOL bytes, %+ld VM blocks\n",
                        mem_pool_size(RUN_POOL) - pool, mem_pool_size(MISC_POOL) - misc,
                        test_vm_blocks - blocks);
                return 1;
            }
        }
        if (!bytecode_stats && !ext_get(MSG_DIALOG, input, sizeof(input), NULL)) {
            fputs("No prompt input after STOP\n", stderr);
            return 1;
        }
        if (prompt_command(input))
            return 1;
    }
    if (mode == RETENTION && stops != 2) {
        fprintf(stderr, "Expected two memory checkpoints, got %d\n", stops);
        return 1;
    }
    return curenv->vm || curenv->running != CMDLOOP;
}

/* Run an unchanged program from source, then from its saved image.
 * Keep a reference while comparing identity so an allocator cannot
 * accidentally reuse the same address for a recompiled program. */
PRIVATE int check_reuse(void) {
    unsigned long links = 0;
    int i;
    for (i = 0; i < 4; i++) {
        if (i == 2)
            reload_image();
        struct bc_program *before = i ? bc_retain_program(curenv->program) : NULL;
        long blocks = test_vm_blocks;
        int ok = (i == 3 ? bytecode_run() : prog_run());
        int reused = curenv->program == before && blocks == test_vm_blocks;
        bc_release_program(before);
        if (!i)
            links = bytecode_stats->links;
        if (!ok || !curenv->program || (i && !reused) ||
            curenv->program_from_source != (i < 2) || curenv->vm ||
            !bytecode_stats->halted || bytecode_stats->links != (i + 1) * links ||
            bytecode_stats->final_values || bytecode_stats->final_frames ||
            bytecode_stats->final_traps || comal_test_errors || curenv->error) {
            fprintf(stderr, "Program reuse check failed on run %d\n", i + 1);
            return 1;
        }
    }
    return 0;
}

PRIVATE int run_program(char *filename, enum engine mode, int list,
                        struct result *result) {
    int restart;
    char input[MAX_LINELEN];

    switch (setjmp(RESTART)) {
        case 0:        restart = 0; break;
        case RUN:      restart = RUN; break;
        case PROG_END: restart = PROG_END; break;
        default:
            fputs("Unexpected interpreter restart\n", stderr);
            return 1;
    }

    /* END and RUN can jump past the interpreter's ERRBUF restoration. */
    if (setjmp(ERRBUF)) {
        give_run_err(curenv->errline);
        return 1;
    }
    if (restart == 0) {
        prog_load(filename);
        /* LOAD restores indentation before source lines appear at STOP. */
        prog_structure_scan();
        if (list)
            do_list(NULL, 1, LONG_MAX);
        if (mode == REPEATED) {
            /* Time the normal RUN entry point in one process, excluding
             * file loading and the first (cold) compilation. */
            if (!freopen("/dev/null", "w", stdout) || !prog_run() || curenv->vm || comal_test_errors)
                return 1;
            double start = now_seconds();
            for (int i = 0; i < WARM_RUNS; i++)
                if (!prog_run() || curenv->vm || comal_test_errors)
                    return 1;
            result->seconds = (now_seconds() - start) / WARM_RUNS;
            return 0;
        }
        result->seconds = now_seconds();
    }

    if (restart != PROG_END) {
        if (mode == REUSE)
            return check_reuse();
        if (mode == INTERPRET)
            prog_run_recursive();
        else {
            double started = now_seconds();
            bytecode_compiler();
            result->compile_seconds += now_seconds() - started;
            if (!curenv->scan_ok)
                return 1;
            if (bytecode_stats)
                reload_image();
#ifdef BC_PROFILE
            memset(&bytecode_profile, 0, sizeof(bytecode_profile));
#endif
            if (drive_vm(mode))
                return 1;
        }
    }
    result->seconds = now_seconds() - result->seconds - result->compile_seconds;
#ifdef BC_PROFILE
    if (mode == COMPILED)
        bytecode_profile_report();
#endif
    /* Preserve the program's ERR and ERRLINE before END resets the prompt. */
    result->error = curenv->lasterr;
    result->line = curenv->lasterrline;
    if (comal_test_errors || curenv->error)
        return 1;

    /* Follow the prompt after END as well as at STOP. Strict saved-image
     * tests use automatic CON and do not consume the sample's SYSIN. */
    if (mode == INTERPRET) {
        clean_runenv(curenv);
        curenv->running = CMDLOOP;
    }
    while (!bytecode_stats && ext_get(MSG_DIALOG, input, sizeof(input), NULL))
        if (prompt_command(input))
            return 1;
    return 0;
}

PRIVATE int run_child(char *filename, enum engine mode, int list,
                      struct result *result) {
    struct bc_run_stats stats = {0};
    int failed;

    if (mode == STRICT || mode == ESCAPE || mode == RETENTION || mode == REUSE) {
        bytecode_stats = &stats;
        if (mode == ESCAPE)
            stats.poll_escape = test_escape;
    }
    failed = run_program(filename, mode, list, result);
    result->diagnostics = comal_test_errors;
    if (failed) {
        result->seconds = 0;
        result->error = curenv->lasterr;
        result->line = curenv->lasterrline;
    }
    prog_new();
    mem_freepool(PARSE_POOL);
    if (test_vm_blocks) {
        fprintf(stderr, "%s: %ld outstanding compiler/VM allocations\n",
                filename, test_vm_blocks);
        failed = 1;
    }
    if (bytecode_stats) {
        if (mode == ESCAPE)
            failed |= escape_phase != 2 || stats.escapes != 1;
        failed |= !stats.halted || stats.exec_line || stats.exec_call || stats.calc_exp
                  || stats.final_values || stats.final_frames || stats.final_traps;
        printf("%s %s calls=%lu returns=%lu peak=%lu values=%lu frames=%lu traps=%lu "
               "exec_line=%lu exec_call=%lu calc_exp=%lu stops=%lu escapes=%lu chains=%lu "
               "name_reads=%lu indirect=%lu links=%lu\n",
               filename, status_str(failed), stats.calls, stats.returns,
               stats.peak_frames, stats.final_values, stats.final_frames,
               stats.final_traps, stats.exec_line, stats.exec_call, stats.calc_exp,
               stats.stops, stats.escapes, stats.chains, stats.name_reads, stats.indirect_calls, stats.links);
    }
    return failed;
}

/* Each child inherits the same clean interpreter and file descriptors.
 * A normal exit alone isn't enough: require a completed result as well. */
PRIVATE struct result execute_case(char *filename, enum engine mode, int list,
                                   const char *capture) {
    struct result result = {0};
    char work[PATH_MAX];
    int pipefd[2], status;
    pid_t pid, waited;
    ssize_t bytes;

    prepare_work_dir(work);
    EXIT_WHEN(pipe(pipefd), "pipe", filename);
    EXIT_WHEN(fflush(NULL), "fflush", filename);
    pid = fork();
    EXIT_WHEN(pid < 0, "fork", filename);
    if (!pid) {
        int failed;
        close(pipefd[0]);
        if (capture) {
            int fd = open(capture, O_WRONLY | O_CREAT | O_TRUNC, 0600);
            EXIT_WHEN(fd < 0 || dup2(fd, 1) < 0 || dup2(fd, 2) < 0, "capture", capture);
            close(fd);
        }
        EXIT_WHEN(chdir(work), "chdir", work);
        failed = run_child(filename, mode, list, &result);
        if (fflush(NULL) || write(pipefd[1], &result, sizeof(result)) != sizeof(result))
            _exit(2);
        _exit(failed ? 1 : 0);
    }

    close(pipefd[1]);
    do {
        bytes = read(pipefd[0], &result, sizeof(result));
    } while (bytes < 0 && errno == EINTR);
    close(pipefd[0]);
    do {
        waited = waitpid(pid, &status, 0);
    } while (waited < 0 && errno == EINTR);
    EXIT_WHEN(waited < 0, "waitpid", filename);
    result.status = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
    if (bytes != sizeof(result)) {
        fprintf(stderr, "%s %s did not complete (status %d)\n", base_name(filename),
                mode == INTERPRET ? "RUN" : "CRUN", result.status);
        if (!result.status)
            result.status = 1;
    }
    remove_test_dir(work);
    return result;
}

PRIVATE int run_test(char *filename, struct test_report *report) {
    struct result run, crun;

    report->name = strdup(base_name(filename));
    EXIT_WHEN(!report->name, "strdup", filename);
    if (skip_run_name(filename)) {
        report->skipped = 1;
        return 0;
    }

    printf("Running %s\n", filename);
    run = execute_case(filename, INTERPRET, 1, NULL);
    crun = execute_case(filename, COMPILED, 0, NULL);
    report->run_seconds = run.seconds;
    report->run_fail = run.status;
    report->crun_seconds = crun.seconds;
    report->crun_fail = crun.status;
    return run.status || crun.status;
}

PRIVATE int compare_seconds(const void *left, const void *right) {
    double a = *(const double *)left, b = *(const double *)right;
    return (a > b) - (a < b);
}

PRIVATE double median(double *samples, int n) {
    qsort(samples, n, sizeof(*samples), compare_seconds);
    return (samples[(n - 1) / 2] + samples[n / 2]) / 2;
}

PRIVATE int benchmark_run(char *filename, int n) {
    double *samples = calloc(n, sizeof(double));
    EXIT_WHEN(!samples, "calloc", filename);
    for (int i = 0; i < n; i++) {
        struct result r = execute_case(filename, REPEATED, 0, NULL);
        if (r.status) {
            fprintf(stderr, "Repeated RUN failed for %s\n", filename);
            free(samples);
            return 1;
        }
        samples[i] = r.seconds;
    }
    printf("%s repeated RUN %.2f us (median of %d batches of %d)\n",
           filename, median(samples, n) * 1000000, n, WARM_RUNS);
    free(samples);
    return 0;
}

PRIVATE int run_benchmark(char *filename, int n) {
    double *samples = calloc(3 * n, sizeof(double));
    double *run = samples, *compile, *crun;
    double run_total = 0, crun_total = 0;
    int i;
    EXIT_WHEN(!samples, "calloc", "benchmark");
    compile = samples + n;
    crun = samples + 2 * n;
    printf("Benchmarking %s (%d iteration%s)\n", filename, n, n == 1 ? "" : "s");
    for (i = 0; i < n; i++) {
        struct result r, c;
        if (i % 2 == 0) {
            r = execute_case(filename, INTERPRET, 0, NULL);
            c = execute_case(filename, COMPILED, 0, NULL);
        } else {
            c = execute_case(filename, COMPILED, 0, NULL);
            r = execute_case(filename, INTERPRET, 0, NULL);
        }
        if (r.status || c.status) {
            fprintf(stderr, "%s benchmark failed on iteration %d\n", filename, i + 1);
            free(samples);
            return 1;
        }
        run[i] = r.seconds;
        compile[i] = c.compile_seconds;
        crun[i] = c.seconds;
        run_total += r.seconds;
        crun_total += c.seconds;
    }
    printf("%s median RUN %.3f ms, COMPILE %.1f us, CRUN %.3f ms\n", filename,
           median(run, n) * 1000, median(compile, n) * 1000000, median(crun, n) * 1000);
    if (run_total > 0)
        printf("CRUN/RUN average ratio: %.3f\n", crun_total / run_total);
    free(samples);
    return 0;
}

PRIVATE int run_diff_test(char *filename, char *capture_dir, const char *input_dir,
                          int crun_first) {
    const char *name = base_name(filename);
    char run_file[PATH_MAX], crun_file[PATH_MAX], expected[PATH_MAX];
    struct result run, crun;
    int match, errors, statuses, check, expected_ok = 1, ok;

    if (skip_run_name(filename))
        return 0;
    EXIT_WHEN(snprintf(run_file, sizeof(run_file), "%s/%s.run.txt", capture_dir, name)
              >= sizeof(run_file), "filename-too-long", name);
    EXIT_WHEN(snprintf(crun_file, sizeof(crun_file), "%s/%s.crun.txt", capture_dir, name)
              >= sizeof(crun_file), "filename-too-long", name);
    EXIT_WHEN(snprintf(expected, sizeof(expected), "%s/%.*s.expected", input_dir,
                       (int)strlen(name) - 3, name) >= sizeof(expected), "filename-too-long", name);

    if (crun_first) {
        crun = execute_case(filename, COMPILED, 0, crun_file);
        run = execute_case(filename, INTERPRET, 0, run_file);
    } else {
        run = execute_case(filename, INTERPRET, 0, run_file);
        crun = execute_case(filename, COMPILED, 0, crun_file);
    }

    match = files_equal(run_file, crun_file);
    errors = run.error == crun.error && run.line == crun.line &&
             run.diagnostics == crun.diagnostics;
    statuses = run.status == crun.status;
    check = access(expected, F_OK) == 0;
    EXIT_WHEN(!check && errno != ENOENT, "access", expected);
    if (check) {
        int run_ok = files_equal(run_file, expected);
        int crun_ok = files_equal(crun_file, expected);
        if (!run_ok || !crun_ok)
            fprintf(stderr, "%s differs from %s%s%s\n", expected, !run_ok ? "RUN" : "",
                    !run_ok && !crun_ok ? " and " : "", !crun_ok ? "CRUN" : "");
        expected_ok = run_ok && crun_ok;
    }
    ok = expected_ok && match && errors && statuses && !run.status && !crun.status;
    printf("%-24s %8s %8s %8s %8s %8s\n", name, match ? "MATCH" : "DIFF",
           errors ? "MATCH" : "DIFF", statuses ? "MATCH" : "DIFF",
           check ? status_str(!expected_ok) : "-", status_str(!ok));
    if (!ok)
        printf("  RUN status %d ERR %d ERRLINE %ld, CRUN status %d ERR %d ERRLINE %ld\n",
               run.status, run.error, run.line, crun.status, crun.error, crun.line);
    return !ok;
}

PRIVATE int run_diff(char *input_dir, int count, char *names[], int crun_first) {
    char capture_dir[] = "/tmp/oc-diff.XXXXXXXX";
    int i, fail = 0;

    EXIT_WHEN(!mkdtemp(capture_dir), "mkdtemp", "diff");
    printf("\nDifferential report (%s first)\n", crun_first ? "CRUN" : "RUN");
    puts("Test                       OUTPUT   ERRORS   STATUS EXPECTED   RESULT");
    for (i = 0; i < count; i++) {
        char filename[PATH_MAX];
        resolve_test_filename(names[i], filename);
        fail |= run_diff_test(filename, capture_dir, input_dir, crun_first);
    }
    if (fail)
        printf("Captured RUN/CRUN output files kept in %s\n", capture_dir);
    else
        remove_test_dir(capture_dir);
    return fail;
}

PRIVATE int run_vm_only(int argc, char *argv[]) {
    int i = 3, fail = 0;
    enum engine mode = STRICT;
    if (!strcmp(argv[i], "--escape")) {
        mode = ESCAPE;
        i++;
    } else if (!strcmp(argv[i], "--reuse")) {
        mode = REUSE;
        i++;
    } else if (!strcmp(argv[i], "--check-retained")) {
#ifdef BC_BENCHMARK
        fputs("Use opencomal_tests for allocation checks\n", stderr);
        return 1;
#endif
        mode = RETENTION;
        i++;
    }
    if (i == argc) {
        fputs("Please specify a program for --vm-only\n", stderr);
        return 1;
    }
    for (; i < argc; i++) {
        char filename[PATH_MAX];
        resolve_test_filename(argv[i], filename);
        fail |= execute_case(filename, mode, 0, NULL).status != 0;
    }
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
        fail |= run_test(names[i], &reports[i]);
        free(names[i]);
    }

    print_report(reports, nr_names);
    free_reports(reports, nr_names);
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
    int crun_first = 0;
    int asan_repeat_mode = 0;
    int asan_repeat_iterations = 3;
    int bench_mode = 0, bigstr_only = 0;
    int bench_iterations = 5;
    int first_arg = 2;
    struct test_report *reports = NULL;
    char test_dir_template[] = "/tmp/tmpdir.XXXXXXXX";
    char *test_dir;
    char *input_dir;

    puts(OPENCOMAL_BANNER);
    if (argc == 2 && !strcmp(argv[1], "--version"))
        return 0;
    fflush(stdout);  /* Print once, before any test processes fork. */

    if (argc <= 1) {
        fputs("Please provide directory with test programs as an argument\n", stderr);
        exit(1);
    }

    input_dir = argv[1];

    if (argc > 2 && strcmp(argv[2], "--vm-only") == 0) {
        if (argc < 4) {
            fputs("Usage: opencomal_tests <dir> --vm-only [--escape|--check-retained|--reuse] <test> ...\n", stderr);
            return 1;
        }
        vm_only = 1;
    } else if (argc > 2 && !strcmp(argv[2], "--bench-run")) {
        if (argc < 5 || !parse_positive_int(argv[3], &bench_iterations)) {
            fputs("Usage: opencomal_tests <dir> --bench-run <iterations> <test> ...\n", stderr);
            return 1;
        }
        bench_mode = 2;
    } else if (argc > 2 && strcmp(argv[2], "--diff") == 0) {
        diff_mode = 1;
        crun_first = argc > 3 && !strcmp(argv[3], "--crun-first");
        first_arg = 3 + crun_first;

        if (argc <= first_arg) {
            fputs("Please provide selected tests after --diff\n", stderr);
            exit(1);
        }
    } else if (argc > 2 && strcmp(argv[2], "--diff-all") == 0) {
        diff_mode = 1;
        diff_all_mode = 1;
        crun_first = argc > 3 && !strcmp(argv[3], "--crun-first");
        first_arg = 3 + crun_first;

        if (argc > first_arg) {
            fputs("Usage: opencomal_tests <dir> --diff-all [--crun-first]\n", stderr);
            exit(1);
        }
    } else if (argc > 2 && (!strcmp(argv[2], "--bench") || !strcmp(argv[2], "--bench-bigstr"))) {
        bigstr_only = !strcmp(argv[2], "--bench-bigstr");
        bench_mode = 1;
        first_arg = 3;

        if (argc > 4) {
            fputs("Usage: opencomal_tests <dir> --bench|--bench-bigstr [iterations]\n",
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

    fixture_dir = test_dir = mkdtemp(test_dir_template);
    EXIT_WHEN(!test_dir, "mkdtemp", "fixtures");
    sys_init();
    mem_init();
    copyright = "(c) Copyright 1992-2026  Jos Visser <josvisser66@gmail.com>";
    curenv = env_new("tests");
    comal_testing = 1;
    if (save_all(input_dir, bigstr_only))
        fail = 1;
    else if (vm_only)
        fail = run_vm_only(argc, argv);
    else if (bench_mode == 2) {
        for (i = 4; i < argc; i++) {
            char filename[PATH_MAX];
            resolve_test_filename(argv[i], filename);
            fail |= benchmark_run(filename, bench_iterations);
        }
    } else if (diff_all_mode || bench_mode) {
        char **names;
        int count;
        collect_test_names(test_dir, &names, &count);
        if (bench_mode) {
#ifdef BC_PROFILE
            puts("Profile build with VM counters enabled");
#elif defined(BC_BENCHMARK)
            puts("Optimized benchmark build");
#else
            puts("Test build with allocation checks. Use make bench for timings.");
#endif
            if (!count) {
                fputs("No benchmark programs found\n", stderr);
                fail = 1;
            }
            for (i = 0; i < count; i++)
                fail |= run_benchmark(names[i], bench_iterations);
        } else
            fail = run_diff(input_dir, count, names, crun_first);
        for (i = 0; i < count; i++)
            free(names[i]);
        free(names);
    } else if (diff_mode)
        fail = run_diff(input_dir, argc - first_arg, argv + first_arg, crun_first);
    else if (asan_repeat_mode)
        fail = run_asan_repeat(test_dir, asan_repeat_iterations);
    else if (argc > first_arg) {
        reports = calloc(argc - first_arg, sizeof(struct test_report));
        EXIT_WHEN(!reports, "calloc", "reports");
        for (i = first_arg; i < argc; i++) {
            char filename[PATH_MAX];
            resolve_test_filename(argv[i], filename);
            fail |= run_test(filename, &reports[i - first_arg]);
        }
        print_report(reports, argc - first_arg);
        free_reports(reports, argc - first_arg);
        free(reports);
    } else
        fail = run_all(test_dir);
    free_skip_names();
    remove_test_dir(test_dir);
    return fail;
}

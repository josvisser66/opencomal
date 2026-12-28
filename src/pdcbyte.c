/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Bytecode commands, shared instruction metadata and optional counters. */

#include "pdcglob.h"
#include "pdcbyte.h"
#include "pdcimage.h"
#include "pdcenv.h"
#include "pdcexec.h"
#include "pdcmisc.h"
#include "pdcprog.h"

#include <errno.h>

PUBLIC struct bc_run_stats *bytecode_stats;

PRIVATE const struct {
    const char *name;
    unsigned int arity;
} bc_opcodes[256] = {
#define BC_INFO(name, value, arity) [value] = {#name, arity},
    BC_OPCODES(BC_INFO)
#undef BC_INFO
};

PUBLIC const char *bc_opcode_name(unsigned int opcode) {
    if (opcode >= 256 || !bc_opcodes[opcode].name)
        return "UNKNOWN";
    return bc_opcodes[opcode].name;
}

PUBLIC unsigned int bc_opcode_arity(unsigned int opcode) {
    if (opcode >= 256 || !bc_opcodes[opcode].name)
        run_error(COMPILE_ERR, "Unknown opcode %u during compilation", opcode);
    return bc_opcodes[opcode].arity;
}

#ifdef BC_PROFILE
PUBLIC struct bc_profile bytecode_profile;

PUBLIC void bytecode_profile_report(void) {
    unsigned int i;
    unsigned long total = 0;
    for (i = 0; i < 256; i++)
        total += bytecode_profile.opcode[i];
    printf("VM dispatches=%lu searches=%lu symbols_examined=%lu local_hits=%lu index_frames=%lu\n",
           total, bytecode_profile.searches, bytecode_profile.probes,
           bytecode_profile.local_hits, bytecode_profile.indexes);
    for (i = 0; i < 256; i++)
        if (bytecode_profile.opcode[i])
            printf("  %-16s %lu\n", bc_opcode_name(i), bytecode_profile.opcode[i]);
}
#endif

PUBLIC void bytecode_invalidate(struct comal_env *env) {
    /* Edits at the prompt invalidate CON. A running SYS obfuscate may
     * discard the saved bytes safely: the driver owns its decoded unit. */
    if (env && env->vm && env->running != RUNNING) {
        clean_runenv(env);
        env->running = CMDLOOP;
    }

    if (env && env->bytecode_data)
        free(env->bytecode_data);

    if (env) {
        env->bytecode_data = NULL;
        env->bytecode_size = 0;
    }
}

PUBLIC int bc_compile_current(int report) {
    struct bc_buf image;
    if (!curenv->progroot)
        run_error(CMD_ERR, "No program (to COMPILE)");
    prog_total_scan();
    if (!curenv->scan_ok)
        return 0;
    image = bc_compile_unit(curenv->progroot, report, NULL, 0);
    bytecode_invalidate(curenv);
    curenv->bytecode_data = image.data;
    curenv->bytecode_size = image.size;
    return 1;
}

PUBLIC void bytecode_compiler(void) {
    bc_compile_current(!comal_testing);
}

/* RUN compiles silently. Only an explicit COMPILE prints image statistics. */
PUBLIC int bytecode_run_source(void) {
    if (curenv->progroot && !bc_compile_current(0))
        return 0;
    if (!curenv->bytecode_data)
        run_error(CMD_ERR, "No program (to RUN)");
    return bytecode_run();
}

/* Validate a private candidate before invalidating the current image or CON.
 * The error boundary owns the bytes until the verifier has returned. */
PRIVATE void bc_install(unsigned char *data, unsigned long size) {
    jmp_buf saved;

    memcpy(saved, ERRBUF, sizeof(saved));
    if (setjmp(ERRBUF)) {
        memcpy(ERRBUF, saved, sizeof(saved));
        free(data);
        longjmp(ERRBUF, ERR_FATAL);
    }
    bc_check_image(data, size);
    memcpy(ERRBUF, saved, sizeof(saved));
    bytecode_invalidate(curenv);
    curenv->bytecode_data = data;
    curenv->bytecode_size = size;
}

PUBLIC void bytecode_load(const char *filename) {
    FILE *file;
    unsigned char *data;
    long length;
    int failed;

    if (!filename || !*filename)
        run_error(CMD_ERR, "Missing file name (to CLOAD)");
    file = fopen(filename, "rb");
    if (!file)
        run_error(OPEN_ERR, "File open error: %s", strerror(errno));
    if (fseek(file, 0, SEEK_END) || (length = ftell(file)) < BC_HEADER_SIZE
        || (unsigned long)length > BC_NONE_IDX || fseek(file, 0, SEEK_SET)) {
        fclose(file);
        run_error(COMPILE_ERR, "Corrupt bytecode: invalid file size");
    }
    data = malloc(length);
    if (!data) {
        fclose(file);
        run_error(COMPILE_ERR, "Out of memory reading bytecode");
    }
    failed = fread(data, 1, length, file) != (size_t)length || fgetc(file) != EOF || ferror(file);
    if (fclose(file) || failed) {
        free(data);
        run_error(CMD_ERR, "Error reading CLOAD file");
    }
    bc_install(data, length);
}

PUBLIC void bytecode_save(const char *filename) {
    FILE *outfile;
    const unsigned char *walk;
    unsigned long left;
    size_t chunk;
    int err;

    if (!filename || !*filename)
        run_error(CMD_ERR, "Missing file name (to CSAVE)");

    if (!curenv->bytecode_data || curenv->bytecode_size == 0)
        run_error(CMD_ERR, "No bytecode in memory (run COMPILE first)");

    outfile = fopen(filename, "wb");

    if (!outfile)
        run_error(OPEN_ERR, "File open error: %s", strerror(errno));

    walk = curenv->bytecode_data;
    left = curenv->bytecode_size;

    while (left > 0) {
        chunk = left > 65536UL ? 65536UL : (size_t) left;

        if (fwrite(walk, 1, chunk, outfile) != chunk) {
            err = errno;
            fclose(outfile);
            run_error(CMD_ERR, "Error writing CSAVE file: %s",
                      strerror(err));
        }

        walk += chunk;
        left -= (unsigned long) chunk;
    }

    if (fclose(outfile) != 0)
        run_error(CMD_ERR, "Error closing CSAVE file: %s",
                  strerror(errno));

    my_printf(MSG_DIALOG, 1, "Saved %lu byte%s to %s",
              curenv->bytecode_size,
              curenv->bytecode_size == 1 ? "" : "s",
              filename);
}

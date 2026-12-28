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
#include "pdccomp.h"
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
        run_error(COMPILE_ERR, "Unknown bytecode opcode %u", opcode);
    return bc_opcodes[opcode].arity;
}

PUBLIC int bc_unary_supported(unsigned long op, unsigned long argc) {
    switch (op) {
        case _VAL: case _ORD: case _COMAL_LOWER: case _COMAL_UPPER:
        case _LEN: case _CHR: case _SPC: case _STR: case _SGN: case _EOF:
        case _RAD: case _DEG: case _FRAC: case _ROUND: case _ABS: case _ACS:
        case _ASN: case _ATN: case _COS: case _EXP: case _INT: case _LN:
        case _LOG: case _SIN: case _SQR: case _TAN:
            return argc == 1;
        case _INKEY:
            return argc <= 1;
    }
    return 0;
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
    printf("VM calls=%lu direct=%lu run_allocations=%lu run_bytes=%lu\n",
           bytecode_profile.calls, bytecode_profile.direct,
           bytecode_profile.run_allocations, bytecode_profile.run_bytes);
    printf("VM int_adds=%lu folded=%lu stores=%lu\n",
           bytecode_profile.int_adds, bytecode_profile.folded, bytecode_profile.stores);
    for (i = 0; i < 256; i++)
        if (bytecode_profile.opcode[i])
            printf("  %-16s %lu\n", bc_opcode_name(i), bytecode_profile.opcode[i]);
}
#endif

PUBLIC void bytecode_invalidate(struct comal_env *env) {
    if (!env)
        return;
    /* An edit at STOP cancels CON. During SYS obfuscate the running VM
     * still has its own reference and can finish the old program. */
    if (env->vm && env->running != RUNNING) {
        clean_runenv(env);
        env->running = CMDLOOP;
    }
    bc_release_program(env->program);
    env->program = NULL;
    env->program_from_source = 0;
}

PUBLIC int bc_compile_current(int report) {
    struct bc_program *program;
    if (!curenv->progroot)
        run_error(CMD_ERR, "No program (to COMPILE)");
    prog_total_scan();
    if (!curenv->scan_ok)
        return 0;
    program = bc_compile_unit(curenv->progroot, NULL, 0);
    bytecode_invalidate(curenv);
    curenv->program = program;
    curenv->program_from_source = 1;
    if (report) {
        struct bc_directory dir;
        my_printf(MSG_DIALOG, 1,
                  "Compiled %lu line%s into %lu instruction%s (%lu bytes)",
                  program->nr_lines, program->nr_lines == 1 ? "" : "s",
                  program->nr_code, program->nr_code == 1 ? "" : "s",
                  bc_image_layout(program, &dir, 0));
    }
    return 1;
}

PUBLIC void bytecode_compiler(void) {
    bc_compile_current(!comal_testing);
}

/* CLOAD leaves the editor intact. RUN prefers that source, whereas
 * CRUN always uses the installed program. Edits invalidate both origins. */
PUBLIC int bytecode_run_source(void) {
    if (curenv->progroot && !curenv->program_from_source && !bc_compile_current(0))
        return 0;
    if (!curenv->program)
        run_error(CMD_ERR, "No program (to RUN)");
    return bytecode_run();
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
    struct bc_program *program = bc_decode(data, length);
    bytecode_invalidate(curenv);
    curenv->program = program;
}

PUBLIC void bytecode_save(const char *filename, int debug) {
    FILE *outfile;
    struct bc_buf image;
    int err;

    if (!filename || !*filename)
        run_error(CMD_ERR, "Missing file name (to CSAVE)");
    if (!curenv->program)
        run_error(CMD_ERR, "No bytecode in memory (run COMPILE first)");

    image = bc_encode(curenv->program, debug);
    outfile = fopen(filename, "wb");
    if (!outfile) {
        err = errno;
        free(image.data);
        run_error(OPEN_ERR, "File open error: %s", strerror(err));
    }

    if (fwrite(image.data, 1, image.size, outfile) != image.size) {
        err = errno;
        free(image.data);
        fclose(outfile);
        run_error(CMD_ERR, "Error writing CSAVE file: %s", strerror(err));
    }
    free(image.data);
    if (fclose(outfile))
        run_error(CMD_ERR, "Error closing CSAVE file: %s", strerror(errno));
    my_printf(MSG_DIALOG, 1, "Saved %lu byte%s to %s",
              image.size, image.size == 1 ? "" : "s", filename);
}

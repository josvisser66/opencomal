/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Bytecode commands and run observation for the rest of OpenComal. */

#ifndef PDCBYTE_H
#define PDCBYTE_H

/* Optional observation of a compiled run, including indirect legacy calls. */
struct bc_run_stats {
    unsigned long exec_line, exec_call, calc_exp;
    unsigned long calls, returns, peak_frames;
    unsigned long stops, escapes, chains;
    unsigned long name_reads, indirect_calls, links;
    unsigned long final_values, final_frames, final_traps;
    int halted;
    int (*poll_escape)(void);  /* optional deterministic input for tests */
};

extern struct bc_run_stats *bytecode_stats;

#ifdef BC_PROFILE
/* One benchmark per child. Keep these counters out of timed builds. */
struct bc_profile {
    unsigned long opcode[256], searches, probes, local_hits, indexes;
    unsigned long calls, direct, run_allocations, run_bytes;
    unsigned long int_adds, folded, stores;
};
extern struct bc_profile bytecode_profile;
extern void bytecode_profile_report(void);
#endif

extern void bytecode_inspect(struct name_rec *name, struct expression *call, int kind,
                             void **out, enum VAL_TYPE *type);

extern void bytecode_invalidate(struct comal_env *env);

extern void bytecode_compiler(void);

extern void bytecode_list(void);

extern void bytecode_load(const char *filename);

extern void bytecode_save(const char *filename, int debug);

extern int bytecode_run(void);
extern int bytecode_run_source(void);

extern int bytecode_continue(void);

extern void bytecode_cancel(struct comal_env *env);

#endif

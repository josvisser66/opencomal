# OpenComal Bytecode Architecture And Maintenance Guide

Status: active implementation
Primary source: `/Users/josv/opencomal/src/pdcbyte.c`
Plan tracker: `/Users/josv/opencomal/doc/bytecode_full_implementation_plan.md`
Fallback inventory: `/Users/josv/opencomal/doc/bytecode_native_line_status.md`

## 1. Purpose

This document is the maintenance reference for the implemented OpenComal bytecode compiler and runtime.
It describes how the current system is wired, where ownership lives, and which rules to follow when extending it.

## 2. System Overview

The bytecode subsystem has four user-visible command entry points in `/Users/josv/opencomal/src/pdccmd.c`:

- `COMPILE` -> `bytecode_compiler()`
- `CRUN` -> `bytecode_run()`
- `CSAVE` -> `bytecode_save()`
- `CLIST` -> `bytecode_list()`

In automated tests (`/Users/josv/opencomal/src/pdctests.c`), CRUN mode also uses `bytecode_compiler()` followed by `bytecode_run()`.

Core implementation is centralized in `/Users/josv/opencomal/src/pdcbyte.c`.

## 3. Environment Ownership Model

Bytecode state is attached to the active environment (`struct comal_env`) and consists of:

- `bytecode_data` and `bytecode_size` (compiled OCB1 image)
- `bytecode_exprs` and `bytecode_nr_exprs` (expression refs used by `BC_OP_EXPR_NATIVE`)
- `bytecode_stmt_refs` and `bytecode_nr_stmt_refs` (statement refs used by lowered statement ops)

Invalidation is handled by `bytecode_invalidate(env)` and is called by environment/program lifecycle paths (for example when program text changes or env is reset).

Rule: any feature that mutates program structure must preserve this invalidation behavior.

## 4. Compiler Pipeline (Current)

`bytecode_compiler()` performs these high-level steps:

1. Build compile context (`bc_ctx`) from current program lines.
2. Validate support using `bc_stmt_supported(...)` and `bc_expr_supported(...)`.
3. Lower statements and expressions into fixed-width bytecode instructions.
4. Emit OCB1 sections and finalize the image.
5. Replace previous environment bytecode via `bytecode_invalidate(curenv)` and attach new image/ref tables.

Lowering strategy:

- Fully lowered forms emit direct VM opcodes.
- Compatibility forms currently still allowed use:
  - `BC_OP_EXEC_LINE` (statement fallback through `exec_line(...)`)
  - `BC_OP_EXPR_NATIVE` (expression fallback through `calc_exp(...)`)

Rule: when adding full support for a construct, remove reliance on compatibility opcodes for that construct and update fallback tracking docs.

## 5. OCB1 Container As Implemented

Current section kind IDs in `/Users/josv/opencomal/src/pdcbyte.c`:

- `BC_SEC_STRINGS = 1`
- `BC_SEC_IDS = 2`
- `BC_SEC_CONST = 3`
- `BC_SEC_PARAMS = 4`
- `BC_SEC_ROUTINES = 5`
- `BC_SEC_CODE = 6`
- `BC_SEC_DATA = 7`
- `BC_SEC_LINEMAP = 9`
- `BC_SEC_SRCLINES = 10`

Instruction encoding is fixed-width (`BC_INSTR_SIZE = 16` bytes):

- `opcode: u8`
- `arity: u8`
- `flags: u16`
- `op0/op1/op2: u32`

Rule: preserve backward compatibility for existing major/minor OCB1 decode rules unless versioning is explicitly updated.

## 6. Runtime Execution Pipeline

`bytecode_run()`:

1. Validates `curenv->bytecode_data` exists.
2. Copies the image to temporary runtime storage.
3. Resets runtime env (`clean_runenv(...)`), rescans (`prog_total_scan()`), initializes modules (`mod_initall()`).
4. Loads strings/ids/constants/code metadata.
5. Runs `bc_exec_seq(...)` loop with error/stop handling.
6. Frees runtime-loaded tables and temporary image copy.

`bc_exec_seq(...)` is the VM dispatch loop:

- Decodes one instruction at `pc`.
- Executes opcode semantics.
- Advances or rewrites `pc`.
- Manages operand stack (`struct bc_stack`).
- Manages trap scopes (`BC_OP_TRAP_*`).
- Applies interrupt polling and optional trace output.

Current performance-oriented runtime helpers include:

- line lookup cache for runtime line mapping
- one-character string cache (`CHR$` and 1-char substring fast paths)
- single-character substring read/write fast paths
- bounded-interval escape polling (instead of per-instruction polling)

## 7. Value And Memory Rules

`struct bc_value` uses `owns_string` to indicate whether `bc_value_free(...)` should free string payload.

Rules:

- If reusing pooled/shared string storage, set `owns_string = 0`.
- If allocating a fresh temporary string result, set `owns_string = 1`.
- Any new opcode that creates temporary values must be explicit about ownership before pushing to stack.
- Keep stack clean on all early exits (error/stop/trap unwind).

## 8. Error, Trace, And Interrupt Semantics

Error behavior must remain interpreter-compatible:

- use `run_error(...)` with existing error codes/messages
- preserve `curenv->curline` updates for diagnostics

Tracing:

- instruction trace is printed when `curenv->trace` and running state allow it

Interrupts:

- VM checks escape periodically and returns stop semantics when interrupted
- trap unwinding and temporary stack cleanup must happen before returning

## 9. Maintenance Rules

### 9.1 When Adding A New Opcode

Do all of the following in one change:

1. Add opcode constant in `/Users/josv/opencomal/src/pdcbyte.c`.
2. Add compiler emission path (statement and/or expression lowering).
3. Add VM dispatch semantics in `bc_exec_seq(...)`.
4. Add readable name in `bc_opcode_name(...)`.
5. Ensure `CLIST` output stays understandable for that opcode.
6. Add/extend focused tests (or targeted `opencomal_tests --diff` cases).

### 9.2 When Lowering A Previously Native Construct

Do all of the following:

1. Extend support gates (`bc_stmt_supported` / `bc_expr_supported`).
2. Replace compatibility emission for that construct with concrete opcodes.
3. Keep line/error behavior compatible.
4. Update `/Users/josv/opencomal/doc/bytecode_native_line_status.md`.

### 9.3 When Changing Program/Environment Lifecycle

Do all of the following:

1. Re-verify `bytecode_invalidate(...)` call paths.
2. Re-verify CRUN/test harness compile-run flow.
3. Re-run ASan repeat mode (`opencomal_tests --asan-repeat`).

## 10. Validation Expectations

Minimum validation gate per bytecode change:

- `make -C /Users/josv/opencomal/src`
- `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests`

When touching test harness:

- `make -C /Users/josv/opencomal/src test_build`

When performance-sensitive:

- `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests --bench-bigstr <n>`

When runtime/error-sensitive:

- `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests --asan-repeat <n>`

## 11. Current Boundaries

The bytecode path is production-capable for current tested features, but compatibility opcodes still exist (`BC_OP_EXEC_LINE`, `BC_OP_EXPR_NATIVE`) and should keep shrinking over time.

Next planned maintenance focus (per plan file): keep `CLIST` output readable as opcode set evolves.

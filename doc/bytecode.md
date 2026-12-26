# OpenComal Bytecode Architecture And Maintenance Guide

Status: active implementation
Primary source: `/Users/josv/opencomal/src/pdcbyte.c`
Plan tracker: `/Users/josv/opencomal/doc/bytecode_full_implementation_plan.md`
Fallback inventory: `/Users/josv/opencomal/doc/bytecode_native_line_status.md`

## 1. Purpose

This document is the maintenance reference for the implemented OpenComal bytecode compiler and runtime.
It describes how the current system is wired, where ownership lives, and which rules to follow when extending it.

## 2. System Overview

The bytecode subsystem uses these commands in [pdccmd.c](../src/pdccmd.c).

- `COMPILE` -> `bytecode_compiler()`
- `CRUN` -> `bytecode_run()`
- `CON` -> `bytecode_continue()` when a VM is suspended
- `CSAVE` -> `bytecode_save()`
- `CLIST` -> `bytecode_list()`

In automated tests (`/Users/josv/opencomal/src/pdctests.c`), CRUN mode also uses `bytecode_compiler()` followed by `bytecode_run()`.

Core implementation is centralized in `/Users/josv/opencomal/src/pdcbyte.c`.

## 3. Environment Ownership Model

Bytecode state is attached to the active environment (`struct comal_env`) and consists of:

- `bytecode_data` and `bytecode_size` (compiled OCB1 image)
- `bytecode_exprs` and `bytecode_nr_exprs` hold expressions for `BC_OP_EXPR_NATIVE` and for interpreter access to VM NAME bindings.
- `bytecode_stmt_refs` and `bytecode_nr_stmt_refs` (statement refs used by lowered statement ops)
- `vm` holds the current execution, including any suspended continuation.

Invalidation is handled by `bytecode_invalidate(env)` and is called by environment/program lifecycle paths (for example when program text changes or env is reset).

Rule: any feature that mutates program structure must preserve this invalidation behavior.

## 4. Compiler Pipeline (Current)

`bytecode_compiler()` performs these high-level steps:

1. Build compile context (`bc_ctx`) from current program lines.
2. Discover eligible PROC and FUNC declarations, including nested
   ones. Assign indices before compiling expressions. Resolve names through
   `scan_find_routine` so a nearer declaration hides an outer one even if
   the nearer declaration requires compatibility binding.
3. Compile main via `bc_compile_range`, terminate it with HALT, then compile
   each eligible body into its own contiguous instruction range. An inline
   RETURN uses its enclosing source line. Emit a final RET at each terminator.
4. Emit OCB1 sections, then replace the previous environment image and
   reference tables with the new ones.

`bc_direct_routine` decides which declarations can use VM frames. An eligible
body can still contain compatibility instructions such as calls to external
procedures. See [the inventory](bytecode_native_line_status.md) and run
`make -C src test_vm` to check interpreter independence on the migrated cases.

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

Version 1.3 stores full parameter signatures and literal DATA.
PARAMS and ROUTINES each start with a 32-bit count. Each 8-byte PARAMS
entry contains a 32-bit IDS index, a 16-bit mode (0 value, 1 REF, 2 NAME,
3 PROC, 4 FUNC) and a 16-bit array flag. Each 44-byte
ROUTINES entry has an identifier, kind (main, procedure or function), result
type, CLOSED flag, parent, parameter slice, half-open code range, reserved
module and external fields, temporary count and source declaration line.
Routine zero is main. Its parent is the sentinel 0xffffffff. Every other
parent index must precede the child. `bc_load_routines` validates parents,
ranges and parameter slices for CRUN and CLIST. The listing shows each
signature, code range, parent and temporary count.

DATA starts with the block count and total item count. Each block gives
the source line, item count and one CONST index per item. All fields are
32-bit. If any DATA item requires expression evaluation, the compiler emits
two zero counts and uses compatibility READ throughout the program.

## 6. Runtime Execution Pipeline

`bytecode_run()` starts a fresh execution with `bc_start`. It resets the
run environment, rescans, initializes modules and decodes the image into
VM-owned tables. `bc_drive` dispatches until the program finishes, fails,
suspends or asks to run another program. CON re-enters this driver with
the existing VM. The prompt retains no dispatch call or error jump target.

`bc_exec_seq(...)` is the VM dispatch loop:

- Decodes one instruction at `pc`.
- Executes opcode semantics.
- Advances or rewrites `pc`.
- Manages operand stack (`struct bc_stack`).
- Manages trap scopes (`BC_OP_TRAP_*`).
- Applies interrupt polling and optional trace output.

The per-run `bc_vm` holds the PC and growable operand, frame and trap
stacks. The frame stack holds running routines, pending bindings, subscript
calculations and delayed NAME expressions. Each frame saves the caller's
line, environment, continuation and stack bases. This lets STOP suspend
partway through an argument and lets a trap discard a partially bound call.

1. RESOLVE carries an identifier, a static routine candidate (zero for
   dynamic lookup) and the number of arguments. Expression lookup checks
   variables, then NAME, then functions. The VM selects the signature or
   checks the array rank before executing the first argument. With zero
   arguments RESOLVE completes the load or enters the routine directly.
2. Each ARG points past its matching ARG_END. It also records a possible
   PROC target and an optional expression reference for interpreter clients.
   The selected formal controls how the VM uses this instruction range.
   Value arguments are copied in order, including array bounds and string
   elements. REF binds storage after evaluating each required index once.
   A PROC or FUNC handle captures the target and its lexical parent.
3. NAME saves the range's entry PC and the caller's environment. Each read
   enters that range on a fresh frame. ARG_END converts the result and
   resumes the reader. Direct commands at STOP and compatibility helpers
   can retrieve the source expression through `bytecode_legacy_name`.
4. CALL completes a pending subscript or turns a fully bound frame into
   a running routine and jumps to its entry PC. RET restores the caller.
   RET_VALUE also converts the result and puts it on the caller's stack.
   Falling through ENDFUNC raises NORETURN_ERR.

Direct calls find their lexical parent by walking the evaluation
environment's lexical chain to the enclosing declaration. Forwarding a
routine handle preserves the captured activation even if its enclosing
routine recurses. The dynamic caller remains available through `prev`.
OPEN lookup follows lexical links
until a CLOSED environment. LOCAL selects the current activation and STATIC
uses storage shared by the declaration for this run. Unqualified IMPORT
starts with the lexical parent. Named IMPORT searches the dynamic chain.
Re-importing an alias preserves the original storage location.

Both forms of FOR use the same lowering. FOR_VAR resolves the counter.
FOR_LIMIT and FOR_STEP convert the evaluated values to its type and save
them in two private numeric slots. A zero step after conversion raises
FOR_ERR at the FOR statement. LOAD_TEMP supplies the test and increment.

One error boundary inside `bc_exec_seq` transfers control to the most recent
armed trap. Each trap records its owning frame and operand depth, environment
and segment marker. Return discards only handlers created by the callee.
EXIT emits TRAP_END for each trap between the branch and its enclosing
LOOP. RETRY discards any intervening protected regions and re-arms the
handler's own trap. An error in a handler reaches the next active trap.
After an error in a CLOSED callee, the caller's handler sees the caller's
bindings. ERRLINE retains the source of the error.

Plain PRINT emits each item in order. SYS assert compiles one ASSERT per
argument, so a failure stops evaluation before the next argument. For
literal DATA, plain READ emits DATA_VALUE, a compiled store and DATA_NEXT
per destination. The cursor is shared with RESTORE, EOD and legacy readers.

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
- Unwind to the destination's stack depths on a transfer. Keep all three
  stacks intact during suspension.

## 8. Error, Trace, And Interrupt Semantics

Error behavior must remain interpreter-compatible:

- use `run_error(...)` with existing error codes/messages
- preserve `curenv->curline` updates for diagnostics

Tracing:

- instruction trace is printed when `curenv->trace` and running state allow it

### Driver actions and continuations

| Event | Driver behavior |
| --- | --- |
| STOP | Print the source and message. Resume after STOP. |
| Escape | Poll between instructions. Resume at the unexecuted instruction. TRAP ESC- consumes masked requests and TRAP ESC+ enables new requests. |
| CON | Restore the saved line, environment and trap count. Install a fresh error boundary and continue dispatch. |
| END | Unwind outstanding calls, values and traps, then release run storage. |
| End of main | HALT expects all stacks to be empty. |
| RUN statement | Confirm unsaved changes before evaluating the filename. Copy the name, unwind the old VM, load and compile the replacement and iterate in the same driver. |
| Unhandled error | Report the failing line, release the execution and retain the error diagnostics. |

The prompt can inspect or change variables in a suspended activation.
Editing program text, replacing the compiled image, starting another run,
switching environments, clearing the program or quitting cancels the
continuation. The shared RUN_POOL must outlive all VM frames. A direct
RUN command at the prompt still starts the interpreter.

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

## 11. Verifying interpreter independence

Run `make -C src test_vm` or select programs with
`bin/opencomal_tests samples/tests --vm-only recurse.lst proc1.lst`.
Strict mode checks for normal termination, empty stacks before cleanup and
zero entries into `exec_line`, `exec_call` and `calc_exp`. It also reports
call counts, peak running routine depth, NAME reads, indirect calls, stops,
escapes and program replacements.
Strict mode issues CON through the command parser on each suspension.
`--vm-only --escape suspend.lst` injects one masked and one enabled escape
and requires exactly one escape suspension. A trapped error can unwind several frames
without a normal return. Keep deep recursion tests under `samples/vm` so the
recursive interpreter never runs them as part of the differential suite.

The [implementation plan](bytecode_full_implementation_plan.md) tracks the
remaining work on modules, external segments and compatibility calls.

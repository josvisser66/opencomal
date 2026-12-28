# OpenComal Bytecode Architecture And Maintenance Guide

Status: active implementation
Public interface: [pdcbyte.h](../src/pdcbyte.h)
Plan tracker: `doc/bytecode_full_implementation_plan.md`
Execution inventory: `doc/bytecode_native_line_status.md`

## 1. Purpose

This document is the maintenance reference for the implemented OpenComal bytecode compiler and runtime.
It describes how the current system is wired, where ownership lives, and which rules to follow when extending it.

## 2. System Overview

The bytecode subsystem uses these commands in [pdccmd.c](../src/pdccmd.c).

- `COMPILE` -> `bytecode_compiler()`
- `CRUN` -> `bytecode_run()`
- `CON` -> `bytecode_continue()` when a VM is suspended
- `CLOAD` -> `bytecode_load()`
- `CSAVE` -> `bytecode_save()`
- `CLIST` -> `bytecode_list()`

The [test harness](../src/pdctests.c) can also save the image, discard
the parsed program and reload the bytes before calling `bytecode_run()`.

### Source files

| Component | Responsibility |
| --- | --- |
| [pdcbyte.c](../src/pdcbyte.c) | COMPILE, CLOAD, CSAVE, invalidation, opcode lookup and optional counters |
| [pdcops.h](../src/pdcops.h) | Opcode numbers, mnemonics, operand counts, flags and the in-memory instruction |
| [pdccomp.c](../src/pdccomp.c) | Declaration discovery, code emission, branch patching, DATA expressions and external segment compilation |
| [pdccomp.h](../src/pdccomp.h) | The compiler tables that the encoder reads |
| [pdcimage.h](../src/pdcimage.h) | OCB1 layout constants, encoded buffers, decoded units and internal interfaces |
| [pdcenc.c](../src/pdcenc.c) | Section order, field encoding, alignment and image assembly |
| [pdcwire.c](../src/pdcwire.c) | Stable file IDs for statement kinds, scopes and file modes |
| [pdcverify.c](../src/pdcverify.c) | Instruction operands, control flow, stack effects and handler validation |
| [pdcwords.c](../src/pdcwords.c) | Keyword spellings shared by the scanner and launcher diagnostics |
| [pdcdec.c](../src/pdcdec.c) | Common header and section decoding, symbol and source reconstruction, and unit cleanup |
| [pdcvm.c](../src/pdcvm.c) | CRUN, CON, suspended inspection, dispatch, stacks and unwinding |
| [pdcdis.c](../src/pdcdis.c) | CLIST formatting of decoded sections, signatures and instructions |

## 3. Environment Ownership Model

The compiler owns the temporary `bc_program` and borrows parsed lines and
identifier records. `bc_encode` reads those tables and returns a `bc_buf`
that owns a separate byte array. COMPILE transfers that array to
`comal_env.bytecode_data` and records its length in `bytecode_size`.
External calls and direct calls during STOP release their temporary
images with `bc_buf_free` after decoding.

`bc_decode_unit` fills a zero-initialized `bc_unit`. CRUN and CLIST use
the same decoder. The unit owns its section directory, code, constants,
strings, identifier table, routines, source records and DATA entries.
The identifier table borrows handles from the interner. Routines provide
minimal declaration headers for symbol services. `BC_SOURCE_LINE` records
provide line numbers and formatted text for diagnostics.

CLIST releases its temporary unit with `bc_free_unit` after printing.
The environment retains a running or suspended `vm`, which owns the main
unit. A static external belongs to its declaring routine's unit. A dynamic
external belongs to its call frame. Unit cleanup releases cached units
and STATIC storage. The original image may be discarded independently.

`bytecode_invalidate(env)` discards the cached image when source changes.
At the prompt, editing also discards any suspended execution. An active
execution has its own decoded storage and can finish if SYS obfuscate
changes the source. Keep this distinction when adding editing operations.

## 4. Compiler Pipeline

`bytecode_compiler()` scans the current program and calls `bc_compile_unit`.
External segments use the same compiler after a segment scan.

1. Collect lines and discover PROC, FUNC and MODULE declarations. Assign
   routine indices before compiling expressions. Use `scan_find_routine`
   to identify the nearest lexical declaration.
2. Emit calls to used module initializers in registration order. Compile
   main with `bc_compile_range`, skipping declarations. Append HALT, then
   DATA expression ranges that can be entered by READ.
3. Compile each body into its own range with a final RET. An inline RETURN
   uses its enclosing source line. External declarations contain a filename
   expression followed by LINK.
4. Serialize the sections and publish the image. The compiler can release
   its temporary tables as soon as the image has been built.

## 5. OCB1 Container As Implemented

[pdcimage.h](../src/pdcimage.h) defines the following section kind IDs.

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

Version 1.7 assigns fixed IDs to the symbol fields in DIM, OPEN,
SYS_FILE and LINEMAP. The encoder and decoder translate between those
IDs and local parser tokens. Built-ins use explicit IDs in
[pdcfunc.h](../src/pdcfunc.h). Recompile older images.

PARAMS and ROUTINES each start with a 32-bit count. Each 8-byte PARAMS
entry contains a 32-bit IDS index, a 16-bit mode (0 value, 1 REF, 2 NAME,
3 PROC, 4 FUNC) and a 16-bit array flag. Each 44-byte ROUTINES entry
stores an identifier, kind (0 main, 1 procedure, 2 function, 3 module),
result type, CLOSED flag, parent, parameter slice, half-open code range,
export flag, linkage (0 local, 1 static external, 2 dynamic external),
FOR loop count and source declaration line. Routine zero is main. Its
parent is 0xffffffff. Every other parent precedes the child.
`bc_load_routines` checks parents, ranges and parameter slices for CRUN
and CLIST. CLIST shows signatures, ranges, parents, exports and linkage.

DATA starts with a 32-bit item count. Each item has a 32-bit source line
and a 32-bit entry PC. Each LINE instruction carries the source line
number, STRINGS index of its formatted text and source ordinal. The
decoder uses these to populate the source records indexed by ordinal.

### Loading saved images

CLOAD reads a candidate image into private storage. The decoder checks
the version, section bounds, alignment, counts, strings, identifiers,
constants, routine signatures and source records. The verifier checks
instruction encodings, indices and targets within each routine and DATA
range. At control-flow joins, operand depth, pending references, argument
frames, I/O state, FOR state and TRAP nesting must agree. Delayed
expressions must yield one value. A failed load releases temporary
storage and preserves both the current image and a suspended execution.

CLOAD leaves the editable program intact. Use CRUN for the installed
image. RUN silently compiles the current source when present and uses
the installed image when there is no source. The launcher runs saved
programs directly with the VM and recognizes the .ocb suffix. Use
`--bytecode` for an image with a different name. Validation checks
format and execution structure. COMAL programs retain access to OS and
file operations, so execute only programs you trust.

## 6. Runtime Execution Pipeline

`bytecode_run()` starts a fresh execution with `bc_start`. It resets the
run environment and decodes the image. `bc_drive` dispatches until the
program finishes, fails, suspends or asks to run another program. CON
re-enters this driver with the existing VM. The prompt retains no dispatch
call or error jump target.

`bc_exec_seq(...)` is the VM dispatch loop:

- Decodes one instruction at `pc`.
- Executes opcode semantics.
- Advances or rewrites `pc`.
- Manages operand stack (`struct bc_stack`).
- Manages trap scopes (`BC_OP_TRAP_*`).
- Applies interrupt polling and optional trace output.

The per-run `bc_vm` holds the PC and growable operand, frame and trap
stacks. The frame stack holds running routines, pending bindings, subscript
calculations, delayed NAME and DATA expressions and pending I/O operations.
Each frame saves the caller's code unit, line, environment, continuation
and stack bases. This lets STOP suspend
partway through an argument and lets a trap discard a partially bound call.

1. RESOLVE carries an identifier, a static routine candidate (zero for
   dynamic lookup) and the number of arguments. Expression lookup checks
   variables, then NAME, then functions. The VM selects the signature or
   checks the array rank before executing the first argument. With zero
   arguments RESOLVE completes the load or enters the routine directly.
2. Each ARG points past its matching ARG_END. It also records a possible
   PROC target and flags for capturing storage or routine arguments.
   The selected formal controls how the VM uses this instruction range.
   Value arguments are copied in order, including array bounds and string
   elements. REF binds storage after evaluating each required index once.
   A PROC or FUNC handle captures the target and its lexical parent.
3. NAME saves the unit, entry PC and caller's environment. Each read
   enters that range on a fresh frame. ARG_END converts the result and
   resumes the reader, even across a segment boundary.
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

Each symbol environment holds eight slots for local variable bindings.
Interning an identifier assigns it a slot. Entering a variable updates
that slot in the declaring environment. The VM checks the identifier
itself before using the entry. A collision, an alias environment or a
nonlocal lookup uses the regular symbol search. No cached binding
outlives its activation. Debug mode retains the full search trace.

### Storage references and FOR

TARGET takes an identifier and a rank. A bare variable yields a V_REF
immediately. An indexed target checks the rank before its first subscript.
Reads, targets and REF arguments use the same bounds and offset checks.
For a single integer literal or scalar integer variable the VM can resolve
the element directly once it knows the identifier denotes an array.
Instruction tracing disables this shortcut.

Other subscripts use a BC_INDEX frame. Each ARG_END checks one dimension
and updates the running element offset before the next expression. INDEX_END
finishes a target and pushes its reference. For an expression or REF
argument, CALL finishes the index and loads or binds the location.

STORE consumes a value and a checked reference. Plain assignment evaluates
the value first. Compound assignment reads the left side, evaluates the
right side, then resolves the destination again to match RUN. INPUT and
DATA reads produce a value before resolving the destination. READ FILE
resolves the destination before consuming a file item.

STORE_SUBSTR evaluates bounds after selection of the element and uses
the same value and reference pair, including for READ FILE. The bound
in `s$(:f#:)` runs once. The two bounds in `s$(f#:f#)` run independently.
CHECK_INT converts the lower bound before the upper expression can run.
The single-character fast path uses the resulting positions.

Both forms of FOR use one `bc_for_state` per loop per activation.
FOR_VAR captures the checked numeric location before the start expression.
FOR_STORE writes the start. FOR_LIMIT and FOR_STEP save the converted
limit and signed step in that order. A zero step after
conversion raises FOR_ERR at the FOR statement.

FOR_TEST branches past an empty loop. FOR_NEXT reads the current counter
from storage, increments it and branches to the body if still in range.
Both instructions carry the branch target in op0 and the loop slot in op1.
The body can change the counter through REF. The last increment remains
visible after exit. Each back edge returns to dispatch, so the VM polls
for interrupts even in a loop with no body.

### Unwinding

One error boundary inside `bc_exec_seq` transfers control to the most recent
armed trap. Each trap records its owning frame and operand depth, environment
and segment marker. Return discards only handlers created by the callee.
EXIT emits TRAP_END for each trap between the branch and its enclosing
LOOP. RETRY discards any intervening protected regions and re-arms the
handler's own trap. An error in a handler reaches the next active trap.
After an error in a CLOSED callee, the caller's handler sees the caller's
bindings. ERRLINE retains the source of the error.

### Modules and external segments

Module initialization uses the same frames as calls. The module keeps
its environment until the run ends. Its exported routines and private
helpers use that environment as their lexical parent. A new CRUN starts
with fresh module state.

For an external call, LINK resolves the filename in the caller's scope
before argument binding. `bc_compile_segment` expands the .sq file in a
temporary pool, checks declarations and compiles a separate OCB1 unit.
After decoding, the VM switches units on calls and returns. A static
declaration caches its unit for this run. A dynamic call owns its unit
until return or unwind. A literal filename defaults to static linkage
and an expression defaults to dynamic linkage. External files remain
runtime dependencies.

### Expressions and I/O

- DATA_VALUE enters the next DATA expression in the reader's environment.
  ARG_END hands its result back to the compiled store. DATA_NEXT advances
  the shared cursor only after a successful assignment. RESTORE selects
  the first item at or after its target line. EOD checks the same cursor.
- PRINT emits one item at a time. An I/O frame keeps the format, input
  cursor or file position information across calls and suspension. File
  operations validate the file before evaluating a random record number
  or any items. READ FILE resolves each destination before consuming a
  value. Substring bounds are evaluated after the read.
- SYS assert emits one ASSERT per argument, so failure prevents evaluation
  of later arguments. SYS_VALUE and SYS_STAT identify the command and pass
  evaluated operands to shared runtime services. SHORT checks the current
  short-circuit setting after evaluating the left operand of AND or OR.

## 7. Value And Memory Rules

`struct bc_value` uses `owns_string` to indicate whether `bc_value_free(...)` should free string payload.

Rules:

- If reusing pooled/shared string storage, set `owns_string = 0`.
- If allocating a fresh temporary string result, set `owns_string = 1`.
- Any new opcode that creates temporary values must be explicit about ownership before pushing to stack.
- A `bc_ref` borrows a variable and stores an element offset. Offset -1
  selects the whole array. Always follow aliases through `var_data` when
  accessing the location. Keep pending values and references on VM stacks
  across calls and fallible operations. An index frame needs no separate
  allocation for subscripts.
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
`bytecode_inspect` evaluates a captured NAME range or compiles a newly
entered call against the suspended environment. It isolates the prompt's
error handling so a failed inspection leaves CON available.
Editing program text, replacing the compiled image, starting another run,
switching environments, clearing the program or quitting cancels the
continuation. The shared RUN_POOL must outlive all VM frames. Use
`opencomal --recursive` to compare RUN with the previous engine.

## 9. Maintenance Rules

### 9.1 When Adding A New Opcode

1. Add the mnemonic, encoded number and operand count to `BC_OPCODES`
   in [pdcops.h](../src/pdcops.h). This generates the `BC_OP_*` constants
   and the lookup table used by emission, TRACE, CLIST and profiling.
   Arity counts operand fields. Stack effects depend on the operation.
2. Emit the instruction in `pdccomp.c` with `bc_code_emit`. Supply flags
   and three operand fields, using zero for unused fields. The emitter
   looks up arity. CLIST displays the arity stored in the image.
3. Implement dispatch in `bc_exec_seq` in `pdcvm.c`. Include error,
   suspension and cleanup paths where needed.
4. Format any operand details in `bc_opcode_detail` in `pdcdis.c`.
5. Add tests for the instruction and its observable effects. Review
   image compatibility before changing existing encodings.

### 9.2 When Adding A Language Construct

1. Update `bc_stmt_supported` or `bc_expr_supported` as needed.
2. Emit code for each expression in evaluation order. Pass evaluated
   values and storage locations to C helpers.
3. Check errors, suspension and unwinding partway through the construct.
4. Run `doc/gen_bytecode_unsupported_report.sh` and update
   [the execution inventory](bytecode_native_line_status.md).

### 9.3 When Changing Program/Environment Lifecycle

Do all of the following:

1. Re-verify `bytecode_invalidate(...)` call paths.
2. Re-verify CRUN/test harness compile-run flow.
3. Re-run ASan repeat mode (`opencomal_tests --asan-repeat`).

## 10. Validation Expectations

Build with `make -C src` and run `make -C src tests`. The latter includes
the strict checks in section 11 and `make -C src test_clist`. The CLIST
test compiles `recurse.lst`, checks the header, routine and instruction
details, and compares CSAVE bytes before and after listing.

Run `bin/opencomal_tests samples/tests --diff-all` and repeat with
`--crun-first` for both execution orders. Use `--asan-repeat 2` for
lifetime and error handling changes. For performance changes run
`make -C src bench` and `make -C src profile_vm` (section 13).

## 11. Verifying interpreter independence

Run `make -C src test_vm` or select programs with
`bin/opencomal_tests samples/tests --vm-only recurse.lst proc1.lst`.
Strict mode writes the image with CSAVE, clears the parsed program and
compiler image with `prog_new`, then reads back those bytes for CRUN.
It checks for normal termination, empty stacks before cleanup and
zero entries into `exec_line`, `exec_call` and `calc_exp`. It also reports
call counts, peak running routine depth, NAME reads, indirect calls, stops,
escapes, external links and program replacements.
Strict mode issues CON through the command parser on each suspension.
`--vm-only --escape suspend.lst` injects one masked and one enabled escape
and requires exactly one escape suspension. A trapped error can unwind several frames
without a normal return. Keep deep recursion tests under `samples/vm` so the
recursive interpreter never runs them as part of the differential suite.

The native test build instruments all bytecode translation units together
so allocations and releases can occur in different components.
Each run must release them all by the time `prog_new` finishes. Run
`bin/opencomal_tests samples/vm --vm-only --check-retained targettrap.lst`
to check for growth before cleanup. The same STOP executes after one
trapped store and after 10,000 more. The live block count and bytes in
RUN_POOL and MISC_POOL must not increase.

## 12. Comparing the recursive engine and the VM

The test harness retains the RUN label for its explicit recursive path.
The interactive RUN command now defaults to the VM. The launcher tests
in `make -C src test_runtime` require Python 3 and cover both engines,
saved files, diagnostics and malformed images.

Run all programs in both orders with these commands.

```sh
bin/opencomal_tests samples/tests --diff-all
bin/opencomal_tests samples/tests --diff-all --crun-first
```

Use `--diff` followed by optional `--crun-first` and program names for
a subset. The native harness saves .lst programs and .prl libraries
once. For each execution it copies the .sq files into a fresh directory
and starts a POSIX child process. The pathname stays the same so DIR$
matches. Each child inherits the initial command input, redirection and
error state. The same isolation applies to `--asan-repeat`.

The report compares the combined stdout and stderr transcript byte for
byte, the diagnostic count, ERR, ERRLINE and exit status. The compiler
suppresses its progress banner in tests. A crash, missing result,
unhandled error or failed assertion fails the case even if both engines
agree. On failure the report gives the path to both transcripts.

Add `name.expected` beside `name.lst` to check the exact transcript for
each engine, including the final newline. Use SYS assertions for values,
side effects and handled error locations inside the program. Differential
runs execute commands from SYSIN at STOP and after program completion.
The STOP tests inspect suspended state and resume with CON. The END test
requires the prompt to reject CON with error 40. Missing input at a
suspension fails the test.

## 13. Measuring VM performance

```sh
make -C src bench BENCH_ITERATIONS=11
make -C src profile_vm
```

The first target builds `bin/opencomal_bench` with `-O3`. The second
builds `bin/opencomal_profile` with counters enabled. Both compile from
source independently of the sanitizer objects and allocation checks.
Use the timing build for elapsed times and the profile build for counts.

`--bench` measures each program in `samples/bench`. The workloads cover
one million integer additions in a FOR loop, 500,000 indexed updates
and 200,000 scalar function calls. `--bench-bigstr` selects the existing
string test in `samples/tests`. Each program checks its own result.
The harness alternates engine order and reports the median for each
phase over five iterations by default. A failed execution fails the
benchmark.

A monotonic clock measures RUN, COMPILE and CRUN separately. The clock
starts after fixture setup, program loading and indentation recovery.
COMPILE includes scanning and image construction. CRUN includes decoding,
execution and runtime cleanup. Child startup and fixture copying are
outside the measurement.

The profile counts dispatched instructions by opcode, calls to `sym_search`,
symbols examined by lookup, local variable hits and BC_INDEX frames
during CRUN. The [implementation plan](bytecode_full_implementation_plan.md)
records the measurements for milestone 7.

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
- `CRUN "file.ocb"` -> `bytecode_load()` followed by `bytecode_run()`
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
| [pdccomp.h](../src/pdccomp.h) | Compiler entry points and the execution bindings used for segment compilation |
| [pdcprogram.h](../src/pdcprogram.h) and [pdcprogram.c](../src/pdcprogram.c) | Executable tables, validation, source records, constant values and program lifetime |
| [pdcimage.h](../src/pdcimage.h) | OCB1 header, section directory, byte buffers and codec interfaces |
| [pdcenc.c](../src/pdcenc.c) | Section order, field encoding, alignment and image assembly |
| [pdcwire.c](../src/pdcwire.c) | Stable file IDs for statement kinds, scopes and file modes |
| [pdcverify.c](../src/pdcverify.c) | Instruction operands, control flow, stack effects and handler validation |
| [pdcwords.c](../src/pdcwords.c) | Keyword spellings shared by the scanner and launcher diagnostics |
| [pdcdec.c](../src/pdcdec.c) | Header and section validation and decoding into a program candidate |
| [pdcvm.c](../src/pdcvm.c) | CRUN, CON, suspended inspection, dispatch, stacks and unwinding |
| [pdcval.h](../src/pdcval.h) and [pdcval.c](../src/pdcval.c) | Scalar types, conversions, operators and built-ins shared by both engines |
| [pdcstr.c](../src/pdcstr.c) | String allocation, comparison, slices and substring assignment |
| [pdcexp.c](../src/pdcexp.c) | Recursive expression evaluation and conversion between evaluator cells and scalars |
| [pdcdis.c](../src/pdcdis.c) | CLIST formatting of section layouts, signatures and instructions |

## 3. Environment Ownership Model

The compiler and CLOAD each construct a private `bc_program`. Once
verified, its tables are immutable. They contain instructions, routine
definitions, parameter modes, DATA entries, constants, identifier handles
and diagnostic lines. The program owns its strings and borrows stable
handles from the identifier interner. It has no pointers into editable
source or an OCB1 byte buffer.

Each editor environment owns one installed program. `program_from_source`
records whether it was built from that editor's current source. The
commands use it as follows.

| Command | Effect |
| --- | --- |
| COMPILE | Scan and build a fresh program. Report the size its OCB1 image would have. |
| RUN | Reuse the program built from unchanged source. Compile silently after an edit or if CLOAD has replaced it and editable source exists. With no source, run the loaded program. |
| CRUN | Start a fresh execution of the installed program. |
| CRUN "file.ocb" | Load and verify the file as for CLOAD, then start it only if loading succeeded. |
| CLOAD | Verify a candidate, replace the installed program on success and leave editable source intact. |
| CLIST | Show the 1.8 layout and decoded instructions. Include DEBUG in the layout when a 1.8 debug image was loaded. |
| CSAVE "file.ocb" | Encode the installed program with line numbers and omit formatted statements. |
| CSAVE "file.ocb", DEBUG | Include formatted statements for diagnostics. Requires a program compiled in memory or loaded with text. |
| CON | Resume the suspended execution with the same bindings and stacks. |

`bc_bind_program` creates a `bc_unit` for one execution. Each
`bc_binding` points to a routine definition and owns a declaration
header for symbol lookup, STATIC and module storage, and any static
external cache. A dynamic external belongs to its call frame. The VM
owns its stacks, DATA cursor, loop state and single-character cache.

The main unit retains a program reference independent of the editor's.
`bytecode_invalidate` drops the editor reference on edits, deletion,
renumbering, NEW or replacement. Editing at STOP cancels CON. A running
SYS obfuscate can invalidate the editor while its VM continues using the
original diagnostic lines and code. Switching environments cancels the
suspended execution because RUN_POOL is shared. Each environment keeps
its own installed program. `bc_free_unit` releases bindings and the
unit's reference. The last release frees the program tables.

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
4. Pass the tables to `bc_finish_program` to validate identifiers,
   routine signatures, source records and DATA entries, resolve numeric
   constants and verify the instruction stream. Release temporary compiler
   tables and install the verified program. External segments and calls
   entered at STOP take the same path. Only a function inspected at STOP
   can request the private ARG_END followed by HALT layout.

## 5. OCB1 Container As Implemented

[pdcimage.h](../src/pdcimage.h) defines the following section kind IDs.

- `BC_SEC_STRINGS = 1`
- `BC_SEC_IDS = 2`
- `BC_SEC_CONST = 3`
- `BC_SEC_PARAMS = 4`
- `BC_SEC_ROUTINES = 5`
- `BC_SEC_CODE = 6`
- `BC_SEC_DATA = 7`
- `BC_SEC_DEBUG = 11` (optional)

OCB1 1.8 uses a 48-byte header and one 32-byte directory entry per
section. The first seven sections are required. Header flag bit 0
indicates the presence of DEBUG. Sections start on four-byte boundaries
and begin with a 32-bit count. Fixed-width integers are little-endian.
COMPILE and CLIST measure the layout with the same encoders as CSAVE.
Only CSAVE allocates an image buffer.

### Instructions

CODE starts with the instruction count. Each instruction has a tag
`opcode | (flags << 8)` followed by zero to three operands. The low
eight bits hold the opcode and the next sixteen hold its flags.
[pdcops.h](../src/pdcops.h) defines the operand count for each opcode.
The encoder omits unused operands. It encodes the tag and each operand
as a canonical unsigned 32-bit LEB128 integer, using one to five bytes.
For example, an unflagged opcode below 128 with no operands takes one
byte. The decoder expands instructions once at load time. Branches,
routine ranges and saved PCs use instruction indices throughout.

DIM, OPEN and SYS_FILE use stable symbol IDs from
[pdcwire.c](../src/pdcwire.c). Built-ins use explicit IDs in
[pdcfunc.h](../src/pdcfunc.h).

### Routines and data

PARAMS and ROUTINES each start with a 32-bit count. Each 8-byte PARAMS
entry contains a 32-bit IDS index, a 16-bit mode (0 value, 1 REF, 2 NAME,
3 PROC, 4 FUNC) and a 16-bit array flag. Each 44-byte ROUTINES entry
stores an identifier, kind (0 main, 1 procedure, 2 function, 3 module),
result type, CLOSED flag, parent, parameter slice, half-open code range,
export flag, linkage (0 local, 1 static external, 2 dynamic external),
FOR loop count and source declaration line. Routine zero is main. Its
parent is 0xffffffff. Every other parent precedes the child.
`bc_finish_program` checks parents, ranges and parameter slices for
both producers. CLIST shows signatures, ranges, parents, exports and linkage.

DATA starts with a 32-bit item count. Each item has a 32-bit source line
and a 32-bit entry PC.

### Line numbers and optional text

Each LINE instruction carries one operand, the COMAL line number.
The decoder assigns source records in LINE order. The VM uses these
records to update the current line. Errors, ERRLINE and suspensions
retain their line numbers even when statement text is absent.

The compiler stores formatted statements separately from the runtime
string pool. STRINGS holds identifier names, constants and input prompts.
DEBUG holds one record per LINE in instruction order. Each record has an
unsigned LEB128 byte length followed by that many bytes of formatted
text. This supports diagnostics, including STOP and Escape. It cannot
reconstruct an editable listing. Saving without DEBUG leaves the
installed program untouched. After loading a compact file, a request to
save with DEBUG fails before opening the destination if text is missing.

### Compatibility

For a declaration without an explicit string length, the compiler writes
the decimal integer `9223372036854775807` as the length operand of DIM.
This preserves existing OCB1 images from 64-bit Unix hosts. On hosts with
a 32-bit `long`, including Win64, the loader maps that operand to the
local default. The verifier rejects other uses of that out-of-range
integer. LOCAL and STATIC use the same DIM instruction.

The loader also reads OCB1 1.7. It validates the old 16-byte instruction
records, LINEMAP (9) and SRCLINES (10), keeps the diagnostic text and
removes source-only strings from the runtime pool. It normalizes the
early zero-operand TRACE OFF to TRACE with operand 0. Recompile files
with a zero-arity TRACE ON or versions earlier than 1.7. CSAVE always
writes 1.8, so older launchers need updating.

### Loading saved images

CLOAD reads a candidate image into private storage. `bc_decode` checks
the version, section bounds, alignment, counts, reserved fields, wire
IDs, integer encodings and line records. It builds a program, calls
`bc_finish_program` as the compiler does and releases the input bytes.
The verifier checks
instruction encodings, indices and targets within each routine and DATA
range. At control-flow joins, operand depth, pending references, argument
frames, I/O state, FOR state and TRAP nesting must agree. Delayed
expressions must yield one value. A failed load releases temporary
storage and preserves both the current image and a suspended execution.

CLOAD and `CRUN "file.ocb"` leave the editable program intact. The latter
starts the loaded program immediately. Bare CRUN runs the installed
image again. RUN prefers the current source when present and uses
the installed image when there is no source. The launcher recognizes
OCB1 bytecode and [editable saves](save_format.md) by their file signatures
and runs both with the VM by default. Use `--bytecode` to require an
image or `--recursive` to run editable source recursively. Validation checks
format and execution structure. COMAL programs retain access to OS and
file operations, so execute only programs you trust.

## 6. Runtime Execution Pipeline

`bytecode_run()` starts a fresh execution with `bc_start`. It resets the
run environment and creates fresh bindings. `bc_drive` dispatches until the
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

Nested calls find their lexical parent by walking the evaluation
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

### Specializations after verification

The compiler and CLOAD run the same preparation pass in
[pdcprogram.c](../src/pdcprogram.c). The resulting metadata belongs to
the verified program. OCB1, CLIST, branch targets and saved PCs retain
the original instruction sequence.

Each numeric scalar value parameter gets a slot in the callee's symbol
environment. The slot holds the variable and its symbol in the same
allocation as the environment. The VM enters it as each argument finishes.
Its address stays valid across frame stack growth, including when a REF,
NAME or IMPORT refers to it. Other parameter modes use ordinary bindings.

RESOLVE can go directly to a verified top-level routine in a CLOSED
scope. Each environment records occupied identifier slots for *all*
symbol kinds. A clear bit rules out a local variable, NAME or callback
with that identifier. A set bit, even from a collision, requires the
normal lookup. Aliases, STATIC storage, OPEN scopes and debug logging
also take the normal path. RESOLVE repeats the check on every execution
so a definition entered during STOP is visible after CON.

The dispatcher can execute three adjacent instruction pairs in one step.

- PUSH_CONST followed by ADD can add an integer literal directly to an
  integer operand. Overflow or a different type uses ordinary arithmetic,
  including promotion to floating point.
- PUSH_CONST followed by ORD on a string literal pushes the precomputed
  first byte, including zero for the empty string.
- An unindexed TARGET immediately followed by STORE for the same name
  skips the temporary reference on the stack. It still uses the ordinary
  lookup and checked store. The value stays on the stack until success.

TRACE and debug mode dispatch the original instructions individually.
Each pair uses two instructions of the interrupt budget. When a poll
falls between them, the dispatcher runs them separately, so suspension
and resumption can still occur at the second PC.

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
temporary pool, checks declarations and builds a separate program.
The VM binds it and switches units on calls and returns. A static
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

### Evaluated operands

Each engine evaluates operands in COMAL order and decides whether to
skip a short-circuited operand. The shared operations in `pdcval.c`
accept only evaluated scalars. They never execute an expression, call
a COMAL routine or advance the program counter. The engine supplies its
own DATA cursor status for EOD. RND draws once after its bound expressions
finish. An error evaluating a bound prevents the outer draw.

`struct scalar` holds a `long`, a `double` or a string pointer. The
recursive evaluator uses `val_from_cell` and `val_to_cell` to borrow
an operand and transfer a result. The VM uses `bc_scalar` and
`bc_scalar_result` for the same purpose. Arrays and references stay
with the engine. A missing RND bound or INKEY$ delay uses `V_ERROR`.

| Operation | Result |
| --- | --- |
| `val_binary`, `val_unary` | Arithmetic returns an integer when exact integer rules apply, otherwise a float. Logical operations, comparisons, IN, ORD, LEN, SGN and EOF return integers. String operations return fresh strings. |
| `val_compare`, `val_truth` | A C integer, either 0 or 1. CASE uses the same comparison as expressions. |
| `val_convert` | The requested numeric type. Whole-number contexts reject fractional values. Other integer conversions truncate toward zero. |
| `val_constant`, `val_random` | PI and RND return floats. Text constants return strings. Other constants return integers. |

VAL prefers an integer and reparses decimal, exponential or overflowing
input as a float. Invalid input raises error 8. Mathematical functions
such as ABS and INT return floats. Addition, subtraction,
multiplication and negation promote to floating point on overflow. Integer
`/` keeps an exact quotient as an integer. Integer `DIV` truncates toward
zero, while floating-point `DIV` takes the floor. Dividing LONG_MIN by
−1 promotes the quotient and gives a zero remainder for MOD.

`val_compare` compares two integers directly. For mixed operands it checks the
floating-point range, compares integral parts, then accounts for any
fraction. Only inequality is true for an unordered comparison. Integer
conversion rejects non-finite and out-of-range values before casting.
Oversized integer literals use floating point.

String repetition truncates a fractional count toward zero. A negative
count raises error 28. Zero repetitions and an empty input both produce
an empty string. Check string lengths and array sizes against the allocator
limit before multiplying or adding headers. Oversized results raise error 34.

### Ownership and errors

Value operations borrow their inputs. They return numbers inline and
transfer fresh strings from RUN_POOL to the caller. A COMAL error goes
through `run_error` with the inputs still owned by the caller. The VM
keeps both operands on its stack until the operation succeeds so that
TRAP can unwind them on failure. The driver transfers the buffers from
`sys_key`, `sys_dir_string` and `sys_unit_string` to the string constructor,
which copies and releases them.

Evaluate a substring source before the bounds. Keep its value alive
even if a bound calls a function that replaces the source variable.
`str_read_bounds` validates positions before `str_slice` copies the result
or the VM borrows a cached character. `str_store_slice` can extend the
destination and pads the unused part of the slice with spaces.

`bc_value_free` uses the `owns_string` flag on each VM stack value.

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
   and the 1.8 decoder both look up arity. CLIST displays this value.
3. Implement dispatch in `bc_exec_seq` in `pdcvm.c`. Include error,
   suspension and cleanup paths where needed.
4. Format any operand details in `bc_opcode_detail` in `pdcdis.c`.
5. Add tests for the instruction and its observable effects. Review
   image compatibility before changing existing encodings.

### 9.2 When Adding A Language Construct

For a scalar operator, implement its value semantics once in `pdcval.c`.
Keep the mapping between binary operators and opcodes in `BC_BINARY_OPS`.
The compiler and verifier both use `bc_unary_supported` to check built-in
function IDs and argument counts for UNARY_FUNC.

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

`make -C src test_runtime` checks the CLI, native integer limits, RND
evaluation order, compact and debug images, 1.7 conversion, SLPL image size
and rejection of malformed input. It
tests KEY$ and INKEY$ with both the headless launcher and a native
launcher connected to a pseudo-terminal. It compiles and reloads the
examples, then runs selected programs through the recursive engine,
the VM and the saved-image launcher. The default native builds use
AddressSanitizer and UndefinedBehaviorSanitizer. Run `make -C src almostclean`
before rebuilding with different sanitizer flags.

Run `bin/opencomal_tests samples/tests --diff-all` and repeat with
`--crun-first` for both execution orders. Use `--asan-repeat 2` for
lifetime and error handling changes. For performance changes run
`make -C src bench` and `make -C src profile_vm` (section 13).

## 11. Verifying interpreter independence

Run `make -C src test_vm` or select programs with
`bin/opencomal_tests samples/tests --vm-only recurse.lst proc1.lst`.
Strict mode writes the image with CSAVE, clears both source and compiled
code with `prog_new`, then reads back those bytes for CRUN.
It checks for normal termination, empty stacks before cleanup and
zero entries into `exec_line`, `exec_call` and `calc_exp`. It also reports
call counts, peak running routine depth, NAME reads, indirect calls, stops,
escapes, external links and program replacements.
Strict mode issues CON through the command parser on each suspension.
`--vm-only --escape suspend.lst` injects one masked and one enabled escape
and requires exactly one escape suspension. A trapped error can unwind several frames
without a normal return. Keep deep recursion tests under `samples/vm` so the
recursive interpreter never runs them as part of the differential suite.

Use `bin/opencomal_tests samples/vm --vm-only --reuse modules.lst scopes.lst`
for programs that finish without stopping or replacing themselves. This
mode starts with two ordinary VM runs from source. It saves, clears and
reloads the program once, then executes RUN and CRUN. The test retains
a reference across calls to check program identity, compares allocation
counts and checks that each run loads its own external segments.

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
COMPILE includes scanning, program construction and verification. CRUN
includes binding, execution and runtime cleanup. Child startup and fixture
copying are outside the measurement.

Use `make -C src bench_run BENCH_ITERATIONS=7` to measure repeated RUN.
Each child loads the fixture once, runs it once to warm up, then times
1,000 calls to `prog_run` in the same environment. The harness reports the
median batch time per run. Output goes to the null device. This measures
the default VM path, including per-run setup, execution and cleanup.

During CRUN the profile counts dispatches by opcode, symbol searches,
symbols examined, local variable hits and BC_INDEX frames. It also counts
routine entries, direct resolutions and each kind of paired execution.
A pair counts as one dispatch at its first opcode. `run_allocations` and
`run_bytes` give the count and total requested payload of RUN_POOL
allocations over the run. They exclude allocator overhead and do not
measure peak memory. The [implementation plan](bytecode_full_implementation_plan.md)
records the measurements for milestones 7 and 14.

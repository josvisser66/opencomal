# Bytecode execution inventory

## What runs in the VM

RUN, CRUN and opencomalrun use the VM by default with OCB1 1.8. A single dispatch loop runs main, module
initializers, local and exported routines, external segments, callbacks
and delayed expressions. RESOLVE chooses the binding before the first
argument runs. The signature selects value, REF, NAME, PROC or FUNC
binding. A routine handle captures the code unit and lexical parent.
Numeric scalar value parameters share storage with the activation.
A verified top-level routine can bypass lookup only when the current
scope rules out shadowing at that call.

The VM owns branches, loops, calls, returns, TRAP, RETRY, EXIT and
interruption. STOP and escape preserve the execution for CON. END and
RUN return to the driver for cleanup and, for RUN, program replacement.
The same frames preserve partially evaluated arguments, I/O operations
and DATA expressions across calls, error handling and suspension.

Assignment, REF, FOR, INPUT and READ share checked storage references.
Array indices are checked in order before later subscripts run. A FOR
counter can be a numeric array element. Its index expressions run once
per loop entry. FOR_TEST checks entry and FOR_NEXT increments and branches.
Both return to the dispatcher for interrupt polling. A single literal or
scalar integer subscript can use the same checked offset directly. More
complex expressions retain an index frame. Local variable lookups verify
identifier identity in the current activation before using a cached entry.

Both engines pass evaluated scalars to the same arithmetic, comparison,
conversion, string and built-in functions. Each engine controls operand
order and short circuiting. RND draws after the bounds have run.
Both engines evaluate a single-position substring bound once and
explicit lower and upper bounds separately. They preserve the source
string across a call in a bound. The VM keeps temporary operands on its
stack until a fallible operation succeeds so TRAP can release them on error.

The compiler emits the operands of SYS, formatted and file PRINT, INPUT,
READ, WRITE and file operations in evaluation order. Shared C services
operate on values, variables, files and system state. The statement and
expression reference tables and the EXEC_CALL, EXPR_NATIVE and PRINT_STMT
instructions have been removed.

After verification, the VM can pair an integer literal and ADD, fold ORD
of a literal string and combine a bare TARGET with its STORE. TRACE and
interrupt boundaries retain the individual instructions. See the
[runtime guide](bytecode.md#specializations-after-verification).

## Source and file dependencies

- The compiler and CLOAD produce the same verified program. RUN reuses
  code built from unchanged source. CRUN and CLIST read the installed
  tables. CSAVE alone serializes them. The
  [component guide](bytecode.md#source-files) maps the source files.
- Each run has fresh declarations, stacks, module and STATIC storage,
  DATA cursor and external caches. STOP preserves them for CON. Edits
  and program replacement cancel a suspension. Switching environments
  drops the execution but keeps each environment's program.
- The program owns its line numbers. Programs compiled in the editor
  also keep formatted statements. Use `CSAVE "file.ocb", DEBUG` to save
  that text. A running SYS obfuscate can invalidate the editor's copy
  while the VM finishes with the original code and line numbers.
- External PROC and FUNC files are loaded and compiled as needed. Static
  linkage reuses a unit for one run. Dynamic linkage reloads on each call.
  A RUN statement loads and compiles its replacement program.
- The --recursive option selects the comparison engine. Direct prompt
  commands use the command parser. During STOP, calls into VM routines
  and inspection of NAME bindings use the suspended lexical environment.
- CLOAD validates the file layout before program verification. A failed
  load preserves the current program and any suspension. TRACE carries
  a single on/off operand. The launcher accepts .ocb files and
  --bytecode. Strict tests use the same
  loader after discarding parsed source and compiler output.

## Verification

`make -C src test_vm` checks every .lst in samples/tests and the focused
VM suite. Each strict run saves the image, discards parsed source and
compiler output, reloads the bytes, then checks for empty stacks and
zero entries into `exec_line`, `exec_call` and `calc_exp`. The test build
checks that cleanup releases all direct compiler and VM allocations.
The trapped-store test measures live memory during repeated invalid
stores, string repetitions and VAL conversions.
The empty-loop test injects an escape and checks the resumed counters.
The benchmark programs also run as strict saved images.
The `--vm-only --reuse` tests run each selected program twice from
source and twice after a single CLOAD. They check program identity,
allocation counts, balanced stacks and fresh external linkage.
`make -C src bench_run` measures repeated RUN in one environment.
`make -C src test_clist` checks the listing of the recursive factorial
example and compares CSAVE bytes before and after CLIST. Use
`make -C src bench` for optimized timings and `make -C src profile_vm`
for dispatch, lookup, call and RUN_POOL allocation counts.

All 118 programs in samples/tests run under `--diff-all`. Each engine
gets a fresh process and copies of the same programs and libraries.
`make -C src test_vm` checks the prompt and file tests in both execution
orders. Expected transcripts cover END, STOP, CON, file operations,
recursive factorial, arithmetic, string results and errors at their source
lines. [values.lst](../samples/tests/values.lst) checks scalar result
types, conversions, built-ins, substring changes and trapped errors
against [expected output](../samples/tests/values.expected).
[specialize.lst](../samples/tests/specialize.lst) passes a numeric parameter
through 80 recursive REF calls, traps a failed assignment and exercises
instruction pairs across an injected escape. The command loop tests
check shadowing after STOP and the instruction trace of each pair.
The launcher tests compute expected results for the host integer range,
compare nested and failing RND bounds, and poll KEY$ and INKEY$ on both
the headless system and a pseudo-terminal. They also check saved-image
round trips for all 16 programs in samples/examples and for
samples/game_consoles.lst. The headless SLPL execution test replaces
its single PAGE with NULL in a temporary copy after checking the
unmodified image.

The [syntax report](bytecode_unsupported_report.md)
checks compiler coverage.
See the [implementation plan](bytecode_full_implementation_plan.md) for
test results and the [runtime guide](bytecode.md) for the image layout.

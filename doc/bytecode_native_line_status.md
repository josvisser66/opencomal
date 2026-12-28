# Bytecode execution inventory

## What runs in the VM

RUN, CRUN and opencomalrun use the VM by default with OCB1 1.7. A single dispatch loop runs main, module
initializers, local and exported routines, external segments, callbacks
and delayed expressions. RESOLVE chooses the binding before the first
argument runs. The signature selects value, REF, NAME, PROC or FUNC
binding. A routine handle captures the code unit and lexical parent.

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

Both engines evaluate a single-position substring bound
once and explicit lower and upper bounds separately.

The compiler emits the operands of SYS, formatted and file PRINT, INPUT,
READ, WRITE and file operations in evaluation order. Shared C services
operate on values, variables, files and system state. The statement and
expression reference tables and the EXEC_CALL, EXPR_NATIVE and PRINT_STMT
instructions have been removed.

## Source and file dependencies

- CRUN and CLIST share the OCB1 decoder. CLIST releases its temporary
  unit after listing. A suspended CRUN retains its own unit for CON.
  The [component guide](bytecode.md#source-files) maps the source files.
- CRUN obtains declarations, source locations, formatted lines, parameter
  modes, DATA entry points and code from the image. Editing the original
  source at the prompt invalidates it. SYS obfuscate acts on source when
  present. The decoded run owns its diagnostic text.
- External PROC and FUNC files are loaded and compiled as needed. Static
  linkage reuses a unit for one run. Dynamic linkage reloads on each call.
  A RUN statement loads and compiles its replacement program.
- The --recursive option selects the comparison engine. Direct prompt
  commands use the command parser. During STOP, calls into VM routines
  and inspection of NAME bindings use the suspended lexical environment.
- CSAVE writes the image. CLOAD validates it before installation. The
  launcher accepts .ocb files and --bytecode. Strict tests use the same
  loader after discarding parsed source and compiler output.

## Verification

`make -C src test_vm` checks every .lst in samples/tests and the focused
VM suite. Each strict run saves the image, discards parsed source and
compiler output, reloads the bytes, then checks for empty stacks and
zero entries into `exec_line`, `exec_call` and `calc_exp`. The test build
checks that cleanup releases all direct compiler and VM allocations.
The trapped-store test also measures live memory during execution.
The empty-loop test injects an escape and checks the resumed counters.
The benchmark programs also run as strict saved images.
`make -C src test_clist` checks the listing of the recursive factorial
example and compares CSAVE bytes before and after CLIST. Use
`make -C src bench` for optimized timings and `make -C src profile_vm`
for instruction and symbol lookup counts.

All 115 programs in samples/tests run under `--diff-all`. Each engine
gets a fresh process and copies of the same programs and libraries.
`make -C src test_vm` checks the prompt and file tests in both execution
orders. Expected transcripts cover END, STOP, CON, file operations and
recursive factorial. The [syntax report](bytecode_unsupported_report.md)
checks compiler coverage.
See the [implementation plan](bytecode_full_implementation_plan.md) for
test results and the [runtime guide](bytecode.md) for the image layout.

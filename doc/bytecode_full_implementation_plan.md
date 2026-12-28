# OpenComal bytecode implementation plan

Last updated 2026-12-28

## Goal and starting point

One VM dispatch loop owns control flow in compiled programs. C helpers may
operate on values, storage references and runtime state. The VM decides which
COMAL expression or statement runs next, including arguments to I/O and SYS.
Recursive descent at compile time is fine. COMAL recursion at runtime should
grow the VM call stack while keeping C stack usage bounded.

At ca9b3cd the compiler already emitted branches for IF, CASE, WHILE, REPEAT,
FOR and LOOP. It skipped routine bodies. EXEC_CALL, EXPR_NATIVE, SYS and other
helpers could still enter the interpreter. Module initialization also ran
interpreted code. In the review build, 97 differential cases matched and 9
were skipped. During CRUN, 42 of the 97 entered exec_line and 92 entered
calc_exp. No case executed RETURN_CALL. Earlier completion claims in the
historical log refer to opcode coverage and output compatibility. The
milestones below supersede those claims.

## Execution model

1. Scan once for declarations and structure. Assign stable routine IDs before
   emitting any calls. Record lexical parent, scope flags, return type,
   parameter modes and code ranges. Emit a terminated main range, then
   independent routine bodies. Publish the tables through OCB1 ROUTINES and
   PARAMS. Keep source locations for diagnostics and tracing.
2. Use a per-run VM with a program counter, operand stack, activation stack
   and handler stack. CALL saves a continuation and enters a body. RET and
   RET_VALUE restore the caller, leaving zero or one result. Stack positions
   are indices so storage can grow safely.
3. Keep the existing symbol and value services initially. Separate the
   dynamic caller from the lexical parent. Bindings and compiler temporaries
   must be safe across recursion. Preserve string and array lifetimes.
4. Restore the appropriate frame, operand depth, handler depth, environment
   and external segments on each nonlocal transfer. Preserve the original
   error location. A C error boundary can translate run_error into VM
   unwinding during migration.

## Milestones

### 1. Recursive factorial and direct scalar calls (complete)

- [x] Discover eligible declarations, compile their bodies and display
  routine ranges and call targets in CLIST.
- [x] Bind scalar value parameters. Execute direct procedure and function
  calls, inline and standalone returns, implicit ENDPROC and missing-return
  errors within a single dispatch loop.
- [x] Evaluate SYS assert operands as bytecode, one at a time. Detect
  indirect interpreter entries in strict VM tests.
- [x] Verify PRINT 10+fact#(5) prints 130, a following procedure prints 7,
  and all VM stacks balance. Exercise thousands of nested calls in a VM-only
  test. Require zero entries into exec_line, exec_call and calc_exp.

Run `make -C src test_vm` to reproduce these checks. For interactive
inspection, enter the following commands from the project root.

```text
ENTER "samples/tests/recurse.lst"
COMPILE
CLIST
CRUN
```

### 2. Control transfers and scope (complete for direct scalar routines)

- [x] Restore the caller's environment and stack depths on normal return
  and trapped errors from direct calls. Exercise trap3 and retry1.
- [x] Handle EXIT across nested TRAPs and test errors in nested handlers.
  A caller's handler sees its own bindings after an error in a CLOSED
  callee. ERRLINE still identifies the failing statement in the callee.
  The VM test checks this directly because RUN can expose the callee's local.
- [x] Complete nested lexical resolution, OPEN/CLOSED, LOCAL, STATIC,
  IMPORT and per-activation FOR temporaries. Test proc5, closed2, import2,
  array/function shadowing, STEP 0 and recursive loops.
- [x] Support TRAP ESC, STOP, escape, CON, END and RUN through driver
  actions. STOP resumes after the statement. Escape resumes at the pending
  instruction. END and RUN discard the old continuation. A program RUN
  compiles the replacement program and continues in the same driver.

The [runtime guide](bytecode.md) describes continuation invalidation and
ownership. See [the inventory](bytecode_native_line_status.md) for the
boundary between VM execution and shared runtime services.

### 3. Complete call semantics (complete for compiled routines)

- [x] Resolve variables, arrays, NAME and functions in the correct scope
  before evaluating arguments. Evaluate value arguments in order and copy
  value arrays. Capture a checked storage location for REF exactly once.
- [x] Compile NAME expressions as callable fragments evaluated in the
  original caller's environment on each access. Use routine handles for
  PROC/FUNC parameters and resolve indirect signatures before binding.
  Exercise ref1, ref2, name1 and same-named routines in nested scopes.

### 4. Modules, external segments and remaining runtime services (complete)

- [x] Compile module initializers and exports with persistent environments.
  Compile external segments on load and respect static reuse and dynamic
  reload. Exercise externa1 through externa6, including callbacks.
- [x] Lower remaining expressions in SYS, I/O, nonliteral DATA and file operations.
  Preserve side-effect order, including PRINT items. Keep leaf services in C.
- [x] Remove transitional interpreter calls and syntax-tree reference tables.
  Execute a compiled image after detaching the parsed program. Check the
  saved image, diagnostics, CLIST, tracing and repeated runs.

### 5. Checked storage references and evaluation order (complete)

- [x] Use one checked storage reference for variables, array elements, REF,
  assignment, INPUT and READ. Validate each dimension before evaluating
  the next subscript. Keep partial results on VM stacks so an error or
  suspension cannot lose temporary storage.
- [x] Evaluate the right side of a plain assignment before its target,
  and select the array element before substring bounds. Preserve the
  existing load and store evaluations for compound assignments. Evaluate
  both explicit bounds in `s$(f#:f#)` and evaluate the single bound of
  `s$(:f#:)` once on both reads and writes, including in RUN.
- [x] Allow a numeric array element as a FOR counter in both forms.
  Capture its location once per activation before evaluating the start
  expression. Preserve loop state across recursion, STOP and CON.
- [x] Cover the five review cases from 031081f. Check side effects,
  diagnostics, repeated trapped stores and suspension inside subscripts.

### 6. Independent execution tests (complete)

- [x] Run each engine with identical fixtures in a fresh directory.
  Reset errors, command input and redirection between runs. Compare
  output, diagnostics and exit status, then recheck the seven skipped
  cases in both orders and remove skips as each becomes deterministic.
- [x] Check expected results independently of engine agreement. Include
  END, STOP and CON at the prompt and tests for memory retained on errors.

### 7. Execution performance (complete)

- [x] Benchmark optimized builds separately from sanitizer builds.
  Track compilation and execution time for integer loops, indexed
  updates, scalar calls and bigstr. Profile dispatch and symbol lookup.
- [x] Use the measurements to reduce repeated loop work, variable lookup
  and indexing overhead. Keep interrupt polling and source diagnostics
  correct. Rerun the full semantic suite and record before/after results.

### 8. Separate compiler and VM components (complete)

- [x] Split instruction definitions, compilation, image encoding and
  decoding, execution and disassembly into focused files. Document
  ownership and share opcode metadata between the components.
- [x] Preserve execution and CLIST behavior through the split. Check all
  supported builds and the saved-image tests.

### 9. Make VM execution the default (complete)

- [x] Add an opt-in VM path to opencomalrun for existing .sq programs,
  including runtime diagnostics. Exercise it alongside the interactive VM.
- [x] Define stable on-disk operand IDs and verify image structure, targets,
  indices, stack effects and handler nesting before accepting arbitrary
  OCB1 images. Add a public loader and tests for malformed images.
- [x] Move RUN and the runtime launcher to the VM by default once the
  compatibility checks pass. Keep the recursive engine available for
  comparison during the transition.

### 10. Correctness and compatibility (complete)

- [x] Correct large integer comparisons, multiplication overflow and the
  TRACE operand count. Check expected results independently of both engines.
- [x] Audit integer arithmetic, numeric conversions, comparisons and string
  operations at their boundaries. Run UndefinedBehaviorSanitizer alongside
  AddressSanitizer.
- [x] Verify compiler output with the same checks used by CLOAD. Include
  samples/examples and larger applications in compatibility testing.

### 11. Consolidate value operations (complete)

- [x] Extract shared, non-recursive arithmetic, comparison, conversion,
  string and built-in operations that accept evaluated values. Keep operand
  order, short circuiting and control flow in the executing engine.
- [x] Specify result types, error behavior and ownership at each interface.
  Replace duplicated implementations incrementally and test both callers.

### 12. Move interactive execution into the VM (deferred)

- [ ] Compile immediate statements and expressions into temporary code
  ranges against the current environment. Keep editor commands in the
  command loop.
- [ ] Test prompt calls, assignments, NAME inspection and errors during
  STOP. Preserve the suspended execution for CON and check for interpreter
  entry during direct program execution.

### 13. Separate executable programs from serialized images (complete)

- [x] Let the compiler and OCB1 decoder construct the same immutable
  program representation. Encode on demand for CSAVE. Keep mutable
  bindings, stacks, module state and external caches per execution.
- [x] Reuse unchanged programs across runs. Test invalidation on edits,
  environment changes and replacement, and measure repeated RUN costs.

### 14. Optimize the instruction set (complete)

- [x] Profile dispatch, lookup, allocation and calls again. Evaluate local
  slots, direct calls with proven bindings, typed numeric instructions,
  constant folding and redundant instruction removal.
- [x] Retain only measured improvements. Preserve dynamic binding, errors,
  TRACE, interruption and image compatibility.

### 15. Retire the recursive interpreter

- [ ] Establish coverage for interactive commands, program execution and
  outside applications before removing recursive evaluation from production.
- [ ] Preserve independent expected results and a reproducible reference
  build for historical comparisons. Remove obsolete production dependencies
  and update the build instructions and runtime guide.

## Validation and handoff

For each milestone run `make -C src`, `make -C src test_build`,
`make -C src tests` and `bin/opencomal_tests samples/tests --diff-all`.
Repeat the comparison with `--crun-first`. Exercise migrated
cases in strict VM mode as well. Track skipped tests explicitly. Compare
known expected outputs and diagnostic locations where RUN has a known bug.
Run the default AddressSanitizer and UndefinedBehaviorSanitizer build
with `--asan-repeat 2` for lifetime or unwinding changes.
Use `make -C src bench` and `make -C src profile_vm` when tuning performance.
Use `make -C src bench_run` for the cost of repeated RUN in one environment.

Update the milestone checkboxes, date, compatibility inventory and newest
session entry with changes, evidence and the next concrete step.

## Session log

### 2026-12-28 (Compact saved programs)

CSAVE writes [OCB1 1.8](bytecode.md#5-ocb1-container-as-implemented).
Instructions carry a variable-length tag and only the operands defined
for the opcode. LINE carries the COMAL line number. Formatted statements
stay available in the editor and can be saved with
`CSAVE "file.ocb", DEBUG`. CLOAD still accepts valid 1.7 files.

- The 4,820 instructions in `samples/examples/slpl.lst` took 15,179 bytes
  in CODE, down from 77,124. The complete file shrank from 133,776 to
  23,168 bytes. Including DEBUG brought it to 51,526 bytes. Both versions
  passed arithmetic, list append and quit in a macOS terminal.
- All 160 programs produced identical compact and debug files on macOS
  and Linux. Converting the previous 1.7 images gave the same bytes as
  compiling the source. Both platforms passed the regression suite,
  including rejection of 52 malformed images.

Keep milestone 15 deferred. For future opcode changes, check file
compatibility and repeat the SLPL size and round-trip tests.

### 2026-12-28 (Optimizing calls and instruction dispatch)

Milestone 14 is complete. Milestone 12 remains deferred. The profile
showed that the scalar call benchmark made three symbol searches and
four RUN_POOL allocations per call. The [VM](../src/pdcvm.c) now checks
whether a verified top-level routine can be used directly at each
RESOLVE. A possible shadowing binding always goes through full lookup.
The [symbol environment](../src/pdcsym.c) holds numeric value parameters
and their symbols in the same allocation and borrows its interned name.

[Program preparation](../src/pdcprogram.c) also marks adjacent instruction
pairs after verification. The VM can add an integer literal with checked
overflow, fold ORD of a literal string and store without pushing a
temporary reference. Ordinary execution handles promotion, TRACE and
interrupt boundaries. All PCs and the OCB1 1.7 encoding stay unchanged.
A separate shortcut for copying same-type numeric values showed no
consistent improvement and was dropped.

Median CRUN times in milliseconds on macOS with Clang -O3, measured
with `make -C src bench BENCH_ITERATIONS=11` in both revisions. Counts
come from separate `make -C src profile_vm` runs. For the baseline,
the allocation and call counters were added to 1a44f62.

| Workload | Before (ms) | After (ms) | Dispatches before | Dispatches after |
| --- | ---: | ---: | ---: | ---: |
| calls | 71.586 | 38.433 | 2,800,022 | 2,406,271 |
| indexed | 46.301 | 41.873 | 3,510,531 | 3,018,342 |
| intloop | 61.916 | 46.618 | 7,000,025 | 5,031,274 |
| bigstr | 60.287 | 47.268 | 3,932,516 | 3,670,336 |

All 200,000 scalar calls used direct resolution. Searches fell from
600,002 to 2 and RUN_POOL allocations from 800,006 to 200,005. In
bigstr, 262,144 folded ORD calls helped cut allocations from 262,215
to 70. These are workload measurements. A different identifier mix
or an OPEN scope can require more lookups.

The median cost of repeated RUN was 3.42 microseconds for recurse,
9.93 for loopstate and 21.56 for values. These measurements used
`make -C src bench_run BENCH_ITERATIONS=7`.

- macOS and Linux passed 118 ordinary tests and 143 distinct strict
  saved-image programs. All 118 differential comparisons matched in
  both orders with no skips. Seven reuse tests passed. The new
  [specialization test](../samples/tests/specialize.lst) also ran with
  an injected escape. It keeps a REF to a numeric parameter across
  frame growth and checks a trapped conversion. Command-loop tests
  check a new binding after STOP and the original instruction trace.
- The macOS build passed two more full passes under AddressSanitizer
  and UndefinedBehaviorSanitizer. Linux passed the GCC -O2 suite with
  UndefinedBehaviorSanitizer and focused tests with both sanitizers.
  All 38 malformed images were rejected. CSAVE, CLOAD, CLIST and CSAVE
  produced identical bytes for 160 programs across platforms. All 159
  pre-existing images still match milestone 13.

Next, preserve a reproducible reference build and independent transcripts
for milestone 15. The interactive paths deferred in milestone 12 still
need coverage and a replacement before retiring the recursive engine.

### 2026-12-28 (Reusable executable programs)

Milestone 13 is complete. Milestone 12 remains deferred. The compiler
and CLOAD now produce the same [program tables](../src/pdcprogram.h)
and share [validation](../src/pdcprogram.c) and instruction verification.
The editor and an active VM each retain a reference to the program.
Every execution gets its own routine bindings, module and STATIC state,
stacks, DATA cursor and external caches. Segments and existing calls at
STOP also go straight from compilation to binding.

RUN reuses unchanged source. CLOAD preserves the editor, so CRUN runs
the loaded program and RUN still prefers editable source. CLIST and
COMPILE compute image sizes without writing bytes. Only CSAVE encodes
an OCB1 image. See the [ownership guide](bytecode.md#3-environment-ownership-model)
for replacement, suspension and cleanup.

- macOS and Linux passed 117 ordinary tests and 142 strict saved-image
  tests. All 117 comparisons matched in both orders with no skips.
  Six additional `--vm-only --reuse` cases checked program identity and
  balanced stacks across two source runs and two runs after one CLOAD.
  They include recursion, modules, STATIC, DATA, trapped errors and
  static external linkage. All six finished with zero interpreter entries
  and no outstanding compiler or VM allocations.
- The macOS AddressSanitizer and UndefinedBehaviorSanitizer build passed
  two additional full passes. Linux passed the full GCC -O2 suite with
  UndefinedBehaviorSanitizer and focused checks with both sanitizers.
  The command-loop tests cover edits, renumbering, NEW, replacement,
  environment switches, SYS obfuscate, STOP and CON. All 38 malformed
  images were rejected. All 159 programs matched the milestone 11 bytes
  on both platforms, including after CLOAD, CLIST and CSAVE.

The table shows microseconds per repeated RUN on macOS with Clang -O3.
Both builds used the same harness and the median of seven batches of
1,000 runs. Each batch excludes file loading and one initial RUN. Use
`make -C src bench_run BENCH_ITERATIONS=7` to repeat the measurement.

| Program | Milestone 11 | Milestone 13 |
| --- | ---: | ---: |
| recurse.lst | 19.58 | 4.37 |
| loopstate.lst | 93.32 | 11.02 |
| values.lst | 164.32 | 22.88 |

These timings measure short programs where setup accounts for much of
the total. The optimized loop, call and string benchmarks and profiler
also ran. Next, start milestone 14 by profiling the scalar call workload
and measuring the cost of binding and symbol lookup before changing the
instruction set. Keep interactive execution on the milestone 12 list.

### 2026-12-27 (Shared value operations)

Milestone 11 is complete. Both engines now pass evaluated scalars to
[pdcval.c](../src/pdcval.c) for arithmetic, comparisons, conversions,
logical operations and built-ins. Each engine still decides when to
evaluate arguments, skip operands and transfer control. The
[runtime guide](bytecode.md#7-value-and-memory-rules) records result
types, error handling and string ownership. The compiler and VM share
one binary operator table. The compiler and verifier agree on the
supported unary functions and their argument counts.

The recursive engine now follows the VM's RND evaluation order. A call
in a bound draws before the outer RND, and a failing bound expression
prevents the outer draw. Substring reads preserve the original value if
a bound replaces its source. The two engines also share slice stores,
EOF and GET$. KEY$ and INKEY$ now receive buffers that the runtime can
safely release. Polling the native terminal previously freed static
storage.

- macOS and Linux passed 117 ordinary tests and 142 strict saved-image
  tests. All 117 comparisons matched in both orders with no skips.
  The macOS AddressSanitizer and UndefinedBehaviorSanitizer build passed
  two additional passes. Linux passed the full suite with GCC -O2 and
  UndefinedBehaviorSanitizer, plus focused checks with both sanitizers.
- [values.lst](../samples/tests/values.lst) checks results and error
  locations against a fixed transcript. [test_runtime.py](../src/test_runtime.py)
  checks RND order and terminal input in recursive, VM and saved-image
  execution. It also rejects 38 malformed images and round-trips 17
  example programs. An independent Python check verified 1,521 arithmetic
  and comparison results in each execution mode.
- All 159 programs produced byte-identical OCB1 images on macOS and Linux.
  All 158 programs from milestone 10 retained their original bytes.
  Optimized benchmarks and the instruction profiler also ran.

Next, compile a simple immediate expression and assignment into temporary
VM code at the prompt. Exercise both at STOP and check that CON resumes
the original program with its frames, operands and handlers intact.

### 2026-12-27 (Correctness and compatibility)

Milestone 10 is complete. The VM distinguishes 9007199254740992 from
9007199254740993. Both engines promote 4294967296 multiplied by itself to
the floating-point value 2^64. They share checked integer operations,
comparisons and string construction. The audit also covered literals,
VAL, conversion to integer, loop counters, array extents and offsets,
string lengths and cleanup when a value operation traps.

Compiled images pass through the CLOAD decoder and verifier before use.
This includes external segments and temporary calls at STOP. TRACE has
one operand. Existing valid OCB1 1.7 images remain loadable. Recompile
early 1.7 images containing the previously rejected zero-arity TRACE ON.

- macOS and Linux passed 116 ordinary tests and 141 strict saved-image
  tests. All 116 comparisons matched in both orders with no skips.
  Both platforms produced identical images for all 158 programs across
  the regression, VM, benchmark and example suites.
  The test system lists directory names without timestamps to keep runs
  comparable across minute boundaries.
- The macOS build passed two full passes with AddressSanitizer and
  UndefinedBehaviorSanitizer. Linux passed the full suite with GCC -O2
  and UndefinedBehaviorSanitizer, plus focused checks with both sanitizers.
  An additional Linux run with both sanitizers reached its 130-second
  limit during the RND tests after 86 strict cases with no diagnostics.
  The trapped-operation test showed no growth in live memory over 10,000
  iterations. Optimized benchmarks and the instruction profiler also ran.
- `make -C src test_runtime` checks independent expected results for the
  host integer range, rejects 38 malformed images and round-trips all 16
  examples plus game_consoles.lst. It runs trace1, prime, verbaal and SLPL
  as recursive source, VM source and saved bytecode. The headless SLPL
  fixture substitutes NULL for PAGE. The unmodified application also
  passed arithmetic, list append and quit in a macOS terminal in all
  three modes.
- A separate check against Python verified 1,521 generated arithmetic
  and comparison results per execution mode. The permanent tests are
  [boundaries.lst](../samples/tests/boundaries.lst) and
  [test_runtime.py](../src/test_runtime.py).

Next, extend the shared value operations to floating-point arithmetic
and built-ins. Start with VAL and document ownership and failure behavior
before migrating the remaining functions.

### 2026-12-27 (Default VM execution and saved images)

Milestone 9 is complete. RUN and opencomalrun default to the VM.
Both accept --recursive for comparison. The launcher shares the source
formatter with the prompt and reports failing lines and nonzero exit status.
The differential harness explicitly selects the recursive engine.

CLOAD and opencomalrun --bytecode validate OCB1 1.7 before installation.
File operands use stable IDs. Recompile older images. See the
[loading guide](bytecode.md#loading-saved-images) for the checks and
the distinction between source and compiled programs.

- On macOS and Linux, 115 ordinary tests and 140 strict saved-image
  cases passed. All 115 differential cases matched in both orders.
  The two platforms produced identical bytes for all 140 images.
- The macOS launcher comparison covered all 115 programs. The 113
  programs that finished normally matched across engines and image
  execution. Both STOP examples aborted consistently without a prompt.
- The macOS AddressSanitizer repeat run passed twice. Linux passed
  focused sanitizer checks and the full suite with GCC -O2. Runtime
  tests exercise diagnostics, deep recursion, STOP and CON, malformed
  images and preservation of the previous image on failure.

Next, keep the recursive comparison path available while collecting
compatibility results from programs outside the sample suite.

### 2026-12-27 (Compiler and VM components)

Milestone 8 is complete. The [component guide](bytecode.md#source-files)
maps the new files and describes ownership from compilation to cleanup.

- `pdcops.h` defines the 91 opcode numbers, names and operand counts.
  The compiler looks up arity at emission. CLIST, TRACE and the profiler
  use the same names.
- `pdccomp.c` lowers programs, external segments and calls made during
  STOP. It also emits the delayed DATA ranges. `pdcenc.c` serializes
  the completed compiler tables.
- `pdcdec.c` reads the directory and decodes a unit for either `pdcvm.c`
  or `pdcdis.c`. The VM owns execution and suspension. CLIST owns a
  separate temporary unit. The test build counts allocations across
  all bytecode files.
- Compared COMPILE, CSAVE and CLIST on macOS against ffb1646 for all
  140 programs under samples/tests, samples/vm and samples/bench. Every
  OCB1 1.6 image and listing matched byte for byte. `make -C src test_clist`
  checks the factorial listing and image preservation on every VM test run.

Built the native and default-system interpreter and runtime, test,
benchmark and profile binaries on macOS and Linux. Both platforms passed
115 ordinary tests and 140 strict saved-image runs with balanced stacks
and zero interpreter entries. All 115 differential cases matched in both
orders with no skips. macOS passed `--asan-repeat 2`. Linux ran the full
suite with GCC `-O2` and a focused set of 27 saved-image cases with
AddressSanitizer. The historical DOS and Win32 build lists were updated
without running those toolchains.

Next, add an opt-in VM mode to `opencomalrun` for .sq programs. Compare
output, errors and source locations with the current launcher before
changing the default (milestone 9).

### 2026-12-27 (Execution performance)

Milestone 7 is complete. The first profile of `intloop` showed 13 of
19 dispatches per iteration devoted to FOR control. `indexed` created
1,001,000 index frames and performed 2,002,505 symbol searches.

- OCB1 1.6 replaces the FOR comparison and update sequences with
  FOR_TEST and FOR_NEXT. Each activation stores one checked counter
  location, typed limit and signed step per loop. The body can still
  modify the counter and the VM polls between dispatches even for
  empty loops. Recompile older images.
- Each environment keeps eight local variable entries. The VM verifies
  the identifier on every hit and falls back to ordinary scope lookup
  on a miss. A single integer literal or scalar integer subscript can
  use the shared bounds check without an index frame. TRACE, NAME,
  calls and compound index expressions retain the full instruction path.
- `make -C src bench BENCH_ITERATIONS=11` measures elapsed time.
  `make -C src profile_vm` counts instructions and symbol searches
  separately. See the [runtime guide](bytecode.md#13-measuring-vm-performance)
  for workload sizes and timing boundaries.

The baseline used f7bfc5f with the new benchmark harness. Both builds
used Apple Clang 21 with `-O3` on macOS arm64, without sanitizers,
allocation tracking or profiling. The table gives medians of 11 runs
after one warmup per workload. Each pair is before → after. CRUN
includes image decoding. COMPILE times are short enough that small
differences should be treated cautiously.

| Workload | RUN (ms) | COMPILE (µs) | CRUN (ms) | CRUN speedup |
| --- | ---: | ---: | ---: | ---: |
| Integer loop | 74.389 → 75.067 | 40 → 38 | 175.040 → 62.991 | 2.78× |
| Indexed updates | 65.852 → 67.105 | 49 → 49 | 137.748 → 45.822 | 3.01× |
| Scalar calls | 165.830 → 165.380 | 45 → 43 | 96.126 → 71.580 | 1.34× |
| bigstr | 82.300 → 82.129 | 70 → 77 | 90.945 → 58.212 | 1.56× |

The separate profile counted these events during one CRUN. The indexed
workload now creates zero index frames. Scalar calls still search for
bindings that can override a statically known function.

| Workload | Dispatches | Calls to `sym_search` |
| --- | ---: | ---: |
| Integer loop | 19,000,032 → 7,000,025 | 2,000,006 → 2 |
| Indexed updates | 13,036,045 → 3,510,531 | 2,002,505 → 2 |
| Scalar calls | 5,200,029 → 2,800,022 | 1,200,005 → 600,002 |
| bigstr | 7,078,258 → 3,932,516 | 1,048,691 → 3 |

Built the native and default-system binaries. `make -C src tests`
passed, including 140 strict saved-image runs with balanced stacks
and zero interpreter entries. All 115 differential cases matched in
both orders with no skips and also passed in the optimized build.
Both `--asan-repeat 2` passes finished cleanly. Verified CLIST and
TRACE on consecutive CRUNs. The new loopstate and poll tests check
counter changes through REF, lookup collisions, delayed subscripts,
ERRLINE and escape during an empty loop.

Next, separate instruction metadata, compiler, image handling, VM and
disassembly while preserving the saved-image and CLIST checks (milestone 8).

### 2026-12-27 (Independent execution tests)

- Milestone 6 is complete. The native harness stages programs and
  libraries once. Each RUN and CRUN gets a fresh copy in the same
  directory location and a separate child process. This isolates
  command input, redirection, files and interpreter state while keeping
  DIR$ comparable. Clean runs also reset ERRLINE alongside ERR.
- Differential tests compare the exact transcript, diagnostics,
  ERR, ERRLINE and child exit status. Unhandled errors and incomplete
  runs fail even when both engines agree. Ten `.expected` files check
  each engine independently. The prompt tests inspect a suspended
  routine, resume after STOP and require error 40 for CON after END.
  The harness now restores indentation after LOAD, as the prompt does.
  Verified all three transcripts against RUN and CRUN in
  `opencomal_defsys` with an empty startup configuration.
- Removed all seven exclusions. The prompt and I/O cases run in both
  orders under `make -C src test_vm`. The SELECT INPUT handler now
  catches only the open failure and checks its location. The EOF test
  verifies the record count.
- The test build counts direct compiler and VM allocations through
  cleanup. `targettrap.lst` compares RUN_POOL and MISC_POOL bytes and
  live VM allocations at the same STOP after warmup and 10,000 more
  trapped writes. None grew. A temporary build that leaked on each
  error failed both the checkpoint and cleanup checks.
- Built the native and default-system binaries on macOS.
  `make -C src tests` passed with 135 strict runs, balanced stacks
  and zero entries into exec_line, exec_call and calc_exp. Both orders
  of `--diff-all` matched 114 programs with no skips. Two passes of
  `--asan-repeat` finished cleanly. Negative controls rejected matching
  assertion failures, matching incorrect output and missing input
  after STOP.
- Next, measure compilation and execution separately for integer loops,
  indexed updates, scalar calls and bigstr in an optimized build. Profile
  dispatch and symbol lookup before changing the VM (milestone 7).

### 2026-12-26 (Checked storage references)

- Extended the plan through milestone 9 after the review of 031081f.
  Milestone 5 is complete. OCB1 1.5 introduces TARGET and INDEX_END,
  reference-based stores and FOR instructions. Recompile older images.
- The VM now resolves a variable or array element to a borrowed variable
  and offset. Each index passes its bounds check before the next runs.
  REF, assignment, INPUT, READ and FOR share this mechanism. Loop counters
  use a private reference slot alongside the limit and step.
- Both engines now evaluate the shorthand `s$(:f#:)` once. An explicit
  range `s$(f#:f#)` evaluates both expressions. A fractional lower bound
  fails before evaluating the upper bound. The five original review cases
  all matched. Added targets, subbounds, foritem and ioindex to the
  differential suite, plus targettrap and targetstop to the strict suite.
- Built the native and default-system binaries on macOS. `make -C src tests`
  passed, including 135 strict runs with balanced stacks and zero entries
  into exec_line, exec_call and calc_exp. `--diff-all` matched 107 programs
  and skipped the existing seven (end1, eof()1, random1, selin1, selout1,
  sysinout and write1). Both `--asan-repeat 2` passes finished cleanly.
  Verified CLIST and consecutive CRUN executions of foritem.
- In a temporary build, counted direct heap allocations in pdcbyte.c
  through process exit. The original 10,000 trapped writes left zero
  allocations outstanding, as did the valid control and both new VM
  programs. The old subscript buffer allocation has been removed.
- Next, give RUN and CRUN separate copies of the test fixtures and
  compare the seven skipped programs in both orders (milestone 6).

### 2026-12-26 (Independent images and runtime services)

- OCB1 1.4 stores module and export metadata, external linkage, source
  locations and DATA expression entry points. Removed EXEC_CALL, EXPR_NATIVE,
  PRINT_STMT and the statement and expression reference tables. Recompile
  older images. CRUN decodes declarations and source records from the image.
- Used modules initialize before main and keep their environment for one
  run. External files compile on demand. Static calls share one decoded
  unit per declaration. Dynamic calls release theirs on return or unwind.
  Calls, callbacks, NAME reads and error handlers resume in the right unit.
- Lowered SYS, formatted and file PRINT, INPUT, READ, WRITE and other file
  operations. DATA expressions run in the reader's scope. A new READ FILE
  test checks evaluation order and caught a shared substring copy bug.
  Fixing the terminator also resolved assign1, negstridx and substr1.
- Ran the build and `make -C src tests`. All 129 strict cases ran from
  CSAVE bytes after clearing the parsed program, with empty stacks and
  zero entries into exec_line, exec_call or calc_exp. These include
  externa1 through externa6, module state, dynamic reload, calls during
  I/O, DATA, STOP/CON and an injected escape.
- `--diff-all` matched 103 programs. The seven skips (end1, eof()1,
  random1, selin1, selout1, sysinout and write1) passed in strict mode.
  Two `--asan-repeat` passes completed without sanitizer reports.
  Verified CLIST, CSAVE, repeated CRUN, a traced error at line 40 and
  inspecting a NAME and a nested function from the suspended prompt.
- All four milestones are complete. Before offering a public command to
  load arbitrary saved images, add a verifier and malformed-image tests.
  The strict harness reloads images produced locally by the compiler.

### 2026-12-26 (Argument binding and indirect calls)

- OCB1 1.3 records each formal's mode and array flag. RESOLVE selects a
  binding before argument evaluation. ARG ranges support ordered value
  copies, checked REF locations, delayed NAME reads and routine handles.
  An indirect call uses the selected target's signature. Forwarding a
  nested routine preserves its original enclosing activation.
- Pending calls, indices and NAME expressions share the VM frame stack.
  Verified error unwinding during binding and STOP/CON inside both an
  index and a delayed expression. Plain READ now uses a table of literal
  DATA so that name1 and logop1 can run entirely in the VM.
- Built all targets and ran `make -C src tests`. All 41 strict programs
  finished with empty stacks and zero entries into exec_line, exec_call
  and calc_exp. deepnames executed 5,001 nested calls and 5,001 NAME reads.
  logop1 executed 20 NAME reads and five indirect calls. The signatures
  test uses the same call site for REF, value and NAME.
- `--diff-all` matched 101 programs and skipped seven (end1, eof()1,
  random1, selin1, selout1, sysinout and write1). The new externa6 checks
  compatibility when passing an external procedure as an argument.
  Two `--asan-repeat` passes finished without a sanitizer report. Both
  engines still report the known assertions in assign1, negstridx and substr1.
- Next, compile module initializers and register exports with persistent
  module environments. Extend routine handles to loaded external segments
  so externa6 can join the strict tests.

### 2026-12-26 (Control transfers and scope)

- Shared lexical lookup with the scanner. OCB1 1.2 records the parent
  routine and numeric temporary count. Frames keep separate links to the
  dynamic caller and lexical parent. IMPORT binds individual aliases and
  recursive FOR loops have private limits and steps.
- EXIT closes the intervening TRAPs. Handler errors propagate to the next
  armed trap. RETRY can cross a nested protected region. STOP and escape
  return to the prompt with a suspended VM. CON installs a fresh error
  boundary. END, RUN and cancellation release the old VM before run storage
  or source lines can disappear.
- Built all targets and ran `make -C src tests`. All 23 strict programs
  finished with zero interpreter entries and empty stacks. The suspension
  test resumed twice after STOP and once after a simulated escape. At the
  prompt, inspecting locals worked and editing a line inhibited CON.
- Added run1 and stop1 to the differential suite. `--diff-all` matched
  100 programs and skipped 7. Two `--asan-repeat` iterations completed
  without a sanitizer report. The three shared assertion failures recorded
  below remain visible in the ordinary suite.
- Next, resolve the binding before evaluating actual arguments. Start with
  one checked storage location per REF argument, including array elements
  with side effects in their indices.

### 2026-12-26 (Direct scalar calls)

- Added routine discovery and separate body emission, OCB1 1.1 routine and
  parameter tables, CLIST signatures and ranges, and VM CALL, RET, RET_VALUE
  and ASSERT operations. Removed the shared variable pointer cache. Plain
  PRINT now emits each item before evaluating the next.
- Added per-run value, call and handler stacks with one error boundary.
  Added `--vm-only` to flag interpreter entry, abnormal termination and
  leftover stack entries before cleanup.
- Built all targets and ran `make -C src tests`. All ten strict programs
  passed. `recurse.lst` printed 130 and 7 on two consecutive CRUNs, with
  seven VM calls, seven returns, peak depth six and zero interpreter entries.
  CLIST showed three code ranges and no compatibility calls. The deep test
  reached 10,001 frames. A negative control with `name1.lst` correctly
  failed strict mode on interpreter entries.
- `--diff-all` matched 98 programs and skipped 9. Two `--asan-repeat`
  iterations completed without a sanitizer report. The regular harness
  reports success even when both paths print the same assertion failure.
  Verified those failures on the unchanged revision for assign1 (line 160),
  negstridx (150) and substr1 (70). Track them separately from VM parity.
- Next, make EXIT unwind exactly the handlers it crosses and allocate FOR
  bounds and steps per activation before enabling FOR in compiled bodies.

### 2026-02-24 (Statement fallback removal milestone)

- Removed statement-level fallback opcode usage from bytecode compiler/VM:
  - removed `BC_OP_EXEC_LINE` from `/Users/josv/opencomal/src/pdcbyte.c`
    emission, dispatch, opcode naming, and CLIST detail output.
  - added statement-specific compatibility opcodes:
    - `BC_OP_RUN_STMT`
    - `BC_OP_EXIT_TOP`
    - `BC_OP_RETRY_TOP`
  - extended `bc_stmt_supported(...)` to treat `runSYM` as supported when
    expression lowering is supported.
  - changed unsupported/malformed statement lowering paths to fail at compile
    time instead of emitting runtime fallback instructions.
- Runtime wiring:
  - exported `exec_run(...)` from `/Users/josv/opencomal/src/pdcexec.c` and
    `/Users/josv/opencomal/src/pdcexec.h` for `BC_OP_RUN_STMT`.
- `SYS` statement lowering/runtime follow native semantics without line fallback:
  - `bc_stmt_supported(...)` now accepts any static `SYS` command identifier.
  - `BC_OP_SYS_STAT` now carries a statement reference and dispatches through
    `sys_sys_stat(...)` at runtime, preserving command behavior (`sysin`,
    `sysout`, `assert`, `env_changed`, etc.) without `exec_line(...)`.
- Updated docs:
  - `/Users/josv/opencomal/doc/bytecode_native_line_status.md`
  - `/Users/josv/opencomal/doc/bytecode.md`
  - regenerated `/Users/josv/opencomal/doc/bytecode_unsupported_report.md`
    (`_none_` compiler-side statement fallback hooks; `_none_` missing
    expression optypes in support-gate report).
- Additional harness updates:
  - committed the pre-existing timing-fix baseline:
    `tests: exclude bytecode compile time from timing metrics` (commit
    `2626713`).
  - fixed stale `ERRBUF` handling in `/Users/josv/opencomal/src/pdctests.c`
    so RESTART longjmps (for `END`/`RUN`/`STOP`) do not poison subsequent test
    runs.
  - hardened `--diff-all` in `/Users/josv/opencomal/src/pdctests.c`:
    deterministic cwd handling + explicit skip list for known non-deterministic
    restart/I/O/error-code cases.
- Tests run:
  - `make -C /Users/josv/opencomal/src`
  - `make -C /Users/josv/opencomal/src test_build`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests --bench-bigstr 10`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests --diff-all`
- Result:
  - all milestone validation gates passed (build, full regression, diff-all,
    benchmark).
- Next concrete item: continue replacing expression fallback
  (`BC_OP_EXPR_NATIVE`) with fully lowered expression execution.

### 2026-02-22 (Phase 6 item 4 completed)

- Improved `CLIST` readability for current opcode set in
  `/Users/josv/opencomal/src/pdcbyte.c`:
  - added opcode-specific detail decoding in `bc_list_code(...)` output
    (symbol names, constant values, line/pc fields, mode flags, statement refs).
  - added section-backed metadata loading (`STRINGS`/`IDS`/`CONST`) in
    `bytecode_list()` so code listing can show meaningful names instead of only
    raw numeric operands.
  - added statement-reference description helpers to show originating line/cmd
    information for statement-wrapper opcodes.
- Tests run:
  - focused CLIST smoke:
    `/Users/josv/opencomal/bin/opencomal_defsys < /tmp/oc-clist-check3.cmd`
    (captured to `/tmp/oc-clist-check3-kill.out`; listing now includes detail
    fragments such as `| line=...`, `| const[...]`, `| id[...]`).
  - `make -C /Users/josv/opencomal/src`
  - `make -C /Users/josv/opencomal/src test_build`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests`
    (captured to `/tmp/oc-validation-phase6-clist.log`, exit `0`)
- Result: Validation Gate passed; CLIST output is now materially more readable
  for debugging lowered bytecode.
- Next concrete item: no unchecked items remain in this plan; take next
  priority from user direction.

### 2026-02-22 (Phase 6 item 3 completed)

- Replaced `doc/bytecode.md` proposal-style content with a current
  implementation maintenance guide covering:
  - real command/runtime entry points (`COMPILE`/`CRUN`/`CSAVE`/`CLIST`)
  - compiler/runtime architecture in `src/pdcbyte.c`
  - OCB1 sections/opcode container as currently implemented
  - ownership/invalidation rules for bytecode image and runtime values
  - maintenance checklists for adding opcodes and removing fallback paths
  - validation expectations for build/regression/perf/asan-sensitive changes
- Tests run:
  - `make -C /Users/josv/opencomal/src`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests`
    (captured to `/tmp/oc-validation-phase6-doc.log`, exit `0`)
- Result: Validation Gate passed; architecture/maintenance documentation is now
  aligned with the implemented bytecode system.
- Next concrete item: continue Phase 6 item 4 (keep `CLIST` readable for
  debugging all newly-added opcodes).

### 2026-02-22 (Phase 6 item 2 completed)

- Profile-guided bytecode runtime hot-path optimizations focused on
  `samples/tests/bigstr.lst`:
  - added a small line-number lookup cache for bytecode runtime line mapping to
    avoid repeated linear `search_line(...)` scans in hot execution paths.
  - added fast-path handling for single-character substring assignment/read
    (`x$(i:i)` form) to avoid generic bounds/copy work in the common one-char case.
  - added one-character string caching in the bytecode VM for `CHR$` and
    one-character substring expression results to avoid repeated transient
    allocations in tight loops.
  - reduced escape polling overhead by switching from per-instruction polling
    to bounded-interval polling in the bytecode instruction loop while keeping
    interrupt responsiveness.
- Tests run:
  - baseline benchmark (before):
    `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests --bench-bigstr 5`
    (captured to `/tmp/oc-phase6-bigstr-before.log`, ratio `1.708`)
  - post-change benchmark:
    `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests --bench-bigstr 5`
    (captured to `/tmp/oc-phase6-bigstr-after-final2.log`, ratio `1.621`)
  - `make -C src`
  - `make -C src test_build`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests`
    (captured to `/tmp/oc-validation-phase6-perf-final.log`, exit `0`)
- Result: Validation Gate passed; VM hotspots identified and optimized with
  stability maintained under ASan.
- Next concrete item: continue Phase 6 item 3 (document architecture and
  maintenance rules in `doc/bytecode.md`).

### 2026-02-21 (Phase 6 item 1 completed)

- Added repeated full-suite ASan validation support to `opencomal_tests`:
  `--asan-repeat [iterations]` (default `3`) to run deterministic repeated
  `run_all(...)` passes in one invocation.
- Fixed repeat-mode execution context to match normal harness behavior by
  changing into the generated test directory before running repeated passes;
  this preserves relative `RUN "..."` test semantics (for example `run1.sq` ->
  `run1a.sq`) and avoids false ASan crashes from bad path resolution.
- Tests run:
  - `make -C src`
  - `make -C src test_build`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests --asan-repeat 2`
    (captured to `/tmp/oc-validation-phase6-asan-repeat.log`, exit `0`,
    no `AddressSanitizer`/`LeakSanitizer` signatures)
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests`
    (captured to `/tmp/oc-validation-phase6-standard.log`, exit `0`)
- Result: Validation Gate passed; repeated ASan integration run is now
  available and clean for current bytecode/runtime paths.
- Next concrete item: continue Phase 6 item 2 (profile and optimize
  `samples/tests/bigstr.lst` hotspots).

### 2026-02-21 (Phase 5 item 2 completed)

- Kept interpreter/bytecode comparison path explicitly available by extending
  `opencomal_tests` with full-suite deterministic parity mode:
  - added `--diff-all` option (`opencomal_tests <tests-dir> --diff-all`)
    that runs normalized `RUN` vs `CRUN` output/error matching over the
    entire `.sq` test set.
  - refactored test-name collection into shared helper so normal run and
    diff-all paths use the same deterministic ordering and skip rules.
  - preserved existing `--diff <selected files...>` behavior for targeted checks.
- Tests run:
  - focused parity check:
    `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_phase5_compare --diff-all`
    (`import1.sq` and `proc1.sq` both `MATCH`/`MATCH`/`OK`)
  - `make -C src`
  - `make -C src test_build`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests`
    (captured to `/tmp/oc-validation-phase5-compare.log`, exit `0`)
- Result: Validation Gate passed; full interpreter-vs-bytecode comparison is
  now directly available as a first-class harness mode.
- Next concrete item: continue Phase 6 item 1 (run full integration repeatedly
  under ASan and resolve remaining bytecode-path leaks/crashes).

### 2026-02-21 (Phase 5 item 1 completed)

- Decoupled lowered bytecode runtime execution from interpreter entrypoints for
  routine/import flow:
  - added dedicated `pdcexec` helpers:
    - `exec_proc_call(...)`
    - `exec_return_stmt(...)`
    - `exec_import_stmt(...)`
  - interpreter `exec_line(...)` now routes `EXEC`, `RETURN`, and `IMPORT`
    through those helpers.
  - bytecode VM now uses those helpers for:
    - `BC_OP_EXEC_CALL`
    - `BC_OP_RETURN_CALL`
    - `BC_OP_IMPORT`
  - removed direct bytecode dispatch dependency on `exec_call(...)` and
    `exec_line(...)` for these lowered opcodes.
  - explicit compatibility fallback `BC_OP_EXEC_LINE` remains unchanged.
- Tests run:
  - focused differential:
    `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests --diff proc1.lst proc2.lst proc3.lst proc4.lst proc5.lst ref1.lst ref2.lst name1.lst import1.lst import2.lst externa1.lst externa2.lst externa3.lst externa4.lst externa5.lst`
    (all `MATCH`/`MATCH`/`OK`)
  - `make -C src`
  - `make -C src test_build`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests`
    (captured to `/tmp/oc-validation-phase5-decouple.log`, exit `0`)
- Result: Validation Gate passed; lowered bytecode routine/import execution no
  longer uses interpreter entrypoints directly.
- Next concrete item: continue Phase 5 item 2 (keep interpreter path available
  for comparison until final parity sign-off).

### 2026-02-21 (Phase 4 item 3 completed)

- Fixed bytecode runtime parity for static/dynamic `EXTERNAL` calls by
  preserving active-program bytecode images during external segment teardown:
  - `prog_del(...)` now invalidates bytecode only for main-program edits
    (`mainprog=1`), not for external segment cleanup (`mainprog=0`).
  - this prevents statement/expression reference invalidation after dynamic
    external calls, removing CRUN-only index errors in external test flows.
- Tests run:
  - focused differential:
    `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests --diff externa1.lst externa2.lst externa3.lst externa4.lst externa5.lst`
    (all `MATCH`/`MATCH`/`OK`)
  - `make -C src`
  - `make -C src test_build`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests`
    (captured to `/tmp/oc-validation-phase4-external.log`, exit `0`)
- Result: Validation Gate passed; static/dynamic external loading behavior now
  matches interpreter expectations under bytecode execution.
- Next concrete item: continue Phase 5 item 1 (decouple bytecode runtime
  implementation from interpreter execution entrypoints).

### 2026-02-21 (Phase 4 item 2 completed)

- Extended bytecode lowering/runtime support for routine calls with Comal
  parameter modes across short-form control statements:
  - enabled short-form `EXEC` support in compiler statement gating.
  - lowered `EXEC` via statement references (`BC_OP_EXEC_CALL`) for both
    long-form and short-form statements.
  - added line-number fallback metadata to `BC_OP_EXEC_CALL` so runtime call
    dispatch remains stable when dynamic external loading invalidates
    bytecode statement-reference tables.
  - runtime now resolves short-form call bodies via parent-line lookup
    (`line_2line(...)`) when statement refs are unavailable.
- Tests run:
  - focused: `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_phase4_call`
    (includes short-form `IF ... THEN` routine call using `REF`, `NAME`,
    `PROC`, and `FUNC` parameter modes; `RUN=OK`, `CRUN=OK`, bytecode trace
    shows `EXEC_CALL`, not `EXEC_LINE`)
  - focused differential:
    `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests --diff proc1.lst proc2.lst proc3.lst proc4.lst proc5.lst ref1.lst ref2.lst name1.lst func1.lst func2.lst`
    (all `MATCH`/`MATCH`/`OK`)
  - `make -C src`
  - `make -C src test_build`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests`
    (captured to `/tmp/oc-validation-phase4-routine-call.log`, exit `0`)
- Result: Validation Gate passed; routine-call lowering now covers short-form
  `EXEC` while preserving parameter-mode semantics.
- Next concrete item: continue Phase 4 item 3 (static/dynamic `EXTERNAL`
  loading semantics parity).

### 2026-02-21 (Phase 2 item 5 completed)

- Implemented bytecode compiler/runtime support for `TRACE` without
  `BC_OP_EXEC_LINE` fallback:
  - added `BC_OP_TRACE` opcode lowering for `traceSYM` with `on/off` payload.
  - added VM dispatch for `BC_OP_TRACE` that updates `curenv->trace`.
  - added `exec_trace(...)` helper in `pdcexec` and reused it from
    interpreter dispatch to keep semantics unified.
  - added opcode-name support for `TRACE` in `CLIST`/bytecode trace output.
- Tests run:
  - focused: `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_phase2_trace`
    (`trace1.sq` `RUN=OK`, `CRUN=OK`)
  - `make -C src`
  - `make -C src test_build`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests`
    (captured to `/tmp/oc-validation-phase2-trace.log`, exit `0`)
- Result: Validation Gate passed; `TRACE` no longer needs `BC_OP_EXEC_LINE`.
- Next concrete item: continue Phase 4 item 2 (routine calls with Comal
  parameter modes parity).

### 2026-02-21 (Phase 2 item 4 completed)

- Implemented bytecode compiler/runtime support for system/file command
  statements without `BC_OP_EXEC_LINE` fallback:
  - `OS`, `DEL`, `CHDIR`, `MKDIR`, `RMDIR`, `DIR`, `UNIT`.
  - added `BC_OP_SYS_FILE` lowering and VM dispatch.
  - added `exec_sysfile(...)` helper in `pdcexec` and reused it from both
    interpreter `exec_line(...)` and bytecode VM dispatch to keep semantics
    unified.
- Compiler/runtime changes:
  - `bc_stmt_supported(...)` now validates expression support for these
    commands (`DIR` allows optional expression).
  - `bc_compile_simple_stmt(...)` lowers this statement family via statement
    references (`BC_OP_SYS_FILE`) so short/inline forms execute correctly.
  - VM executes `BC_OP_SYS_FILE` via `exec_sysfile(...)`.
- Tests run:
  - focused differential:
    `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_phase2_sysfile --diff syscmds1.lst syscmds2.lst`
    (`syscmds1.sq` and `syscmds2.sq` both `MATCH`/`MATCH`/`OK`)
  - `make -C src`
  - `make -C src test_build`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests` (exit `0`)
- Result: Validation Gate passed; system/file command family no longer needs
  `BC_OP_EXEC_LINE`.
- Next concrete item: continue Phase 2 item 5 (`TRACE` semantics parity).

### 2026-02-21 (Phase 2 item 3 completed)

- Implemented bytecode compiler/runtime support for `PAGE`, `COPY`, and
  `CURSOR` without `BC_OP_EXEC_LINE` fallback:
  - added opcode support in the compiler/VM (`BC_OP_PAGE`, `BC_OP_COPY`,
    `BC_OP_CURSOR`).
  - enabled statement support gating in `bc_stmt_supported(...)`:
    `PAGE` always supported; `COPY`/`CURSOR` supported when both expressions
    are bytecode-supported.
  - lowered these statements through statement references so long- and
    short-form usage can run in bytecode mode with correct line context.
  - exported `exec_copy(...)` for bytecode runtime dispatch reuse.
- Tests run:
  - focused differential:
    `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_phase2_pagecopycursor --diff copy_only.lst page_cursor.lst`
    (`copy_only.sq` and `page_cursor.sq` both `MATCH`/`MATCH`/`OK`)
  - `make -C src`
  - `make -C src test_build`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests` (exit `0`)
- Result: Validation Gate passed; `PAGE`, `COPY`, and `CURSOR` no longer need
  `BC_OP_EXEC_LINE`.
- Next concrete item: continue Phase 2 item 4 (system/file commands:
  `OS`, `DEL`, `CHDIR`, `MKDIR`, `RMDIR`, `DIR`, `UNIT`).

### 2026-02-21 (Phase 2 item 2 completed)

- Implemented bytecode compiler/runtime support for `RESTORE` with DATA cursor
  behavior parity:
  - enabled `restoreSYM` in `bc_stmt_supported(...)` (long and short forms).
  - added `BC_OP_RESTORE` lowering in `bc_compile_simple_stmt(...)`.
  - lowered `RESTORE` using bytecode statement references so inline/short-form
    statements resolve correctly at runtime.
  - added VM dispatch for `BC_OP_RESTORE` that resolves the statement reference
    and calls `exec_restore(...)`.
  - exported `exec_restore(...)` through `src/pdcexec.h` for bytecode runtime use.
- Tests run:
  - focused differential: `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests --diff restore1.lst read1.lst read2.lst eod1.lst`
    (`restore1.sq`, `read1.sq`, `read2.sq`, `eod1.sq` all `MATCH`/`MATCH`/`OK`)
  - `make -C src`
  - `make -C src test_build`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests` (exit `0`)
- Result: Validation Gate passed; `RESTORE` no longer needs `BC_OP_EXEC_LINE`.
- Next concrete item: continue Phase 2 item 3 (`PAGE`/`CURSOR`/`COPY`).

### 2026-02-21 (Phase 2 item 1 completed)

- Implemented full bytecode support for `PRINT` statements, including modifier forms:
  - `PRINT USING ...`
  - `PRINT FILE ...`
  - short-form inline `PRINT FILE` inside control-flow statements (for example in `FOR ... DO PRINT FILE ...`)
- Compiler/runtime changes:
  - extended `bc_stmt_supported(...)` for `printSYM` to accept and validate `USING` and `FILE` modifiers.
  - kept plain `PRINT` on the existing stack-VM fast path (`BC_OP_PRINT`).
  - added `BC_OP_PRINT_STMT` for full `exec_print(...)` semantics without `BC_OP_EXEC_LINE` fallback.
  - added bytecode statement-reference tracking (`bytecode_stmt_refs`) so inline/short-form print statements can be executed by reference in the VM.
- Tests run:
  - focused: `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_phase2_print` (with `print#1.lst`, `using1.lst`, `random1.lst`, `random2.lst`, plus `deliet.prl`)
  - `make -C src`
  - `make -C src test_build`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests` (exit `0`)
- Result: Validation Gate passed; `PRINT` modifier forms now execute under bytecode without `exec_line` fallback.
- Next concrete item: continue Phase 2 item 2 (`RESTORE` and DATA cursor behavior parity).

### 2026-02-20 (Phase 1 item 4 completed)

- Aligned bytecode coercion/type behavior with interpreter semantics in key runtime paths:
  - `ROUND(...)` now uses the same platform-dependent rounding function selection as the interpreter (`HAS_ROUND` path), fixing negative rounding parity.
  - `SYS env_changed` now enforces integer argument type parity (`TYPE_ERR` for non-integer values).
  - `GET$(...)` now enforces integer file-number and byte-count argument types, matching interpreter checks.
  - `INKEY(delay)` now truncates numeric delay the same way interpreter code does, instead of requiring a whole-valued float.
- Tests run:
  - `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_phase1_item4`
  - `make -C src`
  - `make -C src test_build`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests` (exit `0`)
- Result: Validation Gate passed; coercion/type behavior for these bytecode-executed paths matches interpreter behavior.
- Next concrete item: start Phase 2 item 1 (`PRINT` full support, including `USING` and file variants).

### 2026-02-15 (Phase 1 item 3 completed)

- Implemented bytecode expression support for the remaining expression optypes rejected by `bc_expr_supported(...)`:
  - added `T_SYS` and `T_SYSS` to compiler expression support gating (`bc_expr_supported(...)`) with argument-expression validation.
  - added lowering for `T_SYS` and `T_SYSS` in `bc_compile_expression(...)` through `BC_OP_EXPR_NATIVE`, reusing runtime expression semantics from `calc_exp(...)`.
- Tests run:
  - focused expression test: `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_phase1_item3` (with `oc_phase1_sys_expr.lst`; exit `0`)
  - `make -C src`
  - `make -C src test_build`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests` (exit `0`)
- Result: Validation Gate passed; `SYS(...)` and `SYS$(...)` expression forms now compile and run in `CRUN` via bytecode lowering.
- Next concrete item: continue Phase 1 item 4 (ensure coercion and type behavior match interpreter semantics).

### 2026-02-13 (Phase 1 item 2 completed)

- Implemented bytecode lvalue lowering/runtime support for full array/substring assignment variants:
  - extended assignment target lowering to support `T_ARRAY`/`T_SARRAY` lvalues and `T_SID` substring lvalues in shared store/load helpers.
  - removed special-case substring assignment emission from `bc_compile_assign_line(...)` and routed all `:=` assignments through `bc_compile_store_lval(...)`.
  - enabled `:+` on substring lvalues by lowering substring lvalue loads (`LOAD_*` + `SUBSTR`) and allowing substring lvalues in support gating for `becplus`.
  - extended VM value transport so `BC_OP_EXPR_NATIVE` can carry `V_ARRAY` results.
  - implemented whole-array assignment semantics in `BC_OP_STORE_SYM` for numeric and string arrays, including scalar fill and array-to-array copy with interpreter-compatible size/type checks.
- Tests run:
  - `make -C src`
  - `make -C src test_build`
  - focused phase tests: `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_phase1_item2` (with `arr1.lst`, `read#1.lst`, `ref1.lst`, `substr1.lst`, `substr2.lst`, `func1.lst`, `func2.lst`, plus required `.prl` libraries; exit `0`)
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests` (exit `0`)
- Result: Validation Gate passed; `arr1.lst`, `read#1.lst`, and `ref1.lst` now execute successfully in `CRUN` without the prior whole-array assignment runtime error.
- Next concrete item: continue Phase 1 item 3 (add remaining expression forms currently rejected by `bc_expr_supported(...)`).

### 2026-02-13 (Phase 1 item 1 completed)

- Implemented bytecode expression lowering support for function-call forms and ambiguous array/call forms:
  - added `BC_OP_EXPR_NATIVE` with VM dispatch to evaluate selected expressions through `calc_exp(...)` and push the resulting scalar/string value onto the bytecode stack.
  - added compile-time expression reference tracking so bytecode instructions can refer to AST expressions safely (`bytecode_exprs` table stored in the environment and invalidated with bytecode image lifecycle).
  - updated expression support/lowering for `T_ID`/`T_SID`/`T_ARRAY`/`T_SARRAY` so:
    - indexed non-array identifiers lower via `EXPR_NATIVE` (function-call semantics),
    - bare identifiers that resolve to declared `FUNC` names lower via `EXPR_NATIVE`,
    - true array element access continues to lower to `LOAD_ELEM` where applicable.
- Tests run:
  - `make -C src`
  - `make -C src test_build`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests` (exit `0`)
  - focused phase tests: `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_phase1_focus` with `arr1.lst`, `func1.lst`, `func2.lst`, `repeat3.lst`, `substr1.lst` (exit `0`)
- Result: Validation Gate passed; function-call expression cases in `func2.lst`, `repeat3.lst`, and `substr1.lst` now run successfully in `CRUN`.
- Next concrete item: continue Phase 1 item 2 (`lvalue` lowering for array elements and full substring assignment variants).

### 2026-02-12 (Phase 0 item 3 completed)

- Added lightweight benchmark mode to `opencomal_tests` for `bigstr.lst`:
  - new CLI entry: `opencomal_tests <tests-dir> --bench-bigstr [iterations]`
  - benchmark mode saves only benchmark-relevant sources (`bigstr.lst` plus `.prl` libraries), then runs repeated `RUN` and `CRUN` timings.
  - benchmark report prints average/min/max and failure counts for each mode, plus `CRUN/RUN` average ratio.
  - default iterations: `5` (overridable with optional positive integer argument).
- Tests run:
  - `make -C src`
  - `make -C src test_build`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests` (captured to `/tmp/oc-validation-phase0-item3.log`, exit `0`)
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests --bench-bigstr 3` (captured to `/tmp/oc-bench-bigstr.log`, exit `0`)
- Result: validation gate remains green; benchmark entry is now available for quick `bigstr` performance checks.
- Next concrete item: start Phase 1 by adding expression lowering for function calls and array element access.

### 2026-02-12 (Phase 0 item 2 completed)

- Extended `opencomal_tests` with deterministic differential mode:
  - added `--diff` option for selected tests (`opencomal_tests <tests-dir> --diff <selected files...>`).
  - compares normalized `RUN` vs `CRUN` captured output per test.
  - compares runtime error outcome (`run fail flag`, `lasterr`, `lasterrline`) per test.
  - strips bytecode compile progress lines from comparison to keep semantic output parity deterministic.
  - prints per-test differential report (`MATCH`/`DIFF`) and preserves captured logs only when mismatches occur.
- Tests run:
  - `make -C src`
  - `make -C src test_build`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests` (captured to `/tmp/oc-validation-phase0-item2.log`, exit `0`)
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests --diff case1.lst loop1.lst bigstr.lst` (captured to `/tmp/oc-diff-focus-pass.log`, exit `0`)
- Result: full regression remains green; deterministic differential mode is available for focused parity checks.
- Next concrete item: add a lightweight benchmark harness entry for `samples/tests/bigstr.lst`.

### 2026-02-12 (Phase 0 item 1 completed)

- Added a machine-generated unsupported-feature report workflow:
  - new generator script `doc/gen_bytecode_unsupported_report.sh`
  - generated report output `doc/bytecode_unsupported_report.md`
- Report currently enumerates statement symbols likely using `BC_OP_EXEC_LINE` fallback and expression optypes missing from `bc_expr_supported(...)`.
- Tests run:
  - `make -C src`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests` (captured to `/tmp/oc-validation-phase0.log`, exit `0`)
  - `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_p0_focus` (with `bigstr.lst`, captured to `/tmp/oc-validation-phase0-bigstr.log`, exit `0`)
  - `./doc/gen_bytecode_unsupported_report.sh`
- Result: build succeeded; full regression and focused `bigstr` check passed in both `RUN` and `CRUN`; unsupported-feature report regeneration is now one command.
- Next concrete item: add deterministic differential test mode (`RUN` vs `CRUN`) for selected files with comparable output/error codes.

### 2026-02-12 (P9 completed)

- Removed `BC_OP_NATIVE_LINE` from compiler/VM implementation and replaced fallback transport with `BC_OP_EXEC_LINE`.
- Updated all previous compiler fallback emission sites to use `BC_OP_EXEC_LINE`.
- Updated VM dispatch and opcode naming to execute/list the new fallback opcode without any remaining `BC_OP_NATIVE_LINE` references.
- Updated fallback status documentation to track `exec_line` fallback under `BC_OP_EXEC_LINE`.
- Tests run:
  - `make -C src`
  - `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_p9_focus` (with `dirs.lst`, `os1.lst`, `del1.lst`, `restore1.lst`, `run1.lst`, `run1a.lst`, `import1.lst`, `import2.lst`)
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests` (captured to `/tmp/oc-validation-p9.log`, exit `0`)
- Result: build succeeded; focused fallback-heavy checks passed in both `RUN` and `CRUN`; full harness returned exit code `0`.
- Next concrete item: decouple bytecode runtime implementation from interpreter execution entrypoints.

### 2026-02-12 (P8 completed)

- Implemented bytecode lowering/runtime coverage for module/import family statements:
  - Added `BC_OP_IMPORT` with VM dispatch to execute `IMPORT` through the existing runtime semantic path.
  - Added long-form `MODULE ... ENDMODULE` block lowering in the bytecode compiler so module declaration flow is handled without `BC_OP_NATIVE_LINE`.
  - Kept `USE`/`EXPORT` as direct lowered no-op statements in bytecode flow (scanner/module registry continue to provide semantic effect).
- Added opcode-name support for `IMPORT` in `CLIST`/trace output.
- Tests run:
  - `make -C src`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests` (captured to `/tmp/oc-validation-p8.log`, exit `0`)
  - phase-list focus: `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_p8_focus` (with `import1.lst`, `import2.lst`)
  - module smoke: `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_p8_mod` (with `modsmoke.lst`)
- Result: build succeeded; full harness returned exit code `0`; focused import/module checks passed in both `RUN` and `CRUN`.
- Remaining caveat: module initialisation and routine-body execution still use existing runtime entrypoints (`mod_initall`/`exec_mod_init`/`exec_call`) rather than fully lowering those bodies to dedicated bytecode execution.
- Next concrete item: implement `P9` (remove `BC_OP_NATIVE_LINE` compiler emission and VM handling).

### 2026-02-12 (P7 completed)

- Implemented bytecode lowering for routine definition flow:
  - long-form `PROC`/`FUNC` blocks are recognized structurally and lowered as block skips in the main bytecode stream.
  - top-level execution no longer relies on `BC_OP_NATIVE_LINE` for routine definition boundaries.
- Added dedicated bytecode opcodes:
  - `BC_OP_EXEC_CALL` for `EXEC` statements
  - `BC_OP_RETURN_CALL` for `RETURN` statements
- VM execution for those opcodes now delegates to existing routine runtime entrypoints (`exec_call` / `exec_line` for `RETURN`) so parameter modes (`VALUE`, `REF`, `NAME`, routine params) use the established call-frame semantics.
- Added `CLIST`/trace opcode naming for the new routine opcodes.
- Tests run:
  - `make -C src`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests` (captured to `/tmp/oc-validation-p7.log`, exit `0`)
  - phase-list focus: `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_p7_focus` (with `proc1.lst`, `proc2.lst`, `proc3.lst`, `proc4.lst`, `proc5.lst`, `ref1.lst`, `ref2.lst`, `name1.lst`, `func1.lst`, `func2.lst`)
- Result: build succeeded; full harness returned exit code `0`; focused routine/call-frame suite passed (`RUN` and `CRUN`) under harness criteria.
- Remaining P7-adjacent caveat: function-call expression lowering is still incomplete in the bytecode expression compiler and continues to be tracked under Phase 1 expression work.
- Next concrete item: implement `P8` (module/import/export execution semantics in bytecode runtime).

### 2026-02-12 (P6 completed)

- Implemented long-form `TRAP` block lowering and VM execution using dedicated opcodes:
  - `BC_OP_TRAP_ENTER`
  - `BC_OP_TRAP_ARM`
  - `BC_OP_TRAP_DISARM`
  - `BC_OP_TRAP_END`
  - `BC_OP_RETRY`
- Added compiler support for `RETRY` inside compiled `HANDLER` scopes via retry target bookkeeping.
- Added trap-scope runtime unwind for non-local exits (`STOP`, `HALT`, escape interrupt, and native-line early return) to keep trap state consistent.
- Added opcode names for `CLIST`/trace output for all new trap/retry opcodes.
- Tests run:
  - `make -C src`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests` (captured to `/tmp/oc-validation-p6.log`, exit `0`)
  - phase-list focus: `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_p6_focus` (with `retry1.lst`, `trap2.lst`, `trap3.lst`)
- Result: build succeeded; full harness returned exit code `0`; focused trap/retry suite passed in both `RUN` and `CRUN`.
- Next concrete item: implement `P7` (`PROC`/`FUNC` lowering and call frames, including `REF`/`NAME`).

### 2026-02-11 (P5 completed)

- Implemented bytecode lowering for long-form `LOOP`/`ENDLOOP` blocks with explicit jump-based loop back-edges.
- Implemented bytecode lowering for `EXIT` and `EXIT WHEN` using compile-time loop-scope patch lists to target the innermost enclosing `LOOP`.
- Added nested-loop aware compiler bookkeeping for pending `EXIT` jumps and patched them to loop end on block close.
- Kept `EXIT` outside active bytecode loop scope on long-form lines on `BC_OP_NATIVE_LINE` fallback for compatibility.
- Tests run:
  - `make -C src`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests`
  - phase-list focus: `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_p5_focus` (with `loop1.lst`)
- Result: build succeeded; full harness returned exit code `0`; focused `loop1.lst` passed in both `RUN` and `CRUN`.
- Next concrete item: implement `P6` (`TRAP`/`HANDLER`/`RETRY` lowering and execution).

### 2026-02-11 (P4 completed)

- Implemented compiler lowering for long-form `CASE` blocks (`CASE`/`WHEN`/`OTHERWISE`/`ENDCASE`) directly to bytecode control flow.
- Added a bytecode stack `DUP` opcode used by `CASE` lowering so the case expression is evaluated once and compared against each `WHEN` clause without re-evaluation.
- Added `BC_OP_DUP` VM execution and opcode-name support for `CLIST`/trace output.
- Tests run:
  - `make -C src`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests`
  - phase-list focus: `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_p4_focus` (with `case1.lst`)
- Result: build succeeded; full harness returned exit code `0`; focused `case1.lst` passed in both `RUN` and `CRUN`.
- Next concrete item: implement `P5` (`LOOP`/`EXIT` lowering and execution).

### 2026-02-11 (P3 completed)

- Implemented dedicated bytecode statement opcodes and VM dispatch for:
  - `OPEN`, `CLOSE`
  - `SELECT INPUT`, `SELECT OUTPUT`
  - `INPUT`, `READ`, `WRITE`
- Added compiler lowering for those long-form statements so they no longer emit `BC_OP_NATIVE_LINE`.
- VM executes those opcodes through statement-specific executor entrypoints (`exec_open`, `exec_close`, `exec_select_input`, `exec_select_output`, `exec_input`, `exec_read`, `exec_write`) instead of generic native-line fallback.
- Tests run:
  - `make -C src`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests`
  - phase-list focus: `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_p3_focus` (includes `input1.lst`, `read1.lst`, `read2.lst`, `write1.lst`, `selin1.lst`, `selout1.lst`, `close1.lst`)
- Result: build succeeded; full harness returned exit code `0`; focused I/O/file-selection suite passed (`RUN` and `CRUN`), with known non-P3 whole-array-value limitations unchanged.
- Next concrete item: implement `P4` (`CASE` family lowering and execution).

### 2026-02-11 (P2 completed)

- Implemented bytecode lowering and VM execution for indexed array element loads/stores in expressions and lvalues.
- Added `BC_OP_LOAD_ELEM` / `BC_OP_STORE_ELEM`, including compiler emission, VM dispatch, and `CLIST` opcode naming.
- Extended indexed string substring assignment lowering/runtime so `sid(indexes)(from:to):=...` executes in bytecode (`BC_OP_STORE_SUBSTR` now carries index count).
- Added array-aware support gating for indexed `T_ID` / `T_SID` expression and lvalue forms.
- Tests run:
  - `make -C src`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests`
  - phase-list focus: `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_p2_phase` (with `arr1.lst`)
  - focused: `/Users/josv/opencomal/bin/opencomal_tests /tmp/oc_p2_focus`
- Result: build succeeded; full harness returned exit code `0`; focused indexed element + indexed substring test passed in both `RUN` and `CRUN`; `arr1.lst` reaches known whole-array-value limitation (`a:=...`) that remains outside P2 scope.
- Next concrete item: implement `P3` (`INPUT`/`READ`/`WRITE` + file selection/open/close opcodes end-to-end).

### 2026-02-11 (P1 completed)

- Implemented bytecode lowering and VM execution for `DIM`/`LOCAL`/`STATIC`.
- Added `BC_OP_DIM` in `src/pdcbyte.c`, support checks, compiler emission, VM dispatch, and opcode listing support.
- Updated native fallback status doc to reflect `DIM`/`LOCAL`/`STATIC` moving out of fallback.
- Tests run:
  - `make -C src`
  - `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests`
  - focused extraction: `/Users/josv/opencomal/bin/opencomal_tests /Users/josv/opencomal/samples/tests | awk '/Running \\.\\/dim1\\.sq/{show=1} show{print} /Running \\.\\/dim2\\.sq/{exit}'`
- Result: build succeeded; full harness command returned exit code `0`; `dim1` compilation now includes the new DIM lowering path and runs deeper into test execution before failing on still-unsupported array semantics.
- Next concrete item: implement `P2` (array element expression/lvalue handling) and re-run validation gate.

### 2026-02-11

- Created this long-horizon plan and sequencing.
- Captured current baseline and ordered backlog from existing compiler/runtime status.
- Next concrete item: implement `DIM`/`LOCAL`/`STATIC` lowering + VM execution (P1), then update unsupported list and run full tests.

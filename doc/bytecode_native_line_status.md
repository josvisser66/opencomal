# Bytecode compatibility inventory

## Direct execution

The VM compiles main and eligible top-level and nested PROC and FUNC bodies.
RESOLVE selects a variable, array, NAME or routine before any arguments run.
ARG and ARG_END delimit each argument. The runtime signature determines
whether to copy a value or array, bind REF storage, save a NAME expression
or capture a routine handle. Direct and indirect calls use the same VM
frames and return instructions. Function fall-through raises NORETURN_ERR.

Plain PRINT and SYS assert evaluate their arguments as bytecode in source
order. SYS env_changed accepts a compiled integer argument. Plain READ
uses compiled stores when every DATA item is a numeric or string literal.

The VM uses the scanner's lexical declaration lookup and explicit parent
links for OPEN, CLOSED, LOCAL and STATIC. IMPORT binds each item through a
shared symbol service. Each activation has its own FOR limits and steps.
EXIT, RETRY, TRAP and TRAP ESC execute in the dispatch loop. STOP and escape
suspend the VM for CON. END and RUN return to the driver for cleanup and,
for RUN, replacement of the program.

`make -C src test_vm` checks the migrated examples for indirect interpreter
entries as well as stack balance. The static unsupported-feature report
only identifies compiler hooks. A dedicated opcode can still call the
interpreter indirectly.

## Remaining interpreter dependencies

- `bc_direct_routine` excludes externals, bodies with unsupported statements
  and declarations nested in an excluded routine. Module exports still
  require compatibility calls.
- `EXEC_CALL` invokes `exec_proc_call` for uncompiled procedures.
  `EXPR_NATIVE` uses `calc_exp` for uncompiled functions and SYS expressions.
  Calls passing an uncompiled routine as a callback also use this path.
  Compiled bodies may contain these operations.
- Module initializers still run via `mod_initall` and `exec_mod_init`.
- Modified PRINT, most SYS statements, file operations, INPUT, WRITE and
  READ with a file modifier or expression-valued DATA can evaluate syntax
  trees. Transfers within interpreted routines still use interpreter control
  flow.
- Direct commands at STOP and interpreted helpers can access the original
  NAME expression. VM reads use the saved PC and environment. The DATA
  cursor, diagnostics and declaration metadata still depend on source
  lines. Saved bytecode is not yet an independent executable image.

The generic EXEC_LINE instruction and the old RETURN_CALL wrapper have
been removed. See [the implementation plan](bytecode_full_implementation_plan.md)
for the order in which remaining dependencies will be addressed.

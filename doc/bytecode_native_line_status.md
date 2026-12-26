# Bytecode compatibility inventory

## Direct execution

The VM compiles main and eligible top-level and nested PROC and FUNC bodies. The
compiler emits CALL, RET and RET_VALUE for direct calls with scalar value
parameters. Function fall-through raises NORETURN_ERR. Plain PRINT and
SYS assert evaluate their arguments as bytecode in source order. SYS
env_changed accepts a compiled integer argument.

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

- `bc_direct_routine` excludes modules, externals, array parameters,
  REF, NAME and routine parameters, bodies with unsupported statements
  and declarations nested in an excluded routine.
- `EXEC_CALL` invokes `exec_proc_call` for unresolved procedure calls.
  `EXPR_NATIVE` uses `calc_exp` for remaining function and array expressions
  and SYS expressions. A compiled body may contain these operations.
  Direct CALL checks variable shadowing after evaluating arguments.
  Earlier binding and indirect calls are part of milestone 3.
- Module initializers still run via `mod_initall` and `exec_mod_init`.
- Modified PRINT, most SYS statements, file operations, READ, INPUT,
  WRITE and other statement helpers can evaluate syntax trees. Transfers
  within interpreted routines still use interpreter control flow.
- Source lines still supply diagnostics and declaration metadata. Saved
  bytecode is not yet an independent executable image.

The generic EXEC_LINE instruction and the old RETURN_CALL wrapper have
been removed. See [the implementation plan](bytecode_full_implementation_plan.md)
for the order in which remaining dependencies will be addressed.

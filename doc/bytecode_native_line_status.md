# Bytecode compatibility inventory

## Direct execution

The VM compiles main and eligible top-level PROC and FUNC bodies. The
compiler emits CALL, RET and RET_VALUE for direct calls with scalar value
parameters. Function fall-through raises NORETURN_ERR. Plain PRINT and
SYS assert evaluate their arguments as bytecode in source order.

`make -C src test_vm` checks the migrated examples for indirect interpreter
entries as well as stack balance. The static unsupported-feature report
only identifies compiler hooks. A dedicated opcode can still call the
interpreter indirectly.

## Remaining interpreter dependencies

- `bc_direct_routine` leaves nested routines and their containing routines,
  modules, externals, array parameters and REF, NAME and routine parameters
  on the compatibility path. Bodies with FOR, RUN or unsupported forms also
  remain there. FOR bounds and steps need activation-local storage.
- `EXEC_CALL` invokes `exec_proc_call` for unresolved procedure calls.
  `EXPR_NATIVE` uses `calc_exp` for remaining function and array expressions
  and SYS expressions. A compiled body may contain these operations.
- Module initializers still run via `mod_initall` and `exec_mod_init`.
- Modified PRINT, most SYS statements, file operations, READ, INPUT,
  WRITE and other statement helpers can evaluate syntax trees. IMPORT
  uses interpreter scope metadata. RUN uses `exec_run` to restart.
- `EXIT_TOP` and `RETRY_TOP` handle transfers outside compiled scopes.
  Branches leaving a TRAP need explicit handling of abandoned scopes.
- Source lines still supply diagnostics and declaration metadata. Saved
  bytecode is not yet an independent executable image.

The generic EXEC_LINE instruction and the old RETURN_CALL wrapper have
been removed. See [the implementation plan](bytecode_full_implementation_plan.md)
for the order in which remaining dependencies will be addressed.

# Bytecode Statement Fallback Status

This document tracks statement-level fallback usage in the bytecode compiler
and VM.

## Current Status

- `BC_OP_EXEC_LINE` has been removed from compiler output and VM dispatch.
- Statement execution no longer falls back to `exec_line(...)`.

## Statement Compatibility Opcodes

The runtime still has dedicated compatibility opcodes for specific statement
semantics, without using generic line fallback:

- `BC_OP_RUN_STMT`:
  executes `RUN` via `exec_run(...)` using statement references.
- `BC_OP_EXIT_TOP`:
  handles `EXIT` when outside an active compiled `LOOP` scope.
- `BC_OP_RETRY_TOP`:
  handles `RETRY` when outside an active compiled `HANDLER` scope.

## Remaining Compatibility Surface

- `BC_OP_EXPR_NATIVE` remains available for expression compatibility handling.
- Unsupported/malformed statement forms now fail at compile time with
  `COMPILE_ERR` instead of falling back to runtime `exec_line(...)`.

# Bytecode `native_line` Fallback Status

This document describes which OpenComal statements are still executed through
the `BC_OP_NATIVE_LINE` fallback in the current bytecode compiler/VM.

## Fallback Rule

- The compiler emits `BC_OP_NATIVE_LINE` when a statement is not supported by
  `bc_stmt_supported(...)` and the statement is a normal long-form line.
- For unsupported short-form statements, compilation fails with an error
  instead of emitting `BC_OP_NATIVE_LINE`.

## Fully Lowered Statements (No `native_line` when constraints are met)

- `ID`, `DATA`, `NULL`, `USE`, `EXPORT`
- `PRINT` (only without print modifiers)
- `SYS` (only for `assert`, `env_changed`, `listvars`)
- Assignment statements (`:=`, `:+`, `:-`) with supported lvalues/expressions
- `DIM`, `LOCAL`, `STATIC` (with supported bound/length expressions)
- `OPEN`, `CLOSE`, `SELECT INPUT`, `SELECT OUTPUT`
- `INPUT`, `READ`, `WRITE`
- `CASE`, `WHEN`, `OTHERWISE`, `ENDCASE`
- `LOOP`, `ENDLOOP`, `EXIT`, `EXIT WHEN` (when `EXIT` is inside an active
  bytecode-compiled `LOOP` scope)
- `TRAP`, `HANDLER`, `ENDTRAP`, `RETRY` (for supported long-form trap blocks)
- `EXEC`, `RETURN` (long-form statements)
- `IMPORT` (long-form statements)
- `PROC`, `ENDPROC`, `FUNC`, `ENDFUNC` (routine-definition flow on long-form lines)
- `MODULE`, `ENDMODULE` (module-definition flow on long-form lines)
- `END`
- `STOP` (with or without expression)
- `IF` / `WHILE` / `REPEAT` / `FOR` (short form and long block forms, when
  their expressions and block structure are supported)

## Statements Still Using `native_line`

The following statement families are not yet fully lowered and still run via
`BC_OP_NATIVE_LINE`:

- `OS`
- `DEL`
- `CHDIR`, `MKDIR`, `RMDIR`
- `UNIT`, `DIR`
- `PAGE`
- `COPY`
- `CURSOR`
- `RESTORE`
- `RUN`
- `EXIT` outside an active bytecode `LOOP` scope
- `TRACE`

## Partial-Lowering Caveats

Even in statement families listed as "fully lowered", `native_line` can still
be used when specific forms are unsupported. Current examples:

- `PRINT` with modifiers
- `SYS` commands other than `assert`, `env_changed`, `listvars`
- Whole-array value assignments/reads (`a:=...`, `a():=...`, passing arrays by value)
- Function call expression forms
- Control-flow conditions using unsupported expression forms
- `DIM`/`LOCAL`/`STATIC` declarations with unsupported bound/length expressions
- Short-form (`line-local`) variants of `OPEN`/`CLOSE`/`SELECT`/`INPUT`/`READ`/`WRITE`
  still fall back to `native_line`
- `TRAP` variants with escape handlers (`TRAP ESC+...` / `TRAP ESC-...`) still
  fall back to `native_line`
- `RETRY` outside an active compiled `HANDLER` scope falls back to
  `native_line` for long-form lines (short-form still fails compile)
- Routine bodies still execute via `exec_call()` runtime path; bytecode lowering
  currently handles top-level routine-definition flow and call/return statement
  dispatch, not full routine-body bytecode execution
- Module initialisation still uses existing runtime entrypoints
  (`mod_initall`/`exec_mod_init`) rather than executing lowered module bodies
  purely inside the bytecode VM

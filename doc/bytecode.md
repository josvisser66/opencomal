# OpenComal Bytecode Proposal: `OCB1`

Status: proposed  
Target: OpenComal runtime in `/Users/josv/opencomal/src`

Execution-tracking plan: `doc/bytecode_full_implementation_plan.md`

## 1. Scope

This document proposes a concrete bytecode format and VM contract for compiling Comal programs.  
It is designed to preserve the behavior of the current interpreter, especially:

- line-number based diagnostics, trace, and listing behavior
- `PROC`/`FUNC` semantics including `CLOSED`, `REF`, `NAME`, and routine parameters
- `TRAP`/`HANDLER`/`RETRY`
- `DATA`/`READ`/`RESTORE`
- `MODULE`/`USE`/`EXPORT`
- static and dynamic `EXTERNAL` routine loading

The design intentionally follows semantics in:

- `/Users/josv/opencomal/src/pdcexec.c`
- `/Users/josv/opencomal/src/pdcscan.c`
- `/Users/josv/opencomal/doc/OpenComal.txt`
- `/Users/josv/opencomal/doc/whitepaper1.txt`
- `/Users/josv/opencomal/samples/tests`

## 2. Design Goals

- Keep runtime behavior compatible with current interpreter semantics.
- Be portable across host OS and CPU (unlike host-specific `.sq` details).
- Keep decoding simple enough for a C implementation.
- Support verifier checks before execution.
- Preserve exact source listing text so `LIST` can work from bytecode.

Non-goals for `OCB1`:

- JIT compilation
- aggressive optimization
- changing language semantics

## 3. Execution Model

`OCB1` uses a typed stack VM with explicit control-flow instructions.

- Expression evaluation pushes values on the operand stack.
- Statements consume/produce values and mutate VM state.
- Calls create frames that carry:
- current routine id
- program counter (`pc`)
- current symbol environment chain
- DATA cursor (`datalptr`/`dataeptr` equivalent)
- trap stack head

### 3.1 Runtime Value Types

`OCB1` runtime values:

- `INT` (signed 64-bit)
- `FLOAT` (IEEE 754 double)
- `STRING` (byte string)
- `ARRAY` (descriptor + typed storage)
- `REFCELL` (reference to lvalue in caller env)
- `NAMETHUNK` (captured expression + caller env for `NAME`)
- `ROUTREF` (routine reference for `PROC`/`FUNC` parameter passing)

### 3.2 Environment Rules

Environment lookup and variable creation rules must match existing behavior:

- `CLOSED` routines hide parent variables unless imported.
- non-`CLOSED` routines use nearest enclosing closed environment as open parent.
- routine parameters always exist in the routine-local environment.
- module exported calls see module static env through alias env insertion.
- `NAME` expressions evaluate in caller environment.

## 4. Binary Container Format

All multibyte integers are little-endian.

### 4.1 Primitive Encodings

- `u8`, `u16`, `u32`, `u64`
- `i64`
- `f64` (IEEE 754)
- `index` = `u32`, `0xFFFFFFFF` means "none"

### 4.2 File Header (48 bytes)

| Offset | Size | Field |
|---|---:|---|
| 0 | 4 | magic = `"OCB1"` |
| 4 | 2 | major version (1) |
| 6 | 2 | minor version (0) |
| 8 | 4 | flags |
| 12 | 4 | header_size (=48) |
| 16 | 4 | section_count |
| 20 | 4 | section_table_offset |
| 24 | 4 | entry_routine (main routine index) |
| 28 | 4 | entry_pc (usually routine `code_start`) |
| 32 | 4 | crc32 of payload sections (optional; 0 if unused) |
| 36 | 12 | reserved (zero) |

### 4.3 Section Table Entry (32 bytes each)

| Field | Size | Meaning |
|---|---:|---|
| kind | 4 | section kind id |
| flags | 4 | section flags |
| offset | 8 | absolute file offset |
| size | 8 | byte size |
| align | 4 | required alignment |
| reserved | 4 | zero |

### 4.4 Section Kinds

| Kind | Id | Required | Purpose |
|---|---:|---|---|
| `STRINGS` | 1 | yes | string pool |
| `IDS` | 2 | yes | identifier metadata |
| `CONST` | 3 | yes | literal constants |
| `PARAMS` | 4 | yes | routine parameters |
| `ROUTINES` | 5 | yes | proc/func/module/main descriptors |
| `CODE` | 6 | yes | instruction stream |
| `DATA` | 7 | yes | DATA blocks and items |
| `MODULES` | 8 | no | module export/use tables |
| `LINEMAP` | 9 | yes | `pc -> line` mapping |
| `SRCLINES` | 10 | yes | canonical listing lines for `LIST` |
| `DEBUG` | 11 | no | optional compiler/debug metadata |

## 5. Section Layouts

### 5.1 `STRINGS`

```
u32 count
repeat count:
  u32 byte_len
  u8[byte_len] bytes (UTF-8, not NUL-terminated)
```

### 5.2 `IDS`

```
u32 count
repeat count:
  u32 string_idx          // identifier spelling, including #/$ suffix if present
  u8 declared_type        // 0=unknown,1=int,2=float,3=string
  u8 flags                // bit0=has_#, bit1=has_$, bit2=array-capable
  u16 reserved
```

### 5.3 `CONST`

Fixed-size 16-byte entries:

```
u32 count
repeat count:
  u8 kind                 // 1=int,2=float,3=string,4=empty-string
  u8 reserved[3]
  u32 aux                 // for kind=string: string_idx, else 0
  u64 payload             // int64 bits or float64 bits
```

### 5.4 `PARAMS`

```
u32 count
repeat count:
  u32 id_idx
  u8 pass_kind            // 0=value,1=ref,2=name,3=proc,4=func
  u8 val_type             // 1=int,2=float,3=string,4=any-routine
  u8 flags                // bit0=is_array
  u8 reserved
```

### 5.5 `ROUTINES`

```
u32 count
repeat count:
  u32 id_idx              // for main: 0xFFFFFFFF
  u8 kind                 // 0=main,1=proc,2=func,3=module
  u8 return_type          // func only, else 0
  u16 flags               // closed/external/static/dynamic/exported
  u32 parent_routine      // lexical parent or none
  u32 first_param
  u32 param_count
  u32 code_start          // instruction index
  u32 code_end            // exclusive
  u32 module_owner        // owning module or none
  u32 external_name_const // CONST string expr lowered handle or none
  u32 static_env_slot     // runtime assigned slot id
  u32 reserved
```

Routine flags:

- `0x0001` closed
- `0x0002` external
- `0x0004` external_static
- `0x0008` external_dynamic
- `0x0010` exported

### 5.6 `CODE`

Instruction format is fixed-width for simple decoding:

```
u32 instruction_count
repeat instruction_count:
  u8  opcode
  u8  arity               // 0..3
  u16 flags
  u32 op0
  u32 op1
  u32 op2
```

`op0..op2` meaning depends on opcode. Unused operands are zero.

### 5.7 `DATA`

```
u32 block_count
repeat block_count:
  u32 routine_idx
  u32 label_id_idx        // none if anonymous DATA block
  u32 first_item
  u32 item_count

u32 item_count_total
repeat item_count_total:
  u8 item_type            // 1=int,2=float,3=string
  u8 reserved[3]
  u32 const_idx           // points into CONST
```

`RESTORE` with label uses `label_id_idx` lookup.

### 5.8 `MODULES` (optional but recommended)

```
u32 module_count
repeat module_count:
  u32 routine_idx         // routine kind=module
  u32 first_export
  u32 export_count
  u32 first_use
  u32 use_count

u32 export_count_total
repeat export_count_total:
  u32 exported_routine_idx

u32 use_count_total
repeat use_count_total:
  u32 used_module_id_idx
```

### 5.9 `LINEMAP`

```
u32 count
repeat count (sorted by pc):
  u32 pc
  u32 line_no
  u32 cmd_sym             // parser/interpreter symbol id
  u32 src_line_idx        // index into SRCLINES
```

### 5.10 `SRCLINES`

```
u32 count
repeat count:
  u32 string_idx          // canonical LIST rendering of that line
```

This section allows `LIST` without AST pointers.

## 6. VM State

Global VM state:

- current environment (`curenv` equivalent)
- open file table (file number -> handle/mode/reclen)
- module registry and export table
- error state (`error code`, `message`, `line`)
- trace and escape flags

Per-frame state:

- `routine_idx`
- `pc`
- operand stack base
- local env pointer
- visible env pointer
- module alias env pointer (optional)
- DATA cursor (`data_block_idx`, `data_item_idx`)
- trap frame stack pointer

## 7. Opcode Set (`OCB1`)

### 7.1 Core Control

| Opcode | Value | Operands | Meaning |
|---|---:|---|---|
| `NOP` | `0x00` | - | no-op |
| `LINE` | `0x01` | `line_no`, `src_idx` | set current source context |
| `HALT` | `0x02` | - | terminate run (`END`) |
| `JMP` | `0x03` | `target_pc` | unconditional jump |
| `JMP_T` | `0x04` | `target_pc` | pop bool; jump if true |
| `JMP_F` | `0x05` | `target_pc` | pop bool; jump if false |
| `CALL` | `0x06` | `routine_idx`, `argc` | direct call |
| `CALL_IND` | `0x07` | `argc`, `call_kind` | call via `ROUTREF` |
| `RET` | `0x08` | - | return from `PROC` |
| `RETV` | `0x09` | - | return with top-of-stack for `FUNC` |

### 7.2 Stack and Constants

| Opcode | Value | Operands | Meaning |
|---|---:|---|---|
| `PUSH_CONST` | `0x10` | `const_idx` | push literal |
| `PUSH_BOOL` | `0x11` | `0|1` | push boolean int |
| `POP` | `0x12` | - | pop and discard |
| `DUP` | `0x13` | - | duplicate top |
| `SWAP` | `0x14` | - | swap top 2 |

### 7.3 Variables, Arrays, Imports

| Opcode | Value | Operands | Meaning |
|---|---:|---|---|
| `LOAD_SYM` | `0x20` | `id_idx` | push symbol value (deref REF/NAME) |
| `STORE_SYM` | `0x21` | `id_idx` | pop value and assign |
| `LOAD_ELEM` | `0x22` | `id_idx`, `dims` | pop indices, push array elem |
| `STORE_ELEM` | `0x23` | `id_idx`, `dims` | pop value+indices, assign elem |
| `LOAD_SUBSTR` | `0x24` | `id_idx`, `flags` | substring read |
| `STORE_SUBSTR` | `0x25` | `id_idx`, `flags` | substring assignment |
| `DIM_SYM` | `0x26` | `id_idx`, `dim_count` | define storage |
| `LOCAL_SYM` | `0x27` | `id_idx`, `flags` | force local variable |
| `IMPORT_SYM` | `0x28` | `id_idx`, `scope_id_idx` | import variable |

### 7.4 Arithmetic, Compare, Logical

| Opcode | Value | Operands | Meaning |
|---|---:|---|---|
| `ADD` | `0x30` | - | numeric add |
| `SUB` | `0x31` | - | numeric subtract |
| `MUL` | `0x32` | - | numeric multiply |
| `DIV` | `0x33` | - | numeric divide |
| `MOD` | `0x34` | - | modulo |
| `NEG` | `0x35` | - | unary minus |
| `CONCAT` | `0x36` | - | string concatenation |
| `EQ` | `0x37` | - | compare equal |
| `NE` | `0x38` | - | compare not equal |
| `LT` | `0x39` | - | compare < |
| `LE` | `0x3A` | - | compare <= |
| `GT` | `0x3B` | - | compare > |
| `GE` | `0x3C` | - | compare >= |
| `NOT` | `0x3D` | - | logical not |
| `AND` | `0x3E` | - | logical and |
| `OR` | `0x3F` | - | logical or |

### 7.5 I/O and System

| Opcode | Value | Operands | Meaning |
|---|---:|---|---|
| `PRINT_CON` | `0x50` | `item_count`, `has_sep` | console print |
| `PRINT_FILE` | `0x51` | `item_count`, `mode_flags` | print to file |
| `INPUT_CON` | `0x52` | `lval_count`, `flags` | input from selected input |
| `INPUT_FILE` | `0x53` | `lval_count`, `flags` | input from file |
| `OPEN_FILE` | `0x54` | `mode`, `read_only` | open file (args on stack) |
| `CLOSE_FILE` | `0x55` | `mode` | close one/all |
| `READ_FILE` | `0x56` | `lval_count`, `has_record` | read from file |
| `WRITE_FILE` | `0x57` | `item_count`, `has_record` | write to file |
| `SELECT_IN` | `0x58` | - | set selected input file |
| `SELECT_OUT` | `0x59` | - | set selected output file |
| `EOF_TEST` | `0x5A` | - | pop file no, push bool |
| `COPY_FILE` | `0x5B` | - | copy file |
| `CURSOR` | `0x5C` | - | cursor positioning |
| `PAGE` | `0x5D` | - | page break |
| `SYS_STMT` | `0x5E` | `argc` | `SYS` statement |
| `SYS_FN` | `0x5F` | `argc` | numeric `SYS()` |
| `SYS_STR_FN` | `0x60` | `argc` | string `SYS$()` |

### 7.6 DATA and Flow Helpers

| Opcode | Value | Operands | Meaning |
|---|---:|---|---|
| `READ_DATA` | `0x61` | `lval_count` | read from DATA cursor |
| `RESTORE_DATA` | `0x62` | `label_id_idx` | reset DATA cursor |
| `EOD_TEST` | `0x63` | - | push end-of-data bool |
| `FOR_INIT` | `0x64` | `id_idx`, `flags` | initialize FOR state |
| `FOR_NEXT` | `0x65` | `id_idx`, `loop_pc` | step/check FOR |
| `CASE_INIT` | `0x66` | - | pop case expression, store temp |
| `CASE_MATCH` | `0x67` | `relop` | compare temp with WHEN expr |
| `LOOP_EXIT` | `0x68` | `target_pc` | implement `EXIT [if]` |

### 7.7 Trap, Errors, Control Modes

| Opcode | Value | Operands | Meaning |
|---|---:|---|---|
| `ENTER_TRAP` | `0x70` | `handler_pc`, `endtrap_pc` | push trap frame |
| `LEAVE_TRAP` | `0x71` | - | pop trap frame |
| `RETRY` | `0x72` | - | jump to trap body start |
| `SET_ESC` | `0x73` | `0|1` | `TRAP ESC-`/`TRAP ESC+` |
| `THROW` | `0x74` | `error_code`, `msg_const` | raise runtime error |
| `STOP_STMT` | `0x75` | `has_message` | `STOP` semantics |
| `TRACE_SET` | `0x76` | `0|1` | `TRACE on/off` |
| `OS_CMD` | `0x77` | - | execute OS command |
| `FS_DELETE` | `0x78` | - | delete file |
| `FS_CHDIR` | `0x79` | - | change directory |
| `FS_MKDIR` | `0x7A` | - | create directory |
| `FS_RMDIR` | `0x7B` | - | remove directory |
| `FS_DIR` | `0x7C` | - | list directory |
| `SET_UNIT` | `0x7D` | - | `UNIT` command |

## 8. Statement Lowering Map

This table maps current `exec_line` command handling to `OCB1` lowering.

| Current cmd (`pdcexec.c`) | Lowering pattern |
|---|---|
| `idSYM`, `dataSYM`, `nullSYM`, `useSYM`, `exportSYM` | no emitted runtime op; metadata only |
| `becomesSYM` | expression ops + `STORE_*` |
| `printSYM` | args + `PRINT_CON` or `PRINT_FILE` |
| `inputSYM` | lvalues + `INPUT_CON` or `INPUT_FILE` |
| `readSYM` | `READ_FILE` or `READ_DATA` |
| `writeSYM` | values + `WRITE_FILE` |
| `openSYM` | push args + `OPEN_FILE` |
| `closeSYM` | `CLOSE_FILE` |
| `select_inputSYM` | expr + `SELECT_IN` |
| `select_outputSYM` | expr + `SELECT_OUT` |
| `restoreSYM` | `RESTORE_DATA` |
| `whileSYM` / `endwhileSYM` | `JMP_F` to end, body, `JMP` to start |
| `repeatSYM` / `untilSYM` | body then cond + `JMP_F` back |
| `ifSYM` / `elifSYM` / `elseSYM` / `endifSYM` | chained conditional jumps |
| `forSYM` / `endforSYM` | `FOR_INIT`, body, `FOR_NEXT` |
| `loopSYM` / `endloopSYM` / `exitSYM` | loop labels + `LOOP_EXIT` |
| `caseSYM` / `whenSYM` / `otherwiseSYM` / `endcaseSYM` | `CASE_INIT`, `CASE_MATCH`, jumps |
| `trapSYM` (long form) | `ENTER_TRAP`, body, jump end, handler, `LEAVE_TRAP` |
| `trapSYM` (ESC form) | `SET_ESC` |
| `handlerSYM` / `endtrapSYM` | label boundaries for trap block |
| `retrySYM` | `RETRY` |
| `execSYM` (PROC call) | evaluate args + `CALL`/`CALL_IND` |
| function call in expression | evaluate args + `CALL`/`CALL_IND`, value on stack |
| `returnSYM` in PROC | `RET` |
| `returnSYM` in FUNC | value + `RETV` |
| `procSYM`, `funcSYM`, `moduleSYM` | routine metadata; code compiled in routine section |
| `endprocSYM`, `endmoduleSYM` | implicit `RET` |
| `endfuncSYM` | verifier error unless explicit `RETV` on all paths |
| `sysSYM` | args + `SYS_STMT` |
| `osSYM` | expression + `OS_CMD` |
| `delSYM` | expression + `FS_DELETE` |
| `chdirSYM` / `mkdirSYM` / `rmdirSYM` / `dirSYM` / `unitSYM` | filesystem/system opcodes |
| `pageSYM` / `cursorSYM` / `copySYM` | corresponding I/O opcodes |
| `stopSYM` | `STOP_STMT` |
| `traceSYM` | `TRACE_SET` |
| `endSYM` | `HALT` |
| `runSYM` | compile-time forbidden in bytecode unit; keep command-loop behavior |

## 9. Parameter Passing Semantics in Bytecode

### 9.1 Value Parameters

Compiler evaluates argument expression and pushes value.

### 9.2 `REF` Parameters

Compiler emits lvalue form and passes `REFCELL`.
`LOAD_SYM`/`STORE_SYM` dereference this cell in callee.

### 9.3 `NAME` Parameters

Compiler emits hidden thunk routine for argument expression.
Call site captures caller env and pushes `NAMETHUNK`.
Callee symbol read evaluates thunk in captured env.

### 9.4 `PROC`/`FUNC` Parameters

Passed as `ROUTREF`; `CALL_IND` resolves these before lexical/global lookup.

## 10. Modules and External Routines

### 10.1 `MODULE`/`USE`/`EXPORT`

- Scanner phase resolves `USE` names.
- `MODULES` section records export lists and use lists.
- VM initializes module executable statements before main run.
- Exported routine calls inject module alias env exactly as current runtime.

### 10.2 `EXTERNAL`

Routine descriptor flags model static/dynamic behavior:

- static external: loaded once, cached by routine descriptor
- dynamic external: loaded at call, freed on return

`CALL` handles this implicitly by consulting routine flags and filename expression handle.

## 11. Error and Trap Semantics

- Runtime errors use existing OpenComal error codes.
- On `THROW` or runtime helper error with a non-empty trap stack, control jumps to the nearest handler block.
- On `THROW` or runtime helper error with an empty trap stack, execution aborts with populated error state (`line`, message, code).
- `RETRY` is valid only in trap handler context.

`ENTER_TRAP` records:

- trap body start pc
- handler pc
- endtrap pc
- dynamic segment marker (for unloading on trap transitions)

## 12. Verification Rules (Load-Time)

The bytecode loader must reject invalid units before execution:

- unknown major version
- missing required sections
- malformed indices or out-of-range references
- branch targets outside `CODE`
- invalid `CALL` targets or wrong argument count
- stack underflow by static simulation
- type violations for arithmetic/logical opcodes
- `RETRY` outside trap handler region
- `RETV` in `PROC` or missing return path in `FUNC`

## 13. `LIST`, Trace, and Debug Contract

`OCB1` is required to preserve listing and trace usability:

- every source line maps through `LINEMAP`
- canonical line text is stored in `SRCLINES`
- `LINE` opcode updates current line context for error reporting

This decouples listing from transient AST pointers and supports safe listing in test drivers.

## 14. Minimal Example

Comal:

```comal
10 a:=1
20 WHILE a<3 DO
30   PRINT a
40   a:+1
50 ENDWHILE
60 END
```

Possible `CODE` (logical):

```text
0: LINE 10
1: PUSH_CONST 1
2: STORE_SYM a
3: LINE 20
4: LOAD_SYM a
5: PUSH_CONST 3
6: LT
7: JMP_F 16
8: LINE 30
9: LOAD_SYM a
10: PRINT_CON 1,0
11: LINE 40
12: LOAD_SYM a
13: PUSH_CONST 1
14: ADD
15: STORE_SYM a
16: JMP 3
17: LINE 60
18: HALT
```

## 15. Migration Notes

- Keep `.sq` support as parser/AST serialization for compatibility.
- Add `.ocb` loader next to `.sq` loader.
- Introduce compiler path: parse -> scan -> lower -> verify -> emit `OCB1`.
- Run existing integration tests in `samples/tests` against both interpreter and bytecode VM.

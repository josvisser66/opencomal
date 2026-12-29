# OCS1 editable programs

`SAVE` writes the editor's parsed program, including line numbers, comments,
identifiers, expressions and original floating-point spellings. You can
save an unfinished block or an external library before it can run on its
own. `LOAD` reconstructs the program without executing commands. The editor
rebuilds indentation and block information, and the VM compiles on demand.
Whitespace discarded by the parser is already gone when you save.

| Commands | Contents | Example |
| --- | --- | --- |
| `SAVE`, `LOAD` | Editable program in OCS1 | `first.cml` |
| `LIST`, `ENTER` | Text for editing, merging and version control | `first.lst` |
| `CSAVE`, `CLOAD` | [Compiled VM instructions](bytecode.md) in OCB1 | `first.ocb` |

The filename is your choice. Existing `.sq` library references work.
`opencomalrun` recognizes the file signature regardless of its extension.
Use `--bytecode` to require a compiled image or `--recursive` to run an
editable program with the recursive interpreter.

## Moving from SqAsH

On a system that can read your original file, use a new name to retain
the version for older interpreters.

```text
$ load "original.sq"
Loaded legacy SqAsH file. SAVE writes OCS1.
$ save "converted.cml"
```

**A bare `SAVE` after `LOAD` replaces the original file with OCS1.**
Older SqAsH-only interpreters cannot read it. SqAsH version 0x1256 used
native integers, OS identifiers and parser tokens. Its reader requires
a compatible system and layout. If necessary, use the original interpreter
to `LIST` the program to a text file, then `ENTER` that file and `SAVE` it
with the new interpreter. Only `ENTER` trusted listings because they can
contain unnumbered commands.

The reader checks a complete file in a separate memory pool before
replacing the current program. A failed read or decode leaves the editor,
filename, unsaved changes, compiled program and suspended run intact.
The writer creates a temporary file in the destination directory, checks
all writes and the close, then renames it into place. The directory must
allow file creation. On POSIX, an existing destination must be a writable
regular file. Saving through a symbolic link is refused.

## File layout

Counts, indices, lengths, tags, line deltas and symbol IDs use unsigned
LEB128 in the shortest possible representation, up to 64 bits. A blob is
a length followed by exactly that many bytes, without a terminator. A
list is a count followed by that many items. Flags are one byte, 0 or 1.
Strings and comments retain their bytes without character conversion.

| Field in file order | Encoding |
| --- | --- |
| Signature | Four ASCII bytes `OCS1`. The digit identifies the format version. |
| File flags | One zero byte. Other values are reserved. |
| Names | List of distinct identifier blobs in first-use order, including any `#` or `$` suffix. Indices start at 1. Zero denotes an absent optional name. |
| Lines | List of records in increasing line-number order. |
| Checksum | Little-endian CRC-32 as used by zlib, over every preceding byte. |

Each line is a delta from the previous line number followed by a blob.
Start at line zero. Only the first delta may be zero. The blob starts
with `2 × statement ID + has_comment`. If the low bit is set, a comment
blob follows, even for an empty `//`. Statement operands follow the comment.
Statement zero has no operands. Each line and the file must end exactly
where declared.

The fixed [symbol table](../src/pdcwire.c) shares IDs 0–65 with OCB1
and reserves 66–100 for source operands. [Built-ins](../src/pdcfunc.h)
use IDs 4000–4038. These numbers are independent of parser tokens.
The reader and writer share the operand order in
[`statement` and `expression`](../src/pdcsqash.c). Keep existing IDs and
layouts stable when adding language features.

### Expressions

Expression trees use prefix order. Each starts with a tag.

| Tag | Expression | Following fields |
| ---: | --- | --- |
| 0 | Absent | None |
| 1 | Constant | Symbol |
| 2 | Unary operation | Symbol, operand |
| 3 | Binary operation | Symbol, expression pair |
| 4 | Integer | Signed value encoded with ZigZag and unsigned LEB128 |
| 5 | Floating-point literal | Little-endian IEEE 754 binary64, original spelling blob |
| 6 | Substring | Expression, bounds pair |
| 7 | String literal | Blob |
| 8 | Numeric identifier | Name index, argument list |
| 9 | String identifier | Name index, argument list, optional bounds pair |
| 10, 11 | `SYS`, `SYS$` | Argument list |
| 12, 13 | Numeric or string type marker | Expression |
| 14, 15 | Numeric or string array | Name index |

A pair starts with a mode. Mode 0 is absent. Mode 1 stores a single
expression shared by both bounds. Mode 2 stores two expression slots,
each with its own tag. This preserves the difference between evaluating
`f#` once in `s$(:f#:)` and twice in `s$(f#:f#)`. Optional operands use
tag 0 where the grammar permits it. An inline statement in `IF`, `WHILE`,
`REPEAT` or `FOR` has a presence flag followed, when present, by the
statement ID and operands without a line number or comment.

The current reader checks the host's integer range, identifier and
literal lengths, expression depth, list counts, symbol kinds and references.
It accepts incomplete programs. Execution still requires the normal
language checks. The checksum detects accidental damage. Only run programs
you trust.

Win32 and Win64 both have a signed 32-bit `long`. An OCS1 integer outside
that range cannot load there. A text listing can be entered on Windows,
where the parser promotes large numeric literals to floating point.
This can change precision or integer arithmetic. The `boundaries.lst`
sample deliberately exercises this distinction.

### Example

The complete save of `10 PRINT 42` occupies 21 bytes.

```text
4f 43 53 31 00     OCS1 and zero flags
00 01              no identifiers, one line
0a 08              line delta 10, eight bytes of content
50 00 01           PRINT (40 × 2), no modifier, one item
0c 04 54           numeric expression, integer, ZigZag(42) = 84
00 00              no item separator or trailing separator
55 ff 89 2e        checksum in little-endian order
```

## Verification

`make -C src test_save` checks the example bytes, legacy migration,
malformed input, failed writes, suspended execution, obfuscation and
round trips of the sample programs and libraries. It also runs as part
of `make tests`.

The macOS and Linux builds produced identical OCS1 files for all 167
inputs. A separate macOS check loaded each save, wrote a listing and
entered the listing into an empty editor. Saving again reproduced every
file byte for byte, including the negative substring bounds in
`values.lst`. Sizes below are in bytes, with no compression.

| Input | Native SqAsH on macOS | OCS1 |
| --- | ---: | ---: |
| `recurse.lst` | 615 | 130 |
| `prime.lst` | 780 | 216 |
| `verbaal.lst` | 7,605 | 2,343 |
| `values.lst` | 5,516 | 1,576 |
| `slpl.lst` | 55,806 | 13,533 |
| **160 programs and 7 libraries** | **291,430** | **79,015** |

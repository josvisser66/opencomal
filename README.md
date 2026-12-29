# OpenComal

OpenComal is a free implementation of the COMAL programming language.
It provides an interactive interpreter, a runtime-only executable for
saved programs, example programs, regression tests, and historical
documentation about the language and this implementation.

COMAL, short for Common Algorithmic Language, was designed as a
structured alternative to early microcomputer BASIC dialects. It keeps
the approachable, line-oriented style of BASIC while adding procedures,
functions, structured loops, modules, and stronger program organization.

To build OpenComal from source, follow the
[development environment guide](doc/development.md). It covers macOS,
Debian and Ubuntu, the first test run, and optional Windows cross-compilation.

[src/VERSION](src/VERSION) holds the release version. Run
`bin/opencomal --version` to identify an installed binary.

## What is included

- `bin/opencomal` - the interactive interpreter, produced by `make`.
- `bin/opencomalrun` - a runtime-only launcher for saved OpenComal
  programs.
- `samples/examples/` - general example programs in LIST format.
- `samples/tests/` - regression test programs.
- `doc/OpenComal.txt` - the main language and implementation manual.
- `doc/whitepaper1.txt` - notes on `STATIC` and `MODULE`.
- `www/playground/` - assets for the WebAssembly playground.

## Requirements

Native builds use GNU Make, Bash, a C compiler, Bison, Flex, ncurses and
GNU Readline. The tests also need Python 3. See the installation steps
for [macOS](doc/development.md#macos) or
[Debian and Ubuntu](doc/development.md#debian-and-ubuntu).

## Build

From the repository root:

```sh
make
```

This delegates to `src/Makefile` and builds the main binaries into
`bin/`:

```text
bin/opencomal
bin/opencomalrun
bin/opencomal_defsys
bin/opencomalrun_defsys
```

You can also build directly from `src/`:

```sh
make -C src
```

To remove generated objects, parser output, and binaries:

```sh
make clean
```

## Windows builds

To cross-compile from macOS or Linux,
[install the MinGW-w64 compilers](doc/development.md#windows-cross-compilation)
and choose a target from the project root.

| Command | Architecture | Output directory |
| --- | --- | --- |
| `make win64` | x86-64, recommended | `bin/win64/` |
| `make win32` | 32-bit x86 | `bin/win32/` |
| `make -j4 windows` | Both | Both directories |

Each directory contains the interactive `opencomal.exe` and the standalone
`opencomalrun.exe` launcher. Copy the pair for your architecture to a
Windows machine with the Universal C Runtime. The executables use the
Windows console and link the MinGW runtime statically. No MinGW DLLs
need to accompany them. From PowerShell in that directory, try

```powershell
.\opencomal.exe --version
.\opencomal.exe
.\opencomalrun.exe first.cml
```

The editor supports line editing, command history and redirected input.
The launcher recognizes both editable OCS1 programs and compiled OCB1
images. As on the other platforms, only run programs you trust.

Both Windows architectures use a signed 32-bit COMAL integer. When moving
programs with larger integer literals from a 64-bit Unix host, use
[`LIST` and `ENTER`](doc/save_format.md) and check the numeric results.

`make test_windows` builds both targets and checks the executable headers,
architectures and build identities. To also run both editors and launchers,
use `make test_windows WINE=wine` with a Wine installation that supports
both architectures. On Windows you can use `python src/test_windows.py`
in a copy of the built project including `src/.build-number`. The tests
require Python 3 and exercise recursion, SLPL, binary file handling and
interchange between the two architectures.

## Version and build number

Every executable prints its version, build number and platform at startup.
Use `--version` for a single line of output, even without a terminal or a
program file. It exits before reading startup files or starting a test.

```sh
bin/opencomal --version
bin/opencomalrun --version
bin/opencomal_tests --version
```

Edit only [src/VERSION](src/VERSION) to change the release version.
The first build in a clean checkout starts at 1. GNU Make generates
`src/build.h` once for the whole build, including parallel builds.
Source, header, grammar, version or build rule changes trigger a new
number on the next build. Building another tool from unchanged sources
reuses the number. A no-op make leaves it alone. A clean rebuild advances
it because `make clean` removes the header and preserves the local counter
in `src/.build-number`. Both files are ignored by Git. Numbers are local to
a checkout and identify the build embedded in each executable.

COMAL programs can use `SYS$(version)` for the full version string,
`SYS(version)` for the numeric major and minor version, and `SYS(build)`
or `SYS$(build)` for the build number as an integer or a string.
Run `make -C src test_version` to check all seven native executables
and the counter's behavior in a temporary directory.

## Run the interpreter

Start the interactive interpreter:

```sh
bin/opencomal
```

At the OpenComal prompt, `AUTO` enters numbered program lines for you:

```text
$ auto
10 for f=1 to 10
20 print f
30 next
40 print "OpenComal rules!"
50
```

Press `Ctrl-C` to leave automatic entry mode, then list and run the
program:

```text
$ list
$ run
```

Save it:

```text
$ save "first.cml"
$ quit
```

Run the saved program with the runtime executable:

```sh
bin/opencomalrun first.cml
```

`SAVE` writes a portable, editable OCS1 program. It preserves line numbers,
comments and literals, including in unfinished programs. Use `LIST` and
`ENTER` to exchange plain text.

`LOAD` also reads compatible native SqAsH files. To keep a copy for an
older interpreter, use a different filename when you save the converted
program. A bare `SAVE` replaces the file you loaded.

```text
$ load "old.sq"
$ save "converted.cml"
```

See [the save format](doc/save_format.md) for compatibility, layout and tests.

## Running compiled programs

`RUN` and `opencomalrun` use the stack VM by default. Existing saved
programs work with the launcher. For comparison, use `opencomal --recursive`
or `opencomalrun --recursive first.cml`.

To save a compiled program and run it from the file, enter these commands
at the prompt with a program in memory.

```text
COMPILE
CSAVE "first.ocb"
CRUN "first.ocb"
```

Use `CRUN` alone to run the installed program again. To inspect a file
before running it, use `CLOAD "first.ocb"`, then `CLIST` and `CRUN`.
Both forms of loading preserve editable source. If the file cannot be
loaded, nothing runs and the previously installed program stays available.

Run the same image from the shell with `bin/opencomalrun first.ocb`.
The launcher identifies editable and compiled programs by their contents,
regardless of filename. Use `--bytecode` to require a compiled image.
`RUN` prefers editable source and reuses compiled code until the source
changes or the installed program is replaced. Each run starts with fresh
variables and module state.

`CSAVE` writes compact OCB1 1.8 files. Runtime errors still report COMAL
line numbers. To include the formatted statements in diagnostics, use
`CSAVE "first-debug.ocb", DEBUG` after `COMPILE`. Editor runs always have
the statement text. Compact files still contain identifiers, literals
and input prompts.

The current loader also reads valid OCB1 1.7 files. Use `CLOAD` followed
by `CSAVE` to convert one. Recompile older files and any early 1.7 files
that fail to load at `TRACE ON`. Older launchers need updating to read 1.8.

Only run trusted programs, since they can access files and
execute operating system commands. See the [VM guide](doc/bytecode.md).

## Run sample programs

Most sample files are in LIST format (`.lst`). Enter them into a fresh
interpreter session rather than loading them as saved binary programs:

```text
$ new
$ enter "samples/examples/prime.lst"
$ run
```

See `samples/README` for more notes on the example and test programs.

## Tests

The default macOS and Linux builds enable AddressSanitizer and
UndefinedBehaviorSanitizer. The launcher, numeric boundary, example program
and malformed-image tests require Python 3. The keyboard tests use a
pseudo-terminal and run without user input. Run the full suite with

```sh
make tests
```

The test runner compiles the programs in `samples/tests/`, runs them
through both the interpreter path and the runtime path, and prints a
summary table.

There is also a Docker-backed test target:

```sh
make run-tests
```

## Docker

Build the container image tagged with the version from `src/VERSION`:

```sh
make container
```

Run OpenComal inside the container:

```sh
make run
```

`make container` prepares the same build number used by native targets.
The Dockerfile builds the interpreter in one Ubuntu stage, then copies
the binaries, samples, selected docs, and default `opencomalrc` into a
smaller runtime image.

## Platform notes

Linux and macOS share POSIX support. Both Windows targets use
`src/pdcwin32.c`. The old `make -C src -f Makefile.w32` entry point
delegates to the MinGW-w64 Win32 build. For the historical MS-DOS build,
`make -C src dosprep` prepares the generated files and build number.
Older ports are available under `contrib/`.

OpenComal was designed to isolate system-dependent code behind a small
set of platform entry points. `doc/OpenComal.txt` has more background on
the porting model.

## Documentation

Start with:

- [Development environment](doc/development.md) - toolchains, builds and tests.
- `doc/QUICKSTART` - the original quick start tutorial.
- `doc/BUILD` - historical build notes.
- `doc/OpenComal.txt` - main OpenComal documentation.
- `doc/PLATFORMS` - historical platform notes.
- `doc/CHANGES` and top-level `CHANGES` - release history.

## License

OpenComal is covered by the GNU General Public License. See
`doc/LICENSE` for the full license text.

## Author

OpenComal was created by Jos Visser.

- Email: `josvisser66@gmail.com`
- Historical project page: `http://www.josvisser.nl/opencomal`

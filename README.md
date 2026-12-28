# OpenComal

OpenComal is a free implementation of the COMAL programming language.
It provides an interactive interpreter, a runtime-only executable for
saved programs, example programs, regression tests, and historical
documentation about the language and this implementation.

COMAL, short for Common Algorithmic Language, was designed as a
structured alternative to early microcomputer BASIC dialects. It keeps
the approachable, line-oriented style of BASIC while adding procedures,
functions, structured loops, modules, and stronger program organization.

The current source tree reports version `0.2.12-draft` in
`src/VERSION`.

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

For a native Unix-like build you need:

- `make`
- a C compiler (`gcc` on Linux, `clang` on macOS)
- `bison`
- `flex`
- `ncurses`
- `readline`

On Debian or Ubuntu:

```sh
sudo apt install make gcc bison flex libreadline-dev ncurses-dev
```

On macOS with Homebrew:

```sh
brew install bison flex readline ncurses
```

The macOS Makefile currently assumes Homebrew's readline headers and
libraries are under `/opt/homebrew/opt/readline`, which is the default
location on Apple Silicon.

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

## Running compiled programs

`RUN` and `opencomalrun` use the stack VM by default. Existing saved
programs work with the launcher. For comparison, use `opencomal --recursive`
or `opencomalrun --recursive first.cml`.

To save and reload compiled code, enter these commands at the prompt
with a program in memory.

```text
COMPILE
CSAVE "first.ocb"
CLOAD "first.ocb"
CLIST
CRUN
```

Run the same image from the shell with `bin/opencomalrun first.ocb`.
Use `--bytecode` for other file extensions. CLOAD preserves editable
source. CRUN executes the installed program. RUN prefers editable
source and reuses compiled code until the source changes or the installed
program is replaced. Each run starts with fresh variables and module
state. CSAVE encodes the program on demand. Recompile images made before
OCB1 1.7 and any early 1.7 images that fail to load at `TRACE ON`.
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
make -C src tests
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

The Dockerfile builds the interpreter in one Ubuntu stage, then copies
the binaries, samples, selected docs, and default `opencomalrc` into a
smaller runtime image.

## Platform notes

The actively maintained Unix-like build uses OS-specific glue modules
for Linux and macOS plus shared POSIX support. Historical support files
for MS-DOS and Win32 are still present (`src/Makefile.dos`,
`src/Makefile.w32`, `src/pdcmsdos.c`, `src/pdcwin32.c`), and older port
files are available under `contrib/`.

OpenComal was designed to isolate system-dependent code behind a small
set of platform entry points. `doc/OpenComal.txt` has more background on
the porting model.

## Documentation

Start with:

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

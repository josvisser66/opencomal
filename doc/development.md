# Setting up an OpenComal development environment

Install the tools for [macOS](#macos) or [Debian and Ubuntu](#debian-and-ubuntu),
then [build OpenComal](#build-and-run) and [run the tests](#run-the-tests).
Either host can also [build Windows executables](#windows-cross-compilation).

## Install the native tools

### macOS

Run `xcode-select -p` in Terminal. If it reports that no developer tools
are installed, run the following command and finish the
[Apple Command Line Tools installation](https://developer.apple.com/documentation/xcode/installing-the-command-line-tools)
before continuing.

```sh
xcode-select --install
```

The Apple tools provide Git, Clang and GNU Make. Install
[Homebrew](https://brew.sh/) if needed and follow its shell setup
instructions so that `brew` works in a new terminal. Then run

```sh
brew install readline ncurses python
bison --version
flex --version
```

The Bison and Flex versions supplied with the Apple tools work for
OpenComal. If either command is missing or you want the Homebrew versions,
install both and put them first on your shell's search path.

```sh
brew install bison flex
export PATH="$(brew --prefix bison)/bin:$(brew --prefix flex)/bin:$PATH"
```

Run `brew --prefix readline`. The [macOS build rules](../src/Makefile)
use `/opt/homebrew/opt/readline`, the default on Apple Silicon. If the
command prints a different path, as on an Intel Mac, tell Clang where
to find the headers and library before building.

```sh
export CPATH="$(brew --prefix readline)/include${CPATH:+:$CPATH}"
export LIBRARY_PATH="$(brew --prefix readline)/lib${LIBRARY_PATH:+:$LIBRARY_PATH}"
```

The `export` commands apply to the current shell. To reuse them in new
zsh sessions, add the lines you need to `~/.zshrc` after Homebrew's setup.

### Debian and Ubuntu

Install GCC, GNU Make, the parser tools, terminal development libraries
and Python 3 for the tests.

```sh
sudo apt update
sudo apt install git build-essential bash bison flex libreadline-dev libncurses-dev python3
```

## Build and run

If you already have a checkout, open a shell in its root directory.
Otherwise, clone the repository first.

```sh
git clone https://github.com/josvisser66/opencomal.git
cd opencomal
```

Run all remaining shell commands from the directory containing `src/`
and `samples/`. Check the available targets, build and verify both programs.

```sh
make help
make -j4
bin/opencomal --version
bin/opencomalrun --version
```

Both `--version` commands should print the same release, build number and host
platform. A fresh checkout starts at build 1. The executables run
directly from `bin/` without a system-wide installation.

Start `bin/opencomal` in a terminal. At the OpenComal prompt, enter these
commands one line at a time.

```text
ENTER "samples/tests/recurse.lst"
RUN
QUIT
```

The [recursion example](../samples/tests/recurse.lst) prints `130` and
then `7`. Answer `y` at the `Proceed?` prompt to quit. If OpenComal
cannot find the file, check that you started in the repository root and
that `~/.opencomalrc` did not change the working directory.

Use `bin/opencomalrun` for [saved programs](../README.md#run-the-interpreter)
or [compiled images](../README.md#running-compiled-programs).
The `_defsys` binaries use a minimal terminal interface for scripted tests.

## Run the tests

For a quick check while editing the VM, build the test runner and compare
the recursive interpreter and VM on the same example.

```sh
make -C src test_build
bin/opencomal_tests "$PWD/samples/tests" --diff recurse.lst
```

Look for `MATCH` in the output, errors and status columns, followed by
`OK` in the result column. Replace `recurse.lst` with another file from
`samples/tests/` to focus on a different program.

Run the full native suite before submitting changes.

```sh
make -j4 tests
```

The Python tests use only the standard library. Native development
builds enable AddressSanitizer and UndefinedBehaviorSanitizer by default.
Some programs deliberately raise COMAL errors. Check the test results
and the exit status of `make`.

| To check | Command |
| --- | --- |
| VM execution and interpreter comparisons | `make -C src test_vm` |
| Program saves and reloads | `make -C src test_save` |
| Runtime launcher and terminal I/O | `make -C src test_runtime` |
| Versions and build numbers | `make -C src test_version` |

See the [VM validation notes](bytecode.md#10-validation-expectations)
and the [save format](save_format.md) for more detail.

If you have [Docker](../README.md#docker) running, `make run-tests` builds
the Ubuntu image and runs the sample regression programs inside it.
Use `make tests` on the host for the full suite, including the Python tests.

## Rebuilding after changes

Run `make` after editing source files. Edit `src/pdcpars.y` and
`src/pdclex.l` for grammar and scanner changes. Make runs Bison and Flex
to regenerate `pdcpars.tab.c`, `pdcpars.tab.h` and `lex.yy.c` in `src/`.

After switching compilers or changing compiler flags, run `make clean`
and then `make -j4`. Cleaning removes generated files and binaries for
all targets, including Windows. It preserves `src/.build-number`, so
a clean rebuild advances the [build number](../README.md#version-and-build-number).
Leave the generated files and local counter out of commits.

## Windows cross-compilation

Start with the host tools above. On macOS, install
[MinGW-w64 with Homebrew](https://formulae.brew.sh/formula/mingw-w64).

```sh
brew install mingw-w64
```

On Debian or Ubuntu, install the
[MinGW-w64 C compilers](https://packages.debian.org/trixie/gcc-mingw-w64).

```sh
sudo apt install gcc-mingw-w64
```

Check both compiler targets in the same shell you use for `make`.

```sh
i686-w64-mingw32-gcc -dumpmachine
x86_64-w64-mingw32-gcc -dumpmachine
```

Expect `i686-w64-mingw32` and `x86_64-w64-mingw32` respectively.
If your compilers have different names, pass `WIN32_CC` or `WIN64_CC`
to Make, for example `make win64 WIN64_CC=/path/to/x86_64-w64-mingw32-gcc`.

```sh
make -j4 windows
make test_windows
```

Each of `bin/win32/` and `bin/win64/` now contains `opencomal.exe`
and `opencomalrun.exe`. Use `make win32` or `make win64` to build just
one architecture, or `make -j4 all windows` to build native and Windows
binaries together.

`make test_windows` builds both architectures and verifies their executable
headers, target architectures and embedded versions. On macOS and Linux,
`Execution skipped` is expected unless you configure Wine. To exercise
the editors and launchers too, choose one of these options.

- With Wine configured to run both 32-bit and 64-bit executables, run
  `make test_windows WINE=wine` on the build host.
- On Windows, copy the built project, including both binary directories,
  `samples/`, `src/test_windows.py`, `src/VERSION` and the matching
  `src/.build-number`. Git ignores the counter, so include it explicitly.
  From the project root in PowerShell, run `python src/test_windows.py`
  with Python 3.

For distribution and runtime requirements, see
[Windows builds](../README.md#windows-builds).

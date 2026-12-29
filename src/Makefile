#
# OpenComal -- a free Comal implementation
#
# This file is part of the OpenComal package.
# (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
#
# The OpenComal package is covered by the GNU General Public
# License. See doc/LICENSE for more information.
#

BYTECODE_SRC=pdcbyte.c pdcprogram.c pdccomp.c pdcenc.c pdcwire.c pdcdec.c pdcverify.c pdcvm.c pdcdis.c
BYTECODE_OBJ=$(BYTECODE_SRC:.c=.o)
BYTECODE_TEST_OBJ=$(BYTECODE_SRC:.c=_test.o)

TARG1=../bin/opencomal
TARG1D=../bin/opencomal_defsys
OBJ1=pdcpars.tab.o lex.yy.o pdcmain.o pdcmisc.o pdccmd.o  pdclexs.o pdcwords.o \
	pdcid.o  pdcscan.o pdcparss.o pdcenv.o pdcsym.o pdcexec.o pdclist.o \
	pdcfree.o pdcexp.o pdcmem.o pdcsave.o pdcsqash.o pdcstr.o pdcprog.o pdcext.o \
	pdcseg.o pdcval.o pdccloop.o pdcmod.o $(BYTECODE_OBJ)

TARG2=../bin/opencomalrun
TARG2D=../bin/opencomalrun_defsys
OBJ2=pdclist.o pdcwords.o pdcmain.o pdcmisc.o \
	pdcid.o  pdcscan.o pdcenv.o pdcsym.o pdcexec.o pdcfree.o \
	pdcexp.o pdcmem.o pdcsave.o pdcsqash.o pdcstr.o pdcprog.o pdcext.o pdcseg.o \
	pdcval.o pdcrun.o pdcmod.o $(BYTECODE_OBJ)

DSYS=pdcdsys.o pdcposix.o

TARG3=../bin/opencomal_tests
TEST_COMMON=pdcpars.tab.o lex.yy.o pdctests.o pdcmisc.o pdccmd.o  pdclexs.o pdcwords.o \
	pdcid.o  pdcscan.o pdcparss.o pdcenv.o pdcsym.o pdcexec.o pdclist.o \
	pdcfree.o pdcexp.o pdcmem.o pdcsave.o pdcsqash.o pdcstr.o pdcprog.o pdcext.o \
	pdcseg.o pdcval.o pdccloop.o pdcmod.o
OBJ3=$(TEST_COMMON) $(BYTECODE_TEST_OBJ)
BENCH=../bin/opencomal_bench
PROFILER=../bin/opencomal_profile
TARGETS=$(TARG1) $(TARG2) $(TARG1D) $(TARG2D) $(TARG3) $(BENCH) $(PROFILER)

# Determine the operating system
UNAME_S := $(shell uname -s)

ASAN=-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer
RM=rm -f

ifeq ($(UNAME_S), Darwin)
	OS=pdcmac.o pdcposix.o
	CC=clang
	COPTS=-c -Wall -ggdb -DOS_MAC $(PROFILE) -I/opt/homebrew/opt/readline/include -pg $(ASAN)
	OSLDOPTS=-lncurses  -L/opt/homebrew/opt/readline/lib -lreadline $(ASAN)
else ifeq ($(UNAME_S), Linux)
	OS=pdclinux.o pdcposix.o
	CC=gcc
	COPTS=-c -ggdb -pedantic -Wall -DOS_LINUX $(PROFILE) $(ASAN)
	# COPTS=-c -pedantic -Wall -DOS_LINUX $(PROFILE)
	OSLDOPTS=$(ASAN) -lncurses -lreadline
else ifeq ($(UNAME_S), Webasm)
	OS=pdcwasm.c
	CC=emcc
	COPTS=-c
	OSLDOPTS=-sEXPORTED_RUNTIME_METHODS=stringToNewUTF8 -sASYNCIFY --preload-file ../samples@/ -sSTACK_SIZE=131072
endif

# C compiler
LDOPTS=-lm $(OSLDOPTS)

.PHONY: all tests test_build test_vm test_clist test_runtime test_save test_version buildinfo dosprep almostclean clean

all: $(TARG1) $(TARG2) $(TARG1D) $(TARG2D)

# Both Windows targets use the normal interpreter and launcher source lists.
# Only the console backend, compiler and object directories are different.
WIN32_CC ?= i686-w64-mingw32-gcc
WIN64_CC ?= x86_64-w64-mingw32-gcc
WIN_CFLAGS ?= -std=gnu11 -O2 -Wall
WIN_LDFLAGS ?= -static -s -Wl,--stack,8388608

.PHONY: win32 win64 windows test_windows
windows: win64 win32

test_windows: windows
	python3 test_windows.py

define windows_rules
win$(1): ../bin/win$(1)/opencomal.exe ../bin/win$(1)/opencomalrun.exe

obj-win$(1) ../bin/win$(1):
	mkdir -p $$@

obj-win$(1)/pdcmain.o obj-win$(1)/pdcext.o: build.h
obj-win$(1)/%.o: %.c pdcpars.tab.h Makefile | obj-win$(1)
	$$(WIN$(1)_CC) $$(WIN_CFLAGS) -DOS_WIN32 -MMD -MP -c -o $$@ $$<

../bin/win$(1)/opencomal.exe: $(addprefix obj-win$(1)/,$(OBJ1) pdcwin32.o) | ../bin/win$(1)
	$$(WIN$(1)_CC) $$(WIN_LDFLAGS) -o $$@ $$^ -lm

../bin/win$(1)/opencomalrun.exe: $(addprefix obj-win$(1)/,$(OBJ2) pdcwin32.o) | ../bin/win$(1)
	$$(WIN$(1)_CC) $$(WIN_LDFLAGS) -o $$@ $$^ -lm
endef
$(eval $(call windows_rules,32))
$(eval $(call windows_rules,64))

# One real prerequisite for the whole build, including stand-alone targets.
# Exclude generator output so building another tool cannot bump the counter.
GENERATED=build.h lex.yy.c pdcpars.tab.c pdcpars.tab.h pdcpars.c pdcpars.h pdclex.c
BUILD_INPUTS=VERSION genversion Makefile $(filter-out $(GENERATED),$(wildcard *.c *.h *.y *.l))

buildinfo: build.h

build.h: $(BUILD_INPUTS)
	./genversion

pdcmain.o pdctests.o pdcext.o: build.h
$(TARGETS): | ../bin

../bin:
	mkdir -p $@

# Generate dependencies during compilation. Reading makefiles must never
# generate a build number (including for make -n or make clean).
%.o: %.c pdcpars.tab.h
	$(CC) $(COPTS) -MMD -MP -o $@ $<

tests: test_vm test_version
	$(TARG3) ../samples/tests

PROMPT_IO_TESTS=end1.lst stop1.lst stop2.lst 'eof()1.lst' random1.lst selin1.lst \
		selout1.lst sysinout.lst write1.lst

test_clist: $(TARG1D)
	sh test_clist.sh $(TARG1D)

test_runtime: $(TARG1D) $(TARG2D) $(TARG2)
	python3 test_runtime.py

test_save: $(TARG1D) $(TARG2D)
	python3 -B test_save.py

test_version: $(TARGETS)
	python3 test_version.py $(TARGETS)

test_vm: test_build test_clist test_runtime test_save
	$(TARG3) ../samples/tests --diff $(PROMPT_IO_TESTS) recurse.lst run1.lst \
		ref1.lst ref2.lst name1.lst logop1.lst externa6.lst readslice.lst \
		targets.lst subbounds.lst foritem.lst ioindex.lst loopstate.lst boundaries.lst values.lst specialize.lst
	$(TARG3) ../samples/tests --diff --crun-first $(PROMPT_IO_TESTS)
	$(TARG3) ../samples/tests --vm-only ../samples/tests/*.lst
	$(TARG3) ../samples/vm --vm-only deepcalls.lst frames.lst scopes.lst loops.lst \
		transfers.lst end.lst chain.lst \
		arguments.lst binderrors.lst delayed.lst deepnames.lst handles.lst signatures.lst bindstop.lst \
		modules.lst dataexpr.lst segments.lst ioorder.lst targetstop.lst
	$(TARG3) ../samples/vm --vm-only --reuse modules.lst scopes.lst dataexpr.lst
	$(TARG3) ../samples/tests --vm-only --reuse recurse.lst externa4.lst values.lst specialize.lst
	$(TARG3) ../samples/vm --vm-only --check-retained targettrap.lst
	$(TARG3) ../samples/vm --vm-only --escape suspend.lst poll.lst
	$(TARG3) ../samples/tests --vm-only --escape specialize.lst
	$(TARG3) ../samples/bench --vm-only ../samples/bench/*.lst

test_build: $(TARG3)

# Compile directly from source so sanitizer, profile and timing builds never
# share object files. Only the profile binary collects VM counters.
BENCH_SRC=$(TEST_COMMON:.o=.c) $(BYTECODE_SRC) $(DSYS:.o=.c)
BENCH_FLAGS=$(filter -DOS_% -I%,$(COPTS)) -O3 -DBC_BENCHMARK
BENCH_ITERATIONS=5

$(BENCH) $(PROFILER): $(BENCH_SRC) $(wildcard *.h) pdcpars.tab.h build.h Makefile
	$(CC) $(BENCH_FLAGS) $(if $(filter $(PROFILER),$@),-DBC_PROFILE) -o $@ $(BENCH_SRC) -lm

.PHONY: bench bench_run profile_vm
bench_run: $(BENCH)
	$(BENCH) ../samples/tests --bench-run $(BENCH_ITERATIONS) recurse.lst loopstate.lst values.lst

bench: $(BENCH)
	$(BENCH) ../samples/bench --bench $(BENCH_ITERATIONS)
	$(BENCH) ../samples/tests --bench-bigstr $(BENCH_ITERATIONS)

profile_vm: $(PROFILER)
	$(PROFILER) ../samples/bench --bench 1
	$(PROFILER) ../samples/tests --bench-bigstr 1

.depend:
	makedepend -f .depend *.c *.y *.l

$(TARG1): $(OBJ1) $(OS)
	$(CC) $(PROFILE) -o $(TARG1) $(OBJ1) $(OS) $(LDOPTS)

$(TARG1D): $(OBJ1) $(DSYS)
	$(CC) $(PROFILE) -o $(TARG1D) $(OBJ1) $(DSYS) $(LDOPTS)


$(TARG2): $(OBJ2) $(OS)
	$(CC) $(PROFILE) -o $(TARG2) $(OBJ2) $(OS) $(LDOPTS)

$(TARG2D): $(OBJ2) $(DSYS)
	$(CC) $(PROFILE) -o $(TARG2D) $(OBJ2) $(DSYS) $(LDOPTS)

# An allocation can be released by another bytecode component. Instrument
# all of them together, only for the native test executable.
$(BYTECODE_TEST_OBJ): %_test.o: %.c pdctestmem.h pdcpars.tab.h
	$(CC) $(COPTS) -MMD -MP -DTEST_VM_ALLOCATIONS -include pdctestmem.h -o $@ $<

$(TARG3): $(OBJ3) $(DSYS)
	$(CC) $(PROFILE) -o $(TARG3) $(OBJ3) $(DSYS) $(LDOPTS)


# A single bison invocation produces both files under parallel make.
%.tab.c %.tab.h: %.y
	bison -vd $<

lex.yy.c: pdclex.l
	flex pdclex.l

# Run this target before compiling the DOS binary in a dosbox.
dosprep: pdcpars.tab.c lex.yy.c build.h
	cp pdcpars.tab.c pdcpars.c
	cp pdcpars.tab.h pdcpars.h
	cp lex.yy.c pdclex.c

almostclean:
	-$(RM) build.h
	-$(RM) obj-win32/*.o obj-win32/*.d obj-win64/*.o obj-win64/*.d
	-$(RM) *.o *.obj *.map *.OBJ *~ *.d
	-$(RM) lex.yy.c pdcpars.tab.* pdcpars.output
	-$(RM) pdcpars.c pdclex.c pdcpars.h
		
clean: almostclean
	-$(RM) $(TARGETS)
	-$(RM) $(foreach dir,win32 win64,../bin/$(dir)/opencomal.exe ../bin/$(dir)/opencomalrun.exe)
	-$(RM) ../bin/*.exe ../bin/*.EXE ../bin/*.wasm ../bin/*.data

-include $(wildcard *.d obj-win32/*.d obj-win64/*.d)

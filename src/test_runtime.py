#!/usr/bin/env python3
"""Exercise the actual command loop, standalone launcher and public OCB1 loader."""

import errno
import os
from pathlib import Path
import re
import select
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
CLI = ROOT / "bin/opencomal_defsys"
RUN = ROOT / "bin/opencomalrun_defsys"


def invoke(exe, *args, commands="", status=0):
    result = subprocess.run([exe, *args], input=commands, text=True,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            timeout=15)
    if result.returncode != status or "Sanitizer" in result.stdout:
        raise AssertionError((args, result.returncode, result.stdout[-600:]))
    return result.stdout


def prompt(commands, *args):
    return invoke(CLI, *args, commands=commands + "\nquit\ny\n")


def compile_program(name, source):
    Path("input.lst").write_text(source)
    output = prompt(f'enter "input.lst"\nsave "{name}.sq"\ncompile\ncsave "{name}.ocb"')
    assert "Error " not in output, output
    return bytearray(Path(name + ".ocb").read_bytes())


def section(image, kind):
    for pos in range(48, 48 + 9 * 32, 32):
        if struct.unpack_from("<I", image, pos)[0] == kind:
            return struct.unpack_from("<Q", image, pos + 8)[0]
    raise AssertionError(kind)


def instruction(image, opcode):
    code = section(image, 6)
    count = struct.unpack_from("<I", image, code)[0]
    return next(pos for pos in range(code + 4, code + 4 + 16 * count, 16)
                if image[pos] == opcode)


def malformed(fact, traps, data, loops, trace):
    yield "truncated header", fact[:24]
    yield "truncated payload", fact[:-1]
    yield "trailing garbage", fact + b"!"
    code = section(fact, 6) + 4
    ret = (instruction(fact, 0x82) - code) // 16
    # A single altered record per case. Keep all other sections valid.
    for label, image, offset, fmt, value in [
        ("magic", fact, 0, "B", 0),
        ("old version", fact, 6, "H", 6),
        ("entry", fact, 28, "I", 1),
        ("section count", fact, 16, "I", 0xffffffff),
        ("duplicate section", fact, 80, "I", 1),
        ("overlap", fact, 88, "Q", 336),
        ("string length", fact, section(fact, 1) + 4, "I", 0xffffffff),
        ("identifier", fact, section(fact, 2) + 4, "I", 0xffffffff),
        ("constant", fact, section(fact, 3) + 4, "B", 0),
        ("parameter mode", fact, section(fact, 4) + 8, "H", 99),
        ("routine parent", fact, section(fact, 5) + 56, "I", 1),
        ("instruction count", fact, section(fact, 6), "I", 0xffffffff),
        ("data range", data, section(data, 7) + 8, "I", 0),
        ("line map", fact, section(fact, 9) + 4, "I", 2),
        ("source index", fact, section(fact, 10) + 4, "I", 0xffffffff),
        ("opcode", fact, instruction(fact, 0x80), "B", 255),
        ("arity", fact, instruction(fact, 0x80) + 1, "B", 3),
        ("TRACE arity", trace, instruction(trace, 0x60) + 1, "B", 0),
        ("TRACE mode", trace, instruction(trace, 0x60) + 4, "I", 2),
        ("flags", fact, instruction(fact, 0x80) + 2, "H", 1),
        ("constant index", fact, instruction(fact, 0x10) + 4, "I", 999),
        ("wrong routine", fact, instruction(fact, 0x8c) + 8, "I", 1),
        ("argument end", fact, instruction(fact, 0x8d) + 4, "I", 0),
        ("missing call", fact, instruction(fact, 0x80), "B", 0),
        ("cross-routine branch", fact, instruction(fact, 0x05) + 4, "I", 1),
        ("incompatible stack join", fact, instruction(fact, 0x05) + 4, "I", ret),
        ("wrong scope ID", loops, instruction(loops, 0x52) + 12, "I", 999),
        ("stack underflow", fact, instruction(fact, 0x82), "B", 0x32),
        ("wrong result depth", fact, instruction(fact, 0x82), "B", 0x81),
        ("FOR slot", loops, instruction(loops, 0x98) + 8, "I", 999),
        ("loop back edge", loops, instruction(loops, 0x99) + 4, "I", 0),
        ("trap arm", traps, instruction(traps, 0x76) + 12, "I", 0),
        ("handler range", traps, instruction(traps, 0x76) + 4, "I", 1),
        ("trap nesting", traps, instruction(traps, 0x77), "B", 0x79),
        ("retry", traps, instruction(traps, 0x7a) + 4, "I", 0),
    ]:
        copy = image.copy()
        struct.pack_into("<" + fmt, copy, offset, value)
        yield label, copy


def launch_modes(name, commands=""):
    for args in [("--recursive", name + ".sq"), (name + ".sq",), (name + ".ocb",)]:
        yield invoke(RUN, *args, commands=commands)


def test_numbers():
    # Derive the native long limits independently of either evaluator.
    limit = 1 << (8 * struct.calcsize("l") - 1)
    high = limit - 1
    low = -limit
    cases = [
        (f"{high}", high), (f"{high}+1", float(limit)),
        (f"{limit}", float(limit)), (f'VAL("{limit}")', float(limit)),
        (f"-{high}-1", low), ("-lo#", float(limit)),
        ("lo#-1", float(low - 1)), ("lo#-lo#", 0), ("-1-lo#", high),
        ("lo#*(-1)", float(limit)), ("lo#/(-1)", float(limit)),
        ("lo# DIV (-1)", float(limit)), ("lo# MOD (-1)", 0),
        (f"{high}<{limit}.0", 1), (f"{limit}.0>{high}", 1),
        (f"lo#={low}.0", 1), (f'VAL("{low}")', low),
        ("4294967296*4294967296", float(1 << 64)),
        ("LN(-1)=0", 0), ("LN(-1)<>0", 1), ("0<LN(-1)", 0),
        (f"EXP(1000)>{high}", 1),
    ]
    if limit > 2**53:
        cases.extend([
            ("9007199254740992=9007199254740993", 0),
            ("9007199254740992<9007199254740993", 1),
            ("9007199254740993>9007199254740992.0", 1),
            ("-9007199254740992.0>-9007199254740993", 1),
            ("9007199254740993<>9007199254740992", 1),
            ("9007199254740992>=9007199254740993", 0),
            ("-9007199254740992<=-9007199254740993", 0),
        ])
    lines = []
    expected = []

    def emit(statement):
        number = 10 * (len(lines) + 1)
        lines.append(f"{number} {statement}")
        return number

    emit(f"lo#:=-{high}-1")
    for expr, value in cases:
        emit(f"PRINT {expr}")
        expected.append(format(value, "g") if isinstance(value, float) else str(value))

    # A large lower bound can be valid even in the last dimension.
    emit(f"DIM item#(2,{high-1}:{high})")
    emit(f"item#(2,{high}):=42")
    emit(f"PRINT item#(2,{high})")
    expected.append("42")

    # The error and source line also prove the failing operation was reached.
    for statement, error in [
        (f"n#:={limit}.0", 6), ("n#:=-lo#", 6),
        ("n#:=LN(-1)", 6), ("n#:=EXP(1000)", 6),
        (f"FOR i#:={high} TO {high} DO NULL", 6),
        ("FOR i#:=lo# DOWNTO lo# DO NULL", 6),
        (f"DIM a#(lo#:{high})", 34), (f"DIM b#(2,{high})", 34),
        (f'PRINT LEN("ab"*{high})', 34), (f"PRINT LEN(SPC$({high}))", 34),
    ]:
        emit("TRAP")
        line = emit(statement)
        emit("HANDLER")
        emit('PRINT ERR," ",ERRLINE')
        emit("ENDTRAP")
        expected.append(f"{error} {line}")
    compile_program("numbers", "\n".join(lines) + "\n")
    for output in launch_modes("numbers"):
        assert output.splitlines()[-len(expected):] == expected, (output, expected)


def test_random_order():
    # Each headless launcher starts with the same random stream. Compare
    # positions in that stream without relying on a particular C library.
    compile_program("draws", "10 PRINT RND\n20 PRINT RND\n30 PRINT RND\n")
    compile_program("bounds", """10 TRAP
20   PRINT RND(1/0)
30 HANDLER
40   PRINT ERR
50 ENDTRAP
60 n:=RND(bound#)
70 PRINT RND
80 FUNC bound#
90   PRINT RND
100   RETURN 0
110 ENDFUNC
""")
    for draws, output in zip(launch_modes("draws"), launch_modes("bounds")):
        first, _, third = draws.splitlines()[-3:]
        assert output.splitlines()[-3:] == ["10", first, third], (draws, output)


def test_keys():
    # The terminal driver and the headless driver each own the key buffer
    # until it is converted to a COMAL string. Leave the input queue empty.
    compile_program("keys", '10 PRINT "poll:",LEN(KEY$),LEN(INKEY$(0))\n20 PRINT "done"\n')
    for output in launch_modes("keys"):
        assert "poll:00\ndone" in output, output

    terminal = ROOT / "bin/opencomalrun"
    for args in [("--recursive", "keys.sq"), ("keys.sq",), ("keys.ocb",)]:
        # Linux requires a tty for both streams. macOS curses waits for
        # output to drain, so read concurrently with the launcher.
        master, slave = os.openpty()
        screen = bytearray()
        with os.fdopen(master, "rb", buffering=0) as tty, os.fdopen(slave, "rb+", buffering=0) as child:
            with subprocess.Popen([terminal, *args], stdin=child, stdout=child, stderr=child,
                                  env={**os.environ, "TERM": "xterm"}) as proc:
                child.close()
                try:
                    while select.select([tty], [], [], 10)[0]:
                        try:
                            chunk = tty.read(4096)
                        except OSError as error:
                            if error.errno == errno.EIO:  # Linux pty hangup
                                break
                            raise
                        if not chunk:
                            break
                        screen.extend(chunk)
                    proc.wait(timeout=1)
                finally:
                    if proc.poll() is None:
                        proc.kill()
        assert proc.returncode == 0 and b"Sanitizer" not in screen, (args, screen)
        assert b"poll:00" in screen and b"done" in screen, (args, screen)


def test_version():
    # Compiled images report the running executable's identity.
    banner = invoke(CLI, "--version").strip()
    version = (ROOT / "src/VERSION").read_text().strip()
    match = re.fullmatch(r"OpenComal (\S+) \(build ([1-9]\d*), [^)]+\)", banner)
    assert match and match[1] == version, banner
    build = match[2]
    numeric = re.match(r"\d+\.\d+", version)[0]
    compile_program("version", f"""10 PRINT SYS$(version)," ",SYS(build)," ",SYS$(build)
20 SYS assert, SYS(version)={numeric}
""")
    info = banner.split(" ", 1)[1]
    header = ("OpenComal -- A free Comal implementation\n"
              f"             Version {info}\n"
              "             (c) Copyright ")
    assert header in prompt(""), header
    for output in launch_modes("version"):
        assert header in output and f"\n{version} {build} {build}\n" in output, output


def test_specializations():
    # The same RESOLVE must notice a new array after returning from the prompt.
    compile_program("binding", """10 FOR j#:=1 TO 2 DO
20   PRINT "pick=",pick#(2)
30   IF j#=1 THEN STOP
40 ENDFOR j#
50 FUNC pick#(n#) CLOSED
60   RETURN n#+1
70 ENDFUNC
""")
    for run in ['load "binding.sq"\nrun', 'cload "binding.ocb"\ncrun']:
        output = prompt(run + '\ndim pick#(2)\npick#(2):=41\ncon')
        assert "Error " not in output and "pick=3\n" in output and "pick=41\n" in output, output

    # TRACE must still observe both original PCs of every specialized pair.
    compile_program("pairs", """10 TRACE on
20 x#:=0
30 x#:+1
40 n#:=ORD("A")
50 TRACE off
60 PRINT x#*100+n#
""")
    for ext in [".sq", ".ocb"]:
        output = invoke(RUN, "pairs" + ext)
        trace = re.findall(r"BC\s+(\d+):\s+(\w+)", output)
        pcs = [int(pc) for pc, op in trace]
        assert pcs and pcs == list(range(pcs[0], pcs[0] + len(pcs))), output
        ops = " ".join(op for pc, op in trace)
        assert "PUSH_CONST ADD TARGET STORE" in ops, output
        assert "PUSH_CONST UNARY_FUNC TARGET STORE" in ops, output
        assert output.rstrip().endswith("\n165"), output


def test_program_reuse():
    original = compile_program("original", '10 PRINT "original"\n')
    replacement = compile_program("replacement", '10 PRINT "replacement"\n')

    # A loaded image takes precedence for CRUN. RUN still selects source.
    output = prompt("""load "original.sq"
run
run
csave "fromrun.ocb"
cload "replacement.ocb"
crun
csave "fromload.ocb"
run
crun
run "replacement.sq"
run
crun""")
    assert "Error " not in output and "Compiled " not in output, output
    assert output.count("original\n") == 4 and output.count("replacement\n") == 4, output
    assert Path("fromrun.ocb").read_bytes() == original
    assert Path("fromload.ocb").read_bytes() == replacement

    # CRUN with a filename installs the image, retaining the editable source.
    Path("other image.bin").write_bytes(replacement)
    output = prompt("""load "original.sq"
compile
crun "other image.bin"
crun
csave "after-crun.ocb"
run""")
    assert "Error " not in output and output.count("replacement\n") == 2, output
    assert output.count("original\n") == 1, output
    assert Path("after-crun.ocb").read_bytes() == replacement

    # A failed load must neither execute nor discard the installed image.
    output = prompt('cload "original.ocb"\ncrun "missing.ocb"\ncrun ""\ncrun')
    assert "File open error" in output and "Missing file name" in output, output
    assert output.count("Error ") == 2 and output.count("original\n") == 1, output

    # Each edit invalidates executable code, including its diagnostic lines.
    output = prompt("""load "original.sq"
run
10 PRINT "edited"
crun
run
20 PRINT "extra"
crun
run
del 20
crun
run
renumber 100,10
crun
run
csave "renumbered.ocb"
new
crun""")
    assert output.count("No bytecode in memory") == output.count("Error ") == 5, output
    assert output.count("edited\n") == 4 and output.count("extra\n") == 1, output
    image = Path("renumbered.ocb").read_bytes()
    assert struct.unpack_from("<I", image, instruction(image, 1) + 4)[0] == 100

    # Switching environments cancels suspended execution but preserves
    # each editor's own program. A new environment starts empty.
    output = prompt("""load "pause.sq"
run
env another
crun
cload "replacement.ocb"
run
env nirvana
con
crun
con
env another
crun""")
    assert output.count("No bytecode in memory") == 1, output
    assert output.count("CONtinuation not possible") == 1, output
    assert output.count("resumed\n") == 1 and output.count("replacement\n") == 2, output
    assert output.count("Error ") == 2, output

    for action, expected in [('20 PRINT "edited"', "edited"), ('cload "replacement.ocb"', "replacement")]:
        output = prompt(f'load "pause.sq"\nrun\n{action}\ncon\n' +
                        ('run\ncon' if expected == "edited" else 'crun'))
        assert output.count("CONtinuation not possible") == output.count("Error ") == 1, output
        assert expected + "\n" in output and "resumed" not in output, output

    # A running program can invalidate itself. Its diagnostic text and
    # remaining instructions must survive until the VM finishes.
    output = prompt('10 // remove\n20 SYS obfuscate\n30 PRINT "finished"\nrun\ncrun\nrun')
    assert output.count("No bytecode in memory") == output.count("Error ") == 1, output
    assert output.count("finished\n") == 2, output

    # Saving and listing a paused program must leave CON intact.
    output = prompt('cload "pause.ocb"\nrun\nclist\ncsave "paused.ocb"\ncon')
    assert "Error " not in output and "resumed\n" in output, output
    assert Path("paused.ocb").read_bytes() == Path("pause.ocb").read_bytes()
    print("RUN reuse, edits, replacement, environments and suspension passed")


def test_examples():
    samples = ROOT / "samples"
    sources = sorted((samples / "examples").glob("*.lst")) + [samples / "game_consoles.lst"]
    for source in sources:
        name = source.stem
        image = compile_program(name, source.read_text())
        output = prompt(f'cload "{name}.ocb"\ncsave "roundtrip.ocb"')
        assert "Error " not in output and Path("roundtrip.ocb").read_bytes() == image, (name, output)

    for output in launch_modes("trace1"):
        assert "\nHello World\n" in output and output.rstrip().endswith("Goodbye"), output
    for output in launch_modes("prime", "97\n"):
        assert output.rstrip().endswith("97 is a prime number!"), output
    for output in launch_modes("verbaal"):
        assert "\n112  honderdtwaalf\n1009  duizend, negen\n" in output, output

    # The original SLPL image was checked above. The headless system has
    # no screen to clear, so replace only PAGE in the execution fixture.
    source = (samples / "examples/slpl.lst").read_text()
    assert source.count("7180   PAGE") == 1
    compile_program("lisp", source.replace("7180   PAGE", "7180   NULL"))
    for output in launch_modes("lisp", "(+ 1 2)\n(APPEND '(A B) '(C))\n(QUIT)\n"):
        values = [line.split("Value is : ", 1)[1].strip()
                  for line in output.splitlines() if "Value is : " in line]
        assert values == ["3", "( A B C )", "Bye-Bye"], output
    print(f"{len(sources)} example images passed, including SLPL")


def test():
    fact = compile_program("fact", (ROOT / "samples/tests/recurse.lst").read_text())
    traps = compile_program("trap", (ROOT / "samples/vm/transfers.lst").read_text())
    data = compile_program("data", (ROOT / "samples/vm/dataexpr.lst").read_text())
    loops = compile_program("loop", (ROOT / "samples/tests/loopstate.lst").read_text())
    compile_program("fail", "10 PRINT 1/0\n")
    compile_program("deep", (ROOT / "samples/vm/deepcalls.lst").read_text())
    trace = compile_program("trace", "10 TRACE on\n20 PRINT 42\n30 TRACE off\n")
    compile_program("pause", '10 STOP\n20 PRINT "resumed"\n')

    for args in [("deep.sq",), ("deep.ocb",)]:
        assert invoke(RUN, *args).strip().endswith("Ok")
    for args in [(), ("--vm",), ("--recursive",)]:
        for output in [invoke(RUN, *args, "trace.sq"), prompt('load "trace.sq"\nrun', *args)]:
            assert ("PUSH_CONST op=0x10" in output) == (args != ("--recursive",)), output
            assert "\n42\n" in output, output
    for output in [invoke(RUN, "trace.ocb"), prompt('cload "trace.ocb"\ncrun')]:
        assert "PUSH_CONST op=0x10" in output and "\n42\n" in output, output
        assert "TRACE      op=0x60 arity=1" in output and "Error " not in output, output
    # Older 1.7 images could successfully load a zero-operand TRACE OFF.
    old = compile_program("off", "10 TRACE off\n20 PRINT 42\n")
    old[instruction(old, 0x60) + 1] = 0
    Path("old.ocb").write_bytes(old)
    assert invoke(RUN, "old.ocb").rstrip().endswith("\n42")
    output = prompt('cload "old.ocb"\ncsave "old-copy.ocb"')
    assert "Error " not in output and Path("old-copy.ocb").read_bytes() == old, output
    for args in [("fact.sq",), ("fact.ocb",), ("--vm", "fact.sq"), ("--recursive", "fact.sq"),
                 ("--bytecode", "fact.ocb")]:
        assert invoke(RUN, *args).rstrip().endswith("\n130\n7"), args
    for args in [("fail.sq",), ("fail.ocb",), ("--vm", "fail.sq"), ("--recursive", "fail.sq"),
                 ("--bytecode", "fail.ocb")]:
        output = invoke(RUN, *args, status=1)
        assert "10 PRINT 1/0" in output and 'Error 10: "Divide by Zero (0)" at line 10' in output
    output = prompt('load "pause.sq"\nrun\ncon')
    assert "(halted)$ " in output and "resumed" in output, output
    for mode in ["--vm", "--recursive"]:
        output = prompt('load "fact.sq"\nrun', mode)
        assert "130\n7\n" in output and "Compiled " not in output, output
    output = prompt('cload "fact.ocb"\nclist\ncrun\ncsave "copy.ocb"')
    assert "FUNC fact#(n#)" in output and "130\n7\n" in output
    assert Path("copy.ocb").read_bytes() == fact

    for count, (label, image) in enumerate(malformed(fact, traps, data, loops, trace), 1):
        Path("bad.ocb").write_bytes(image)
        output = prompt('cload "fact.ocb"\ncload "bad.ocb"\ncsave "kept.ocb"')
        assert output.count("Error 52:") == 1, (label, output)
        assert Path("kept.ocb").read_bytes() == fact, label
    assert "Error 52:" in invoke(RUN, "--bytecode", "bad.ocb", status=1)
    for commands in ['cload "pause.ocb"\ncrun\ncload "bad.ocb"', 'crun "pause.ocb"\ncrun "bad.ocb"']:
        output = prompt(commands + "\ncon")
        assert "Error 52:" in output and output.count("resumed\n") == 1, output
    print(f"Runtime, CLOAD and {count} malformed images passed")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as work:
        os.chdir(work)
        os.environ["HOME"] = work
        test()
        test_program_reuse()
        test_version()
        test_specializations()
        test_numbers()
        test_random_order()
        test_keys()
        test_examples()

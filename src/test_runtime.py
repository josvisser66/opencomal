#!/usr/bin/env python3
"""Exercise the actual command loop, standalone launcher and public OCB1 loader."""

import os
from pathlib import Path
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


def malformed(fact, traps, data, loops):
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


def test():
    fact = compile_program("fact", (ROOT / "samples/tests/recurse.lst").read_text())
    traps = compile_program("trap", (ROOT / "samples/vm/transfers.lst").read_text())
    data = compile_program("data", (ROOT / "samples/vm/dataexpr.lst").read_text())
    loops = compile_program("loop", (ROOT / "samples/tests/loopstate.lst").read_text())
    compile_program("fail", "10 PRINT 1/0\n")
    compile_program("deep", (ROOT / "samples/vm/deepcalls.lst").read_text())
    compile_program("trace", "10 TRACE on\n20 PRINT 42\n30 TRACE off\n")
    compile_program("pause", '10 STOP\n20 PRINT "resumed"\n')

    for args in [("deep.sq",), ("deep.ocb",)]:
        assert invoke(RUN, *args).strip().endswith("Ok")
    for args in [(), ("--vm",), ("--recursive",)]:
        for output in [invoke(RUN, *args, "trace.sq"), prompt('load "trace.sq"\nrun', *args)]:
            assert ("PUSH_CONST op=0x10" in output) == (args != ("--recursive",)), output
            assert "\n42\n" in output, output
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

    for count, (label, image) in enumerate(malformed(fact, traps, data, loops), 1):
        Path("bad.ocb").write_bytes(image)
        output = prompt('cload "fact.ocb"\ncload "bad.ocb"\ncsave "kept.ocb"')
        assert output.count("Error 52:") == 1, (label, output)
        assert Path("kept.ocb").read_bytes() == fact, label
    assert "Error 52:" in invoke(RUN, "--bytecode", "bad.ocb", status=1)
    output = prompt('cload "pause.ocb"\ncrun\ncload "bad.ocb"\ncon')
    assert "Error 52:" in output and "resumed" in output, output
    print(f"Runtime, CLOAD and {count} malformed images passed")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as work:
        os.chdir(work)
        os.environ["HOME"] = work
        test()

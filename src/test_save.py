#!/usr/bin/env python3
"""Check the public SAVE, LOAD and launcher paths in a fresh directory."""

import os
from pathlib import Path
import re
import resource
import signal
import struct
import subprocess
import sys
import tempfile
import zlib

from test_runtime import CLI, ROOT, RUN, invoke, prompt


# Independent wire fixture for 10 PRINT 42, including the little-endian CRC.
PRINT42 = bytes.fromhex("4f435331 00 00 01 0a 08 50 00 01 0c 04 54 00 00 55ff892e")


def legacy_print42():
    """SqAsH used native int/long, OS codes and the local parser token table."""
    system = {"darwin": (6, b"MacOS"), "linux": (1, b"Linux")}[sys.platform]
    header = (ROOT / "src/pdcpars.tab.h").read_text()
    token = int(re.search(r"\bprintSYM\s*(?:=\s*)?(\d+)", header).group(1))

    def control(s):
        return b"\x10" + struct.pack("i", len(s)) + s + b"\0"

    copyright = control(b"OpenComal (c) Copyright 1992-2026 Jos Visser")
    return (b"SqAsH" + bytes([system[0]]) + control(system[1]) + struct.pack("i", 0x1256)
            + copyright + b"\x02" + struct.pack("i", token) + b"\x12" + struct.pack("l", 10)
            + b"\x05\x08" + struct.pack("i", 12) + b"\x08" + struct.pack("i", 4)
            + struct.pack("l", 42) + struct.pack("ii", 0, 0) + copyright)


def check_saves():
    out = prompt('10 PRINT 42\nsave "no extension"\nload\nsave')
    assert "Error " not in out and Path("no extension").read_bytes() == PRINT42, out
    Path("old.sq").write_bytes(legacy_print42())
    out = prompt('load "old.sq"\nsave "upgraded.cml"\nload\nrun')
    assert "SqAsH" in out and "42\n" in out and Path("upgraded.cml").read_bytes() == PRINT42, out
    assert Path("old.sq").read_bytes() == legacy_print42()
    Path("older.sq").write_bytes(legacy_print42().replace(b"1992-2026", b"1992-2024"))
    for path in ("old.sq", "older.sq", "no extension", "upgraded.cml"):
        for args in [(path,), ("--recursive", path)]:
            assert invoke(RUN, *args).endswith("\n42\n")

    out = prompt('load "no extension"\ncompile\ncsave "compiled"\nsave "editable.ocb"')
    assert "Error " not in out, out
    for path in ("compiled", "editable.ocb"):
        assert invoke(RUN, path).endswith("\n42\n")

    out = prompt('load "older.sq"\nsave')
    assert "SqAsH" in out and Path("older.sq").read_bytes() == PRINT42, out

    # Exercise multi-byte lengths for both the line and the string.
    value = "a" * 209 + '"Beta"'
    source = '10 PRINT "' + value.replace('"', '""') + '"'
    out = prompt(source + '\nsave "wide"\nload\nlist "wide.lst"\nrun')
    assert source in Path("wide.lst").read_text() and value + "\n" in out, out

    # SAVE must work midway through editing, before the program can compile.
    out = prompt("""0 //
10 // A comment
20 IF 1 THEN
30 PRINT 1.2300e+02
40 PRINT "abcd"(: -2:) // shared index
save "draft"
load "draft"
list "draft.lst"
save "unchanged"
50 ENDIF
save
load
run""")
    text = Path("draft.lst").read_text()
    assert '0 //' in text and '10 // A comment' in text and '1.2300e+02' in text, text
    assert 'PRINT "abcd"(: -2:)  // shared index' in text, text
    assert "Error " not in out and "123\nc\n" in out, out
    assert Path("draft").read_bytes() != Path("unchanged").read_bytes()

    src = '10 // remove me\n20 secret#:=7\n30 secret$:="answer"\n40 PRINT secret$,secret#'
    for name in ["ob1", "ob2"]:
        out = prompt(f'{src}\nsave "plain"\nsys obfuscate\nsave "{name}"')
        assert "Saving with obfuscation" in out, out
    data = Path("ob1").read_bytes()
    assert data == Path("ob2").read_bytes() and b"secret" not in data and b"remove me" not in data
    assert invoke(RUN, "ob1").endswith("answer7\n")


def with_crc(data):
    return data + struct.pack("<I", zlib.crc32(data))


def invalid_saves():
    yield "bad signature", b"oops"
    yield "unknown version", b"OCS2" + PRINT42[4:]
    yield "truncated legacy file", legacy_print42()[:-1]
    yield "legacy OS", b"SqAsH\xff" + legacy_print42()[6:]
    yield "legacy control mismatch", legacy_print42().replace(b"1992-2026", b"1992-2024", 1)
    yield "legacy trailing data", legacy_print42() + b"!"
    yield "checksum", PRINT42[:-1] + bytes([PRINT42[-1] ^ 1])
    for size in range(len(PRINT42)):
        yield f"truncated at {size}", PRINT42[:size]
    # Repair the CRC so each of these reaches the structural checks.
    for label, pos, byte in [
        ("unsupported flags", 4, 1), ("name count", 5, 1), ("line count", 6, 2),
        ("short record", 8, 7), ("long record", 8, 9), ("statement", 9, 254),
        ("modifier", 10, 2), ("unknown expression", 12, 32),
        ("missing expression", 13, 0), ("separator", 16, 40),
    ]:
        b = bytearray(PRINT42[:-4])
        b[pos] = byte
        yield label, with_crc(b)
    header, line = PRINT42[:5], PRINT42[7:-4]
    for label, body in [
        ("unused name", b"\1\1x\1" + line),
        ("duplicate name", b"\2\1x\1x\1" + line),
        ("bad name", b"\1\1#\1" + line),
        ("missing identifier", b"\0\1\1\2\x38\1"),
        ("noncanonical count", b"\x80\0\1" + line),
        ("overflow", b"\0\1" + b"\xff" * 10 + line),
        ("duplicate line", b"\0\2" + line + b"\0" + line[1:]),
        ("trailing bytes", b"\0\1" + line + b"x"),
    ]:
        yield label, with_crc(header + body)


def check_failures():
    Path("good").write_bytes(PRINT42)
    for count, (name, data) in enumerate(invalid_saves(), 1):
        Path("bad").write_bytes(data)
        out = prompt('load "good"\ncompile\nload "bad"\ncrun\nsave "kept"')
        assert out.count("Error 38:") == 1 and "42\n" in out, (name, out)
        assert Path("kept").read_bytes() == PRINT42, name
    out = prompt('10 STOP "pause"\n20 PRINT "continued"\nsave "s"\nrun\nload "bad"\ncon')
    assert 'Error 38:' in out and 'continued\n' in out, out
    out = prompt('load "good"\n20 PRINT 7\nload "missing"\nsave "missing/new"\nquit\ny')
    assert out.count("Error 22:") == 2 and "unsaved changes" in out, out
    out = prompt('load "good"\n20 PRINT 7\nload "bad"\nsave "missing/new"\nsave\nload\nrun')
    assert "42\n7\n" in out and Path("bad").read_bytes() == data, out

    # Force a real partial write in a child. The old destination must survive.
    def limit_output():
        signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
        resource.setrlimit(resource.RLIMIT_FSIZE, (8, 8))

    before = set(Path(".").iterdir())
    result = subprocess.run([CLI], input='10 PRINT 3\nsave "good"\nquit\ny\n', text=True,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            preexec_fn=limit_output, timeout=15)
    assert result.returncode == 0 and "Error 38:" in result.stdout, result.stdout
    assert set(Path(".").iterdir()) == before and invoke(RUN, "good").endswith("42\n7\n")
    print(f"OCS1, SqAsH migration, failed writes and {count} malformed saves passed")


def check_samples():
    paths = sorted([*ROOT.glob("samples/**/*.lst"), *ROOT.glob("samples/**/*.prl")])
    for p in paths:
        Path("input.lst").write_bytes(p.read_bytes())
        out = prompt('enter "input.lst"\nsave "first"\nload "first"\nsave "second"')
        data = Path("first").read_bytes()
        assert "Error " not in out and "Syntax error" not in out, (p, out)
        assert data.startswith(b"OCS1\0") and data == Path("second").read_bytes(), p
        assert with_crc(data[:-4]) == data, p
        if p.name == "slpl.lst":
            assert len(data) < 16000 and b"Written in COMAL by" in data, len(data)
    print(f"{len(paths)} editable programs and libraries round-tripped")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as work:
        os.chdir(work)
        os.environ["HOME"] = work
        check_saves()
        check_failures()
        check_samples()

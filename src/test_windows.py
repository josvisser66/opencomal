"""Check both Windows ports. Run directly on Windows or set WINE on Unix."""

import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
WINE = os.environ.get("WINE")
ARCHES = {"win64": (0x8664, 0x20B), "win32": (0x14C, 0x10B)}


def check_executable(path, arch, banner):
    data = path.read_bytes()
    pe = struct.unpack_from("<I", data, 60)[0]
    assert data[:2] == b"MZ" and data[pe:pe + 4] == b"PE\0\0", path
    machine = struct.unpack_from("<H", data, pe + 4)[0]
    magic = struct.unpack_from("<H", data, pe + 24)[0]
    assert (machine, magic) == ARCHES[arch], path
    assert struct.unpack_from("<H", data, pe + 24 + 68)[0] == 3, path  # console
    assert banner.encode() + b"\0" in data, (path, banner)
    # A dynamically linked MinGW runtime would need additional DLLs.
    assert not re.search(rb"(libgcc_s[^ ]{0,40}|libwinpthread-1|libstdc\+\+-6)\.dll\0",
                         data, re.I), path


def exercise(work, arch, editor, launcher, banner):
    def run(exe, *args, script="", status=0):
        cmd = ([WINE] if WINE else []) + [str(exe), *args]
        result = subprocess.run(cmd, input=script, cwd=work, text=True,
                                env={**os.environ, "USERPROFILE": str(work)},
                                capture_output=True, timeout=120)
        assert result.returncode == status, result
        if not status:
            assert not re.search(r"Error \d+:", result.stdout), result
        return result.stdout

    for exe in editor, launcher:
        assert run(exe, "--version").strip() == banner
    source, image = arch + ".cml", arch + ".ocb"
    output = run(editor, script=f'''enter "recurse.lst"
save "{source}"
save
compile
csave "{image}"
load
run
crun "{image}"
quit
''')
    assert output.count("130\n7\n") == 2, output
    assert (work / source).read_bytes().startswith(b"OCS1")
    assert (work / image).read_bytes().startswith(b"OCB1")
    assert run(launcher, source).endswith("130\n7\n")
    assert run(launcher, image).endswith("130\n7\n")
    assert run(launcher, "--recursive", source).endswith("130\n7\n")
    # Check EOF on a pipe, a non-blocking keyboard poll and binary file I/O.
    out = run(editor, script=f'''copy "{source}","{arch}.copy"
print "keys:",len(key$),len(inkey$(0))
''')
    assert "keys:00\n" in out, out
    assert (work / source).read_bytes() == (work / (arch + ".copy")).read_bytes()
    print(f"{arch} editor, launcher, VM, recursive execution and binary COPY passed")

    # SLPL uses DIM with omitted string lengths. The OCB1 marker is the
    # decimal spelling used by macOS and Linux even with a 32-bit long.
    run(editor, script=f'''enter "slpl.lst"
save "{arch}-slpl.cml"
compile
csave "{arch}-slpl.ocb"
quit
''')
    assert b"9223372036854775807" in (work / (arch + "-slpl.ocb")).read_bytes()
    for suffix in (".cml", ".ocb"):
        out = run(launcher, arch + "-slpl" + suffix, script="(+ 1 2)\n(QUIT)\n")
        assert "Value is : 3 " in out and "Bye-Bye" in out, out

    # Change the only constant in PRINT "..." from string to integer.
    # The exact same digits cannot serve as a normal Windows integer.
    run(editor, script='10 PRINT "9223372036854775807"\ncompile\ncsave "wide.ocb"\n')
    data = bytearray((work / "wide.ocb").read_bytes())
    count = struct.unpack_from("<I", data, 16)[0]
    sections = dict(struct.unpack_from("<I4xQ", data, 48 + 32 * i) for i in range(count))
    kind = sections[3] + 4
    assert data[kind] == 3
    data[kind] = 1
    (work / "wide.ocb").write_bytes(data)
    out = run(launcher, "wide.ocb", status=1)
    assert "integer constant exceeds host range" in out, out
    print(f"{arch} SLPL and integer range checks passed")


def main():
    version = (ROOT / "src/VERSION").read_text().strip()
    build = (ROOT / "src/.build-number").read_text().strip()
    execute = os.name == "nt" or WINE
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        shutil.copy(ROOT / "samples/tests/recurse.lst", work)
        shutil.copy(ROOT / "samples/examples/slpl.lst", work)
        for arch in ARCHES:
            banner = f"OpenComal {version} (build {build}, {arch.capitalize()})"
            editor = ROOT / "bin" / arch / "opencomal.exe"
            launcher = editor.with_name("opencomalrun.exe")
            for path in editor, launcher:
                check_executable(path, arch, banner)
            print(f"{banner} PE and version checks passed")
            if execute:
                exercise(work, arch, editor, launcher, banner)
        if execute:
            for suffix in (".ocb", ".cml", "-slpl.ocb", "-slpl.cml"):
                assert (work / ("win32" + suffix)).read_bytes() == (work / ("win64" + suffix)).read_bytes()
            print("Win32 and Win64 saves and bytecode match")
        else:
            print("Execution skipped. Run on Windows or set WINE to the Wine executable.")


if __name__ == "__main__":
    main()

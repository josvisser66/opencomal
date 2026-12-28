"""Check the executable identities and exercise make in an isolated tree."""

import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile


def check_binaries(paths):
    version = Path("VERSION").read_text().strip()
    build = Path(".build-number").read_text().strip()
    assert re.fullmatch(r"[1-9]\d*", build), build
    expected = f"OpenComal {version} (build {build}, "
    banners = set()
    for exe in paths:
        result = subprocess.run([exe, "--version"], input="", text=True,
                                capture_output=True, check=True, timeout=10)
        assert not result.stderr and result.stdout.startswith(expected), (exe, result)
        assert result.stdout.count("\n") == 1 and result.stdout.endswith(")\n"), result
        banners.add(result.stdout)
    assert len(banners) == 1, banners
    print(f"{len(paths)} binaries agree on {banners.pop().strip()}")


def check_counter(work):
    # Do not clean the developer's working tree or advance its real counter.
    src = work / "src"
    src.mkdir()
    for name in ("genversion", "Makefile", "VERSION"):
        shutil.copy(name, src)
    header = src / "build.h"
    counter = src / ".build-number"

    def make(*goals, success=True):
        result = subprocess.run(["make", *goals], cwd=src, capture_output=True, text=True,
                                env={**os.environ, "MAKEFLAGS": "", "MFLAGS": ""})
        assert (result.returncode == 0) == success, result

    make("-n", "buildinfo")
    assert not counter.exists()
    make("buildinfo")
    make("buildinfo")
    assert counter.read_text().strip() == "1"

    # Leave only the selected input newer than the generated header.
    def change(name, contents):
        for path in src.iterdir():
            os.utime(path, (1, 1))
        os.utime(header, (2, 2))
        (src / name).write_text(contents)

    change("VERSION", "1.23.4-rc1\n")
    make("buildinfo")
    assert 'OPENCOMAL_VERSION "1.23.4-rc1"' in header.read_text()
    assert counter.read_text().strip() == "2"
    change("pdcvm.c", "/* source edit */\n")
    make("buildinfo")
    assert counter.read_text().strip() == "3"
    make("clean")
    make("buildinfo")
    assert counter.read_text().strip() == "4"

    saved = header.read_bytes()
    change("VERSION", 'invalid"version\n')
    make("buildinfo", success=False)
    assert header.read_bytes() == saved and counter.read_text().strip() == "4"
    change("VERSION", "1.23.5\n")
    counter.write_text("invalid\n")
    make("buildinfo", success=False)
    assert header.read_bytes() == saved and counter.read_text() == "invalid\n"


if __name__ == "__main__":
    check_binaries(sys.argv[1:])
    with tempfile.TemporaryDirectory() as tmp:
        check_counter(Path(tmp))

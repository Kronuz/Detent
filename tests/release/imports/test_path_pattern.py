"""The import list's `file` matcher by value (docs/mechanisms/operator-input-freeze.md, "Doors"):
each spelling of a /proc or /dev/fd path a string literal can hold, and the bytes that are not one.

test_path_pattern.py IMPORTS_PY
"""

from __future__ import annotations

import importlib.util
import sys

# (the list's path, the object's bytes, whether they spell it)
CASES = [
    ("/proc", b"\0/proc/self/environ\0", True),
    ("/proc", b"\0/proc/self/cmdline\0", True),
    ("/proc", b"\0/proc/self/auxv\0", True),
    ("/proc", b"\0/proc/%d/environ\0", True),
    ("/proc", b"\0/proc/self/stat\0", True),
    ("/proc", b"\0/proc/self/mem\0", True),
    ("/proc", b"\0/proc/self/maps\0", True),
    ("/proc", b"\0/proc/self\0", True),  # a directory opened for openat
    ("/proc", b"\0/proc\0", True),
    ("/proc", b"\0//proc/1/environ\0", True),
    ("/proc", b"\0/dev/../proc/self/environ\0", True),
    ("/proc", b"proc/self/environ\0", True),  # relative to /, at the object's start
    ("/proc", b"x\0proc/self/environ\0", True),  # relative to /, after another string
    ("/proc", b"\0proc\0", False),  # a bare word: an identifier in debug information
    ("/proc", b"\0/process\0", False),
    ("/proc", b"\0/procfs/x\0", False),
    ("/proc", b"\0sys/proc.h\0", False),
    ("/proc", b"\0myproc/self\0", False),
    ("/proc", b"\0/self/environ\0", False),
    ("/dev/fd", b"\0/dev/fd/../environ\0", True),
    ("/dev/fd", b"\0/dev/fd\0", True),
    ("/dev/fd", b"\0dev/fd/0\0", True),
    ("/dev/fd", b"\0dev/fd\0", True),  # two words: no identifier
    ("/dev/fd", b"\0/dev/fd0\0", False),
    ("/dev/fd", b"\0/dev/fdx/y\0", False),
    ("/dev/fd", b"\0xdev/fd\0", False),
]


def main(argv: list[str]) -> int:
    if len(argv) != 1:
        raise SystemExit("usage: test_path_pattern.py IMPORTS_PY")
    spec = importlib.util.spec_from_file_location("imports", argv[0])
    assert spec and spec.loader
    imports = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(imports)
    status = 0
    for path, data, spelled in CASES:
        found = imports.path_pattern(path).search(data) is not None
        verdict = "PASS" if found == spelled else "FAIL"
        status |= verdict == "FAIL"
        print(f"{verdict} file {path} in {data!r}: {'spelled' if found else 'not spelled'}")
    return status


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

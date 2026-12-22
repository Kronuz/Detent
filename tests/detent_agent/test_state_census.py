"""The state directory's census (design C5, R2): no object of a program but config.cc's locates S.

Every object built from src/ is read as the compiler left it: one that references
detent_cli::default_state_dir or detent_cli::default_agent_state_dir (any call, pointer or
using-declaration links the symbol), or holds the string XDG_STATE_HOME or the system agent store's
path (D248: one spelling), locates S outside the door. Only src/detent_cli/config.cc's object may.
No list of exceptions.

    test_state_census.py BUILD_SRC_DIR
"""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path

# Itanium mangling of each name inside detent_cli: the length prefix makes each match exact.
SYMBOLS = (b"17default_state_dir", b"23default_agent_state_dir")
LITERALS = (b"XDG_STATE_HOME", b"var/lib/detent-agent", b"var/db/detent-agent")
DOOR = Path("detent_cli.dir") / "detent_cli" / "config.cc.o"


def undefined(path: Path) -> bytes:
    result = subprocess.run(["nm", "-u", str(path)], capture_output=True, check=False)
    if result.returncode:
        raise SystemExit(f"FAIL setup: nm -u {path}: {result.stderr.decode(errors='replace').strip()}")
    return result.stdout


def source(path: Path, root: Path) -> str:
    """The source file an object was compiled from: src/DIR/FILE for build/src/T.dir/DIR/FILE.o."""
    parts = path.relative_to(root).parts
    target = next((i for i, part in enumerate(parts) if part.endswith(".dir")), None)
    if target is None or not path.name.endswith(".o"):
        return path.as_posix()
    return "src/" + "/".join(parts[target + 1 :])[: -len(".o")]


def main() -> int:
    if len(sys.argv) != 2:
        print("setup: usage: test_state_census.py BUILD_SRC_DIR")
        return 2
    root = Path(sys.argv[1])
    objects = sorted(root.rglob("*.o"))
    door = [path for path in objects if path.as_posix().endswith(DOOR.as_posix())]
    if len(door) != 1:
        print(f"setup: {len(door)} objects of src/detent_cli/config.cc under {root}, want 1")
        return 2
    if not any(path.name == "main.cc.o" and "detent_agent" in path.parts for path in objects):
        print(f"setup: no object of src/detent_agent/main.cc under {root}")
        return 2
    failures = 0
    for path in objects:
        if path == door[0]:
            continue
        names = undefined(path)
        found = [symbol.decode()[2:] for symbol in SYMBOLS if symbol in names]
        data = path.read_bytes()
        found += [literal.decode() for literal in LITERALS if literal in data]
        if found:
            failures += 1
            print(
                f"FAIL {source(path, root)} ({path.relative_to(root)}) locates S outside the door: {', '.join(found)}"
            )
    print(f"{'FAIL' if failures else 'PASS'} state census: {len(objects)} objects, {failures} outside the door")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())

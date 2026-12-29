"""The state directory's census (design C5, R2): no object of a program but config.cc's locates S.

Every object Ninja's deps log lists under BUILD_SRC_DIR is read: one that references
detent_cli::default_state_dir or detent_cli::default_agent_state_dir (any call, pointer or
using-declaration links the symbol), or whose sources (its translation unit and every header the
compiler read, the checkout's and the pinned dependencies' alike, from the deps log) spell
XDG_STATE_HOME or the system agent store's path in a string literal (D248: one spelling) or name
ConfigInputs' `xdg_state_home` entry, locates S outside the door. The sources are read as the import
list reads them (tests/release/imports/imports.py's `lex`): an optimizer that writes a literal into
instruction immediates leaves no bytes to find. Only src/detent_cli/config.cc's object may reference
the symbols; only config.cc, config.hh (ConfigInputs, whose `locations` no token accepts) and args.hh
(kLocationVariables, the names Variable refuses) may spell the names. The type holds the rest: no
table's Variable names a location variable, however spelled. No list of exceptions.

    test_state_census.py BUILD_SRC_DIR
"""

from __future__ import annotations

import importlib.util
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
_spec = importlib.util.spec_from_file_location("imports", ROOT / "tests/release/imports/imports.py")
assert _spec and _spec.loader
imports = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(imports)

# Itanium mangling of each name inside detent_cli: the length prefix makes each match exact.
SYMBOLS = (b"17default_state_dir", b"23default_agent_state_dir")
LITERALS = ("XDG_STATE_HOME", "var/lib/detent-agent", "var/db/detent-agent")
ENTRY = "xdg_state_home"
DOOR = Path("detent_cli.dir") / "detent_cli" / "config.cc.o"
DOOR_SOURCES = {ROOT / "src/detent_cli/config.cc", ROOT / "src/detent_cli/config.hh", ROOT / "src/detent_cli/args.hh"}


def deps(build: Path) -> dict[Path, list[Path]]:
    """Each object's sources, from Ninja's deps log."""
    result = subprocess.run(["ninja", "-C", str(build), "-t", "deps"], capture_output=True, text=True, check=False)
    if result.returncode:
        raise SystemExit(f"FAIL setup: ninja -t deps: {result.stderr.strip()}")
    out: dict[Path, list[Path]] = {}
    current: Path | None = None
    for line in result.stdout.splitlines():
        if not line.strip():
            current = None
        elif not line.startswith(" "):
            current = (build / line.split(": #deps", 1)[0]).resolve()
            out[current] = []
        elif current is not None:
            out[current].append((build / line.strip()).resolve())
    return out


def spelled(path: Path, cache: dict[Path, list[str]]) -> list[str]:
    """The state names PATH spells: a literal holding one, or ConfigInputs' entry by name."""
    if path not in cache:
        literals, tokens = imports.lex(path.read_text(errors="replace"))
        found = [name for name in LITERALS if any(name in literal for literal in literals)]
        cache[path] = found + ([f"ConfigInputs::{ENTRY}"] if ENTRY in tokens else [])
    return cache[path]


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
    build = root.resolve().parent
    sources = deps(build)
    # The deps log's live objects: a dead one (a target the build no longer has) is not listed.
    objects = sorted(path for path in sources if path.suffix == ".o" and path.is_relative_to(root.resolve()))
    door = [path for path in objects if path.as_posix().endswith(DOOR.as_posix())]
    if len(door) != 1:
        print(f"setup: {len(door)} objects of src/detent_cli/config.cc under {root}, want 1")
        return 2
    if not any(path.name == "main.cc.o" and "detent_agent" in path.parts for path in objects):
        print(f"setup: no object of src/detent_agent/main.cc under {root}")
        return 2
    cache: dict[Path, list[str]] = {}
    failures = 0
    for path in objects:
        if path == door[0]:
            continue
        names = undefined(path)
        found = [symbol.decode()[2:] for symbol in SYMBOLS if symbol in names]
        for source_file in sources[path]:
            # The checkout's files and the pinned dependencies' (under the build's _deps); the
            # toolchain's and the platform's headers are outside the checked objects (C4).
            if source_file in DOOR_SOURCES or not (source_file.is_relative_to(ROOT) or source_file.is_relative_to(build)):
                continue
            shown = source_file.relative_to(ROOT if source_file.is_relative_to(ROOT) else build)
            found += [f"{name} in {shown}" for name in spelled(source_file, cache)]
        if found:
            failures += 1
            print(
                f"FAIL {source(path, root.resolve())} ({path.relative_to(root.resolve())}) locates S outside the door: {', '.join(found)}"
            )
    print(f"{'FAIL' if failures else 'PASS'} state census: {len(objects)} objects, {failures} outside the door")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())

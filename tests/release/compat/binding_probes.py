"""A5: the dumper binds each struct a program's configure returns whole, so a field added to one
without its dump line does not compile, in the dumper's flavor and in the shipped detent's.

binding_probes.py BUILD_DIR

BUILD_DIR is a configured build with compile_commands.json (CMAKE_EXPORT_COMPILE_COMMANDS=ON). The
control compiles config_dump.cc and reader_bindings.cc (agent main.cc with DETENT_READER, as detent
compiles it) as the build does (-fsyntax-only); then each probe adds one member last to one struct in
the checkout, compiles its file again, and puts the struct's file back. A probe passes when the
compile fails and its first error is a structured binding's, in that file. The DETENT_READER probes'
member is under `#ifdef DETENT_READER`, which config_dump.cc does not compile.
"""

from __future__ import annotations

import json
import shlex
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
DUMPER = "tests/release/compat/config_dump.cc"
READER = "tests/release/compat/reader_bindings.cc"
FIELD = "\n\tint binding_probe = 0;"
READER_ONLY = "\n#ifdef DETENT_READER\n\tint binding_probe = 0;\n#endif"
# (file, the struct's opening line): every struct the dumper's roles bind, each configure result's and
# each struct inside one, and what run_agent derives from it (ManagedRun).
STRUCTS = [
    ("src/detent_relay/main.cc", "struct Settings {"),
    ("src/detent_relay/host.hh", "struct HostSettings {"),
    ("src/detent_authority/main.cc", "struct Configured {"),
    ("src/detent_authority/main.cc", "struct Request {"),
    ("src/detent_authority/main.cc", "struct Settings {"),
    ("src/detent_cli/config.hh", "struct Location {"),
    ("src/detent_cli/args.hh", "struct LoggingWords {"),
    ("src/detent_agent/main.cc", "template <class Table> struct Settings {"),
    ("src/detent_agent/main.cc", "struct Status {"),
    ("src/detent_agent/main.cc", "struct Daemon {"),
    ("src/detent_agent/main.cc", "struct Get {"),
    ("src/detent_agent/main.cc", "struct Produce {"),
    ("src/detent_agent/main.cc", "struct SetSettings {"),
    ("src/detent_agent/main.cc", "struct ExecSet {"),
    ("src/detent_agent/main.cc", "struct ManagedRun {"),
    ("src/detent_agent/config.hh", "struct ManagedSettings {"),
    ("src/detent_cli/logging.hh", "struct Settings {"),
    ("src/detent_cli/host.hh", "struct Host {"),
]
# detent's configure result in detent's own flavor: each struct of DetentConfiguration and Get's settings.
READER_STRUCTS = [
    ("src/detent_agent/main.cc", "template <class Table> struct Settings {"),
    ("src/detent_agent/main.cc", "struct Get {"),
    ("src/detent_agent/main.cc", "struct ExecSet {"),
]


def command(build: Path, source: str = DUMPER) -> tuple[list[str], str]:
    for entry in json.loads((build / "compile_commands.json").read_text(encoding="utf-8")):
        if entry["file"].endswith(source):
            words = entry.get("arguments") or shlex.split(entry["command"])
            out: list[str] = []
            skip = False
            for word in words:
                if skip:
                    skip = False
                elif word in ("-o", "-MF", "-MT", "-MQ"):
                    skip = True
                elif word not in ("-MD", "-MMD"):
                    out.append(word)
            return out + ["-fsyntax-only"], entry["directory"]
    raise SystemExit(f"FAIL binding probes: setup: {source} is not in {build}/compile_commands.json")


def first_error(text: str) -> str:
    return next((line for line in text.splitlines() if ": error" in line), "")


def probe(
    source: str,
    compile_argv: list[str],
    directory: str,
    relative: str,
    opening: str,
    member: str,
) -> int:
    path = ROOT / relative
    text = path.read_text(encoding="utf-8")
    kind = "a DETENT_READER-only field" if member is READER_ONLY else "a field more"
    name = f"{relative} `{opening[:-2]}` with {kind}"
    if text.count(opening) != 1:
        print(f"FAIL {name}: not found once")
        return 1
    end = text.index("\n};", text.index(opening))  # the member goes last: brace initializers still fit
    path.write_text(text[:end] + member + text[end:], encoding="utf-8")
    try:
        done = subprocess.run(compile_argv, cwd=directory, capture_output=True, text=True, check=False)
    finally:
        path.write_text(text, encoding="utf-8")
    error = first_error(done.stderr)
    if done.returncode == 0:
        print(f"FAIL {name}: compiles")
        return 1
    if Path(source).name not in error or not any(w in error for w in ("decompos", "structured binding")):
        print(f"FAIL {name}: the first error is not a binding's in {source}: {error}")
        return 1
    print(f"PASS {name}: does not compile: {error.split('error: ', 1)[-1]}")
    return 0


def main(argv: list[str]) -> int:
    if len(argv) != 1:
        raise SystemExit("usage: binding_probes.py BUILD_DIR")
    status = 0
    for source, structs, member in (
        (DUMPER, STRUCTS, FIELD),
        (READER, READER_STRUCTS, READER_ONLY),
    ):
        compile_argv, directory = command(Path(argv[0]), source)
        control = subprocess.run(compile_argv, cwd=directory, capture_output=True, text=True, check=False)
        if control.returncode != 0:
            print(f"FAIL control: {source} does not compile:\n{control.stderr[-2000:]}")
            return 1
        print(f"PASS control: {source} compiles")
        for relative, opening in structs:
            status |= probe(source, compile_argv, directory, relative, opening, member)
    return status


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

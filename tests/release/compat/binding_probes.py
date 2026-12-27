"""A5: the dumper binds each struct a program's configure returns whole, so a field added to one
without its dump line does not compile.

binding_probes.py BUILD_DIR

BUILD_DIR is a configured build with compile_commands.json (CMAKE_EXPORT_COMPILE_COMMANDS=ON). The
control compiles config_dump.cc as the build does (-fsyntax-only); then each probe adds one member last to
one struct in the checkout, compiles again, and puts the file back. A probe passes when the compile
fails and its first error is a structured binding's, in config_dump.cc.
"""

from __future__ import annotations

import json
import shlex
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
DUMPER = "tests/release/compat/config_dump.cc"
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


def command(build: Path) -> tuple[list[str], str]:
    for entry in json.loads((build / "compile_commands.json").read_text(encoding="utf-8")):
        if entry["file"].endswith(DUMPER):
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
    raise SystemExit(f"FAIL binding probes: setup: {DUMPER} is not in {build}/compile_commands.json")


def first_error(text: str) -> str:
    return next((line for line in text.splitlines() if ": error" in line), "")


def main(argv: list[str]) -> int:
    if len(argv) != 1:
        raise SystemExit("usage: binding_probes.py BUILD_DIR")
    compile_argv, directory = command(Path(argv[0]))
    run = lambda: subprocess.run(compile_argv, cwd=directory, capture_output=True, text=True, check=False)
    control = run()
    if control.returncode != 0:
        print(f"FAIL control: {DUMPER} does not compile:\n{control.stderr[-2000:]}")
        return 1
    print(f"PASS control: {DUMPER} compiles")
    status = 0
    for relative, opening in STRUCTS:
        path = ROOT / relative
        text = path.read_text(encoding="utf-8")
        if text.count(opening) != 1:
            print(f"FAIL {relative} `{opening}`: not found once")
            status = 1
            continue
        end = text.index("\n};", text.index(opening))  # the member goes last: brace initializers still fit
        path.write_text(text[:end] + "\n\tint binding_probe = 0;" + text[end:], encoding="utf-8")
        try:
            done = run()
        finally:
            path.write_text(text, encoding="utf-8")
        error = first_error(done.stderr)
        name = f"{relative} `{opening[:-2]}` with a field more"
        if done.returncode == 0:
            print(f"FAIL {name}: compiles")
            status = 1
        elif "config_dump.cc" not in error or not any(w in error for w in ("decompos", "structured binding")):
            print(f"FAIL {name}: the first error is not a binding's in {DUMPER}: {error}")
            status = 1
        else:
            print(f"PASS {name}: does not compile: {error.split('error: ', 1)[-1]}")
    return status


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

"""A5: each struct a program's configure returns, and each struct inside one, is bound whole by its
`fields()`, beside it, which every TU that defines the struct compiles and the dumper prints
through. So a member no binding names does not compile, in every flavor that compiles the member.

binding_probes.py BUILD_DIR

BUILD_DIR is a configured build with compile_commands.json (CMAKE_EXPORT_COMPILE_COMMANDS=ON). The
structs are those with a `fields(const NAME&` in the program sources (no list). The flavors are the
TUs that compile them, from compile_commands.json: the dumper (config_dump.cc), detent-agent's and
detent's main.cc (DETENT_WITH_PRODUCER, DETENT_WITH_MANAGED_AGENT; DETENT_READER) and the relay's and
the authority's. The control compiles each (-fsyntax-only). Each probe adds one member last to one
struct, plain or under one flavor's condition (#ifdef DETENT_READER, DETENT_WITH_PRODUCER,
DETENT_WITH_MANAGED_AGENT, #ifndef DETENT_PROCESS_SETTINGS_ONLY), compiles one TU of a flavor that
compiles the member, and puts the file back. A probe passes when that compile fails and its first
error is a structured binding's, in the file of the struct's fields(). A condition no TU of the
struct meets (a member under DETENT_READER in the relay's Settings), or that excludes the struct
(ManagedRun under DETENT_READER), reaches no image and is not probed.
"""

from __future__ import annotations

import json
import re
import shlex
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SOURCES = [
    "src/detent_cli/args.hh",
    "src/detent_cli/config.hh",
    "src/detent_cli/host.hh",
    "src/detent_cli/logging.hh",
    "src/detent_agent/config.hh",
    "src/detent_agent/main.cc",
    "src/detent_relay/main.cc",
    "src/detent_authority/main.cc",
]
# Each flavor: its TU's file, a define it has (or none) and one it lacks, and the struct files it compiles.
AGENT, RELAY, AUTHORITY, CLI = (
    ("src/detent_agent/",),
    ("src/detent_relay/",),
    ("src/detent_authority/",),
    ("src/detent_cli/",),
)
FLAVORS = {
    "dumper": ("tests/release/compat/config_dump.cc", None, None, AGENT + RELAY + AUTHORITY + CLI),
    "agent": ("src/detent_agent/main.cc", "-DDETENT_WITH_PRODUCER", "-DDETENT_READER", AGENT + CLI),
    "reader": ("src/detent_agent/main.cc", "-DDETENT_READER", None, AGENT + CLI),
    "relay": ("src/detent_relay/main.cc", None, None, RELAY + CLI),
    "authority": ("src/detent_authority/main.cc", None, None, AUTHORITY + CLI),
}
# Each member: its text, the condition that compiles it and the flavors that meet it, in the order tried.
MEMBERS = [
    ("plain", "", ["dumper", "relay", "authority", "agent"]),
    ("DETENT_READER", "ifdef DETENT_READER", ["reader"]),
    ("DETENT_WITH_PRODUCER", "ifdef DETENT_WITH_PRODUCER", ["agent"]),
    ("DETENT_WITH_MANAGED_AGENT", "ifdef DETENT_WITH_MANAGED_AGENT", ["agent"]),
    ("shipped", "ifndef DETENT_PROCESS_SETTINGS_ONLY", ["agent", "reader", "relay", "authority"]),
]
FIELDS = re.compile(r"^(?:template <class \w+> )?inline auto fields\(const (\w+)(?:<\w+>)? ?&", re.MULTILINE)


def command(build: Path, flavor: str) -> tuple[list[str], str]:
    source, has, lacks, _ = FLAVORS[flavor]
    for entry in json.loads((build / "compile_commands.json").read_text(encoding="utf-8")):
        if not entry["file"].endswith(source):
            continue
        words = entry.get("arguments") or shlex.split(entry["command"])
        defines = [w.split("=")[0] for w in words if w.startswith("-D")]
        if (has and has not in defines) or (lacks and lacks in defines):
            continue
        if flavor == "agent" and not any("detent-agent.dir" in w for w in words):
            continue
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
    raise SystemExit(
        f"FAIL binding probes: setup: no {flavor} compile of {source} in {build}/compile_commands.json"
    )


def conditions(text: str, offset: int) -> list[str]:
    """The preprocessor conditions open at OFFSET: `ifdef X`, `ifndef X`, `if ...`."""
    stack: list[str] = []
    for line in text[:offset].splitlines():
        directive = re.match(r"^\s*#\s*(ifdef|ifndef|if|else|elif|endif)\b\s*(.*)$", line)
        if not directive:
            continue
        kind, rest = directive.groups()
        if kind in ("ifdef", "ifndef", "if"):
            stack.append(f"{kind} {rest.strip()}")
        elif kind == "endif" and stack:
            stack.pop()
        elif stack:
            stack[-1] = "else " + stack[-1]
    return stack


def structs() -> list[tuple[str, str, int, str]]:
    """(the struct's file, its name, its opening's offset, the file of its fields())."""
    found = []
    for relative in SOURCES:
        for match in FIELDS.finditer((ROOT / relative).read_text(encoding="utf-8")):
            name = match.group(1)
            for candidate in (
                [relative] + [s for s in SOURCES if s != relative] + ["src/detent_relay/host.hh"]
            ):
                text = (ROOT / candidate).read_text(encoding="utf-8")
                opening = re.search(rf"^(?:template <class \w+> )?struct {name} \{{", text, re.MULTILINE)
                if opening:
                    found.append((candidate, name, opening.start(), relative))
                    break
            else:
                raise SystemExit(f"FAIL binding probes: setup: no struct {name} for {relative}'s fields()")
    return found


def meets(flavor: str, open_conditions: list[str], member: str) -> bool:
    has = FLAVORS[flavor][1]
    defined = {d[2:] for d in (has,) if d} | (
        {"DETENT_PROCESS_SETTINGS_ONLY"} if flavor == "dumper" else set()
    )
    if flavor == "agent":
        defined |= {"DETENT_WITH_PRODUCER", "DETENT_WITH_MANAGED_AGENT"}
    for condition in open_conditions + ([member] if member else []):
        kind, _, name = condition.removeprefix("else ").partition(" ")
        negated = condition.startswith("else ")
        if kind not in ("ifdef", "ifndef"):
            continue
        holds = (name in defined) == (kind == "ifdef")
        if holds == negated:
            return False
    return True


def main(argv: list[str]) -> int:
    if len(argv) != 1:
        raise SystemExit("usage: binding_probes.py BUILD_DIR")
    build = Path(argv[0])
    commands = {flavor: command(build, flavor) for flavor in FLAVORS}
    for flavor, (compile_argv, directory) in commands.items():
        done = subprocess.run(compile_argv, cwd=directory, capture_output=True, text=True, check=False)
        if done.returncode != 0:
            print(f"FAIL control: the {flavor} TU does not compile:\n{done.stderr[-2000:]}")
            return 1
        print(f"PASS control: the {flavor} TU ({FLAVORS[flavor][0]}) compiles")
    status = probes = 0
    for relative, name, offset, binder in structs():
        path = ROOT / relative
        text = path.read_text(encoding="utf-8")
        open_conditions = conditions(text, offset)
        end = text.index("\n};", offset)  # the member goes last: brace initializers still fit
        for label, condition, order in MEMBERS:
            flavors = [
                f
                for f in order
                if relative.startswith(FLAVORS[f][3]) and meets(f, open_conditions, condition)
            ]
            if not flavors:
                continue
            member = (
                f"\n#{condition}\n\tint binding_probe = 0;\n#endif"
                if condition
                else "\n\tint binding_probe = 0;"
            )
            flavor = flavors[0]
            compile_argv, directory = commands[flavor]
            probe = f"{relative} `{name}` with a {label} member, in the {flavor} TU"
            path.write_text(text[:end] + member + text[end:], encoding="utf-8")
            try:
                done = subprocess.run(
                    compile_argv, cwd=directory, capture_output=True, text=True, check=False
                )
            finally:
                path.write_text(text, encoding="utf-8")
            probes += 1
            error = next((line for line in done.stderr.splitlines() if ": error" in line), "")
            if done.returncode == 0:
                print(f"FAIL {probe}: compiles")
                status = 1
            elif Path(binder).name not in error or not re.search(
                r"decompos|structured binding|names provided", error
            ):
                print(f"FAIL {probe}: the first error is not a binding's in {binder}: {error}")
                status = 1
            else:
                print(f"PASS {probe}: does not compile: {error.split('error: ', 1)[-1]}")
    print(f"{'FAIL' if status else 'PASS'} binding probes: {probes} probes")
    return status


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

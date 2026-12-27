"""The import list: every symbol a shipped image leaves undefined is classified, and a door's
symbol is referenced only by its owner objects (docs/mechanisms/operator-input-freeze.md, "Import
list").

imports.py check  --build B --source S --list LIST --out DIR --image TARGET FILE...
imports.py census --build B --source S --list LIST --out DIR --image TARGET FILE...

For each image (TARGET of the Ninja build B, FILE its linked file) the image's link command runs
again into DIR with a linker map, which names the objects in the image (own objects, archive
members, pinned dependencies' objects, the toolchain's). `nm` gives the symbols the image leaves
undefined and those each object references. A `file` line's path, or a path under it, may appear
only in its owners' bytes among the image's own and pinned objects (`path_pattern`). check prints a
FAIL line per unclassified symbol, per door reference and per path outside its owners, a PASS line
per image, and exits 1 on any FAIL;
`FAIL imports: setup: ...` says the check could not run (exit 125). census prints the lines the
list lacks and, per symbol, the objects that reference it.
"""

from __future__ import annotations

import argparse
import json
import re
import shlex
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

DARWIN = sys.platform == "darwin"
INLINE = re.compile(r"\b(__1|__cxx11|__fs|_V2|__cxxabiv1_inline)::")
# An operator's name: the symbolic ones (longest first), new and delete, a conversion's type.
OPERATOR = re.compile(
    r"operator\s*(?:<<=|>>=|<=>|->\*|<<|>>|<=|>=|==|!=|&&|\|\||\+\+|--|[-+*/%^&|]=|->|\(\)|\[\]"
    r"|(?:new|delete)(?:\[\]|\b)|\"\"\s*\w+|[-+*/%^&|~!=<>,]|(?=[\s\w])\s*[\w:]+)"
)


class Setup(Exception):
    pass


def run(*command: str, cwd: Path | None = None, stdin: str | None = None) -> str:
    try:
        done = subprocess.run(
            command, cwd=cwd, input=stdin, capture_output=True, text=True, check=True
        )
    except (OSError, subprocess.CalledProcessError) as error:
        detail = getattr(error, "stderr", "") or str(error)
        raise Setup(f"{' '.join(command)[:300]}: {detail.strip()[-800:]}") from error
    return done.stdout


def strip_brackets(text: str) -> str:
    """TEXT without template arguments and parameter lists; `operator<<` and its kin keep theirs."""
    out, depth, i = [], 0, 0
    while i < len(text):
        match = OPERATOR.match(text, i) if depth == 0 else None
        if match and not (i and (text[i - 1].isalnum() or text[i - 1] == "_")):
            out.append(match.group(0))
            i = match.end()
            continue
        c = text[i]
        if c in "<(":
            depth += 1
        elif c in ">)" and depth:
            depth -= 1
        elif depth == 0:
            out.append(c)
        i += 1
    return "".join(out)


def normalize(demangled: str) -> str:
    """The list's name of a C++ symbol: demangled, without inline namespaces, ABI tags, template
    arguments, parameters or the return type. A constructor keeps its parameters, so
    `std::locale::locale(char const*)`, which reads the environment, is not the default one."""
    bare = re.sub(r"\[abi:[^\]]*\]", "", INLINE.sub("", demangled))
    name = strip_brackets(bare)
    special = re.match(
        r"^((?:vtable|typeinfo name|typeinfo|VTT|construction vtable|guard variable|"
        r"reference temporary #\d+) for |(?:non-)?virtual thunk to )",
        name,
    )
    prefix = special.group(1) if special else ""
    name = name[len(prefix) :].strip()
    name = re.sub(r"\s+(const|volatile|&&|&)$", "", name)
    # A function template's demangled name starts with its return type: the last name is its own.
    pieces = re.findall(
        r"(?:[\w:~]+::)?operator\s*\S+(?:\s+(?:new|delete)(?:\[\])?)?|[\w:~]+", name
    )
    name = pieces[-1] if pieces else name
    parts = name.split("::")
    if not prefix and len(parts) >= 2 and parts[-1] == parts[-2] and "(" in bare:
        parameters = strip_brackets(
            bare[bare.index("(") + 1 : bare.rindex(")")].replace("(", "<").replace(")", ">")
        )
        name += f"({', '.join(p.strip() for p in parameters.split(','))})"
    return prefix + name


class Names:
    """Each raw symbol's list name, demangled in one c++filt call per batch."""

    def __init__(self) -> None:
        self.cache: dict[str, str] = {}

    def __call__(self, raws: set[str]) -> dict[str, str]:
        missing = sorted(raw for raw in raws if raw not in self.cache)
        if missing:
            # Darwin's c++filt takes the Mach-O spelling (`__Z...`); GNU's the ELF one, unversioned.
            given = [raw.split("@", 1)[0] for raw in missing]
            demangled = run("c++filt", stdin="\n".join(given) + "\n").splitlines()
            if len(demangled) != len(given):
                raise Setup("c++filt returned another number of lines")
            for raw, bare, shown in zip(missing, given, demangled):
                self.cache[raw] = self.plain(raw) if shown == bare else normalize(shown)
        return {raw: self.cache[raw] for raw in raws}

    @staticmethod
    def plain(raw: str) -> str:
        """A C symbol's name: no Mach-O underscore, no ELF version."""
        name = raw.split("@", 1)[0]
        return name[1:] if DARWIN and name.startswith("_") else name


def undefined(path: Path, dynamic: bool = False) -> dict[str, set[str]]:
    """Undefined symbols of an object, an image or each archive member, by member ("" else)."""
    command = ["nm", "-u"] + (["-D"] if dynamic else []) + [str(path)]
    out: dict[str, set[str]] = defaultdict(set)
    member = ""
    for text in run(*command).splitlines():
        line = text.strip()
        if not line:
            continue
        header = re.match(r"^(?:.*\()?([^()\s]+)\)?:$", line)  # `lib.a(member.o):` or `member.o:`
        if header:
            member = header.group(1)
            continue
        out[member].add(line.split()[-1])
    return out


def link_command(build: Path, target: str) -> list[str]:
    lines = run("ninja", "-C", str(build), "-t", "commands", target).strip().splitlines()
    if not lines:
        raise Setup(f"ninja has no commands for {target}")
    words = shlex.split(lines[-1])
    compilers = [
        i for i, word in enumerate(words) if re.search(r"(clang\+\+|g\+\+|c\+\+)(-[\d.]+)?$", word)
    ]
    if not compilers or "-o" not in words[compilers[-1] :]:
        raise Setup(f"{target}'s last command is not a link: {lines[-1][:300]}")
    start = compilers[-1]
    end = next((i for i in range(start, len(words)) if words[i] == "&&"), len(words))
    return words[start:end]


def map_objects(map_file: Path) -> list[str]:
    """The objects a linker map puts in the image: ld64's "# Object files:" list, GNU ld's LOAD
    lines and archive members, lld's input sections."""
    text = map_file.read_text(errors="replace")
    objects: list[str] = []
    if "# Object files:" in text:
        inside = False
        for line in text.splitlines():
            if line.startswith("# Object files:"):
                inside = True
                continue
            if inside and line.startswith("#"):
                break
            entry = re.match(r"^\[\s*\d+\]\s+(.*)$", line)
            if inside and entry and entry.group(1) != "linker synthesized":
                objects.append(entry.group(1))
        return objects
    seen: set[str] = set()
    for match in re.finditer(
        r"^(?:LOAD (\S+\.(?:o|obj))|(\S+\.a\([^)\s]+\)))$", text, re.MULTILINE
    ):
        seen.add(match.group(1) or match.group(2))
    for match in re.finditer(r"\s(\S+\.(?:o|obj)|\S+\.a\([^)\s]+\)):\(", text):  # lld
        seen.add(match.group(1))
    return sorted(seen)


class Pins:
    def __init__(self, source: Path) -> None:
        manifest = json.loads((source / "cmake" / "dependencies.json").read_text())
        self.revision = {entry["name"]: entry["revision"][:12] for entry in manifest}

    def of(self, dependency: str) -> str:
        if dependency not in self.revision:
            raise Setup(f"_deps/{dependency} is not in cmake/dependencies.json")
        return f"{dependency}@{self.revision[dependency]}"


SHARED = re.compile(r"\.(dylib|so)(\.\d+)*$|\.tbd$")


def object_key(build: Path, entry: str, pins: Pins) -> tuple[str, Path, str] | None:
    """(the list's name of an object, its file, its archive member or "") for a map entry; None
    for a shared library outside the build, whose reads are the platform's (Q1)."""
    archive = re.match(r"^(.*\.a)(?:\[\d+\])?\((.+)\)$", entry)
    path, member = (archive.group(1), archive.group(2)) if archive else (entry, "")
    file = Path(path) if Path(path).is_absolute() else build / path
    try:
        relative = str(file.resolve().relative_to(build.resolve()))
    except ValueError:
        if not member and SHARED.search(file.name):
            return None
        return f"toolchain:{file.name}{f'({member})' if member else ''}", file, member
    if SHARED.search(relative):
        raise Setup(
            f"{relative} is a shared library of the build: its objects are outside the image's map"
        )
    dependency = re.match(r"^_deps/([^/]+?)-(build|src|subbuild)/", relative)
    owner = pins.of(dependency.group(1)) + "/" if dependency else ""
    if member:
        library = re.sub(r"^lib|\.a$", "", file.name)
        return f"{owner}{library}:{member}", file, member
    direct = re.match(r"^(?:.*/)?CMakeFiles/([^/]+)\.dir/(.+)$", relative)
    return (
        (f"{owner}{direct.group(1)}:{direct.group(2)}" if direct else f"{owner}{relative}"),
        file,
        member,
    )


def path_pattern(path: str) -> re.Pattern[bytes]:
    """The bytes that spell PATH (absolute, `/proc`) or a path under it, as a string literal holds
    it: after a `/` (`/proc/self/stat`, `//proc`, `/dev/../proc`), or at a string's start relative
    to `/` (`proc/self/environ`), and ending at a `/` or the string's NUL. A bare one-word name
    (`proc`) is also an identifier's spelling in debug information, so it is not matched."""
    words = path.strip("/").encode()
    name, start = re.escape(words), rb"(?:^|(?<=\0))"
    pattern = rb"/" + name + rb"(?=[/\0])|" + start + name + rb"/"
    if b"/" in words:  # a relative path of two words or more is no identifier
        pattern += rb"|" + start + name + rb"\0"
    return re.compile(pattern)


class List:
    """LIST's lines: `c NAME`, `c++ NAME` (each a symbol that is no door), `door NAME OWNER...`,
    `file PATH OWNER...` (a path only its owners' objects hold, `path_pattern`)."""

    def __init__(self, path: Path) -> None:
        self.kinds: dict[str, str] = {}
        self.owners: dict[str, set[str]] = {}
        self.files: dict[str, set[str]] = {}
        self.patterns: dict[str, re.Pattern[bytes]] = {}
        for number, text in enumerate(path.read_text().splitlines(), 1):
            line = text.split("#", 1)[0].strip()
            if not line:
                continue
            kind, _, rest = line.partition(" ")
            if kind in ("door", "file") and rest:
                name, *owners = rest.split()
                if kind == "door":
                    self.owners[name] = set(owners)
                elif not name.startswith("/"):
                    raise Setup(f"{path.name}:{number}: a file line names an absolute path: {line}")
                else:
                    self.files[name] = set(owners)
                    self.patterns[name] = path_pattern(name)
            elif kind not in ("c", "c++") or not rest:
                raise Setup(
                    f"{path.name}:{number}: not `c NAME`, `c++ NAME`, `door NAME OWNER...` or "
                    f"`file PATH OWNER...`: {line}"
                )
            else:
                name = rest.strip()
            key = f"file {name}" if kind == "file" else name
            if key in self.kinds:
                raise Setup(f"{path.name}:{number}: {name} is listed twice")
            self.kinds[key] = kind


def contents(path: Path, member: str) -> bytes:
    """An object's bytes, an archive member's through `ar p`."""
    if not member:
        return path.read_bytes()
    try:
        return subprocess.run(
            ["ar", "p", str(path), member], capture_output=True, check=True
        ).stdout
    except (OSError, subprocess.CalledProcessError) as error:
        raise Setup(f"ar p {path} {member}: {error}") from error


class Check:
    """The list against each image of one build; census keeps what the list lacks."""

    def __init__(self, build: Path, out: Path, listed: List, pins: Pins) -> None:
        self.build, self.out, self.listed, self.pins = build, out, listed, pins
        self.names = Names()
        self.missing: dict[str, set[str]] = defaultdict(set)
        self.references: dict[str, set[str]] = defaultdict(set)
        self.archives: dict[Path, dict[str, set[str]]] = {}
        self.named: dict[tuple[Path, str], set[str]] = {}

    def file_names(self, path: Path, member: str) -> set[str]:
        """The list's paths an object holds. An archive is read whole once, a member of it only when
        the archive holds one."""
        whole, key = (path, ""), (path, member)
        patterns = self.listed.patterns
        if whole not in self.named:
            data = path.read_bytes()
            self.named[whole] = {name for name in patterns if patterns[name].search(data)}
        if key not in self.named:
            found = self.named[whole]
            if found:
                data = contents(path, member)
                found = {name for name in found if patterns[name].search(data)}
            self.named[key] = found
        return self.named[key]

    def objects(self, image: str) -> list[str]:
        command = link_command(self.build, image)
        command[command.index("-o") + 1] = str(self.out / image)
        map_file = self.out / f"{image}.map"
        command.append(f"-Wl,-map,{map_file}" if DARWIN else f"-Wl,-Map={map_file}")
        run(*command, cwd=self.build)
        entries = map_objects(map_file)
        if not entries:
            raise Setup(f"{image}'s linker map lists no object")
        return entries

    def image(self, image: str, file: Path) -> int:
        entries = self.objects(image)
        failures = 0
        raws = {raw for symbols in undefined(file, dynamic=not DARWIN).values() for raw in symbols}
        imports = self.names(raws)
        for raw, name in sorted(imports.items(), key=lambda item: item[1]):
            if name not in self.listed.kinds:
                print(f"FAIL imports {image}: unclassified {name} ({raw})")
                self.missing["c" if name == Names.plain(raw) else "c++"].add(name)
                failures += 1
        imported = set(imports.values())
        owners = self.listed.owners
        for entry in entries:
            named = object_key(self.build, entry, self.pins)
            if named is None:
                continue
            key, path, member = named
            if not key.startswith("toolchain:"):
                for name in sorted(self.file_names(path, member)):
                    if key not in self.listed.files[name]:
                        print(f"FAIL imports {image}: file {name} named by {key}, not its owner")
                        self.missing[f"file {name}"].add(key)
                        failures += 1
            if path not in self.archives:
                self.archives[path] = undefined(path)
            for name in self.names(self.archives[path].get(member, set())).values():
                if name in imported or name in owners:
                    self.references[name].add(key)
                if name in owners and key not in owners[name]:
                    print(f"FAIL imports {image}: door {name} referenced by {key}, not its owner")
                    self.missing[f"door {name}"].add(key)
                    failures += 1
        if not failures:
            doors = " ".join(sorted(name for name in imported if name in owners)) or "none"
            print(
                f"PASS imports {image}: {len(raws)} undefined symbols classified, "
                f"{len(entries)} objects, doors {doors}"
            )
        return failures

    def census(self) -> None:
        for kind in ("c", "c++"):
            for name in sorted(self.missing.get(kind, ())):
                print(f"CENSUS {kind} {name}")
        for door in sorted(key for key in self.missing if key.startswith(("door ", "file "))):
            print(f"CENSUS {door} {' '.join(sorted(self.missing[door]))}")
        for name in sorted(self.references):
            print(f"REFERENCE {name} {' '.join(sorted(self.references[name]))}")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("mode", choices=["check", "census"])
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--list", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument(
        "--image", nargs=2, action="append", required=True, metavar=("TARGET", "FILE")
    )
    options = parser.parse_args()
    try:
        out = options.out.resolve()
        out.mkdir(parents=True, exist_ok=True)
        check = Check(options.build.resolve(), out, List(options.list), Pins(options.source))
        failures = 0
        for target, file in options.image:
            if not Path(file).is_file():
                raise Setup(f"no linked file {file} for {target}")
            failures += check.image(target, Path(file))
    except Setup as error:
        print(f"FAIL imports: setup: {error}")
        return 125
    if options.mode == "census":
        check.census()
        return 0
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())

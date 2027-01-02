"""The import list: every symbol a shipped image leaves undefined is classified, and a door's
symbol is referenced only by its owner objects (docs/mechanisms/operator-input-freeze.md, "Import
list").

imports.py check  --build B --source S --list LIST --out DIR --image TARGET FILE...
imports.py census --build B --source S --list LIST --out DIR --image TARGET FILE...

For each image (TARGET of the Ninja build B, FILE its linked file) the image's link command runs
again into DIR with a linker map, which names the objects in the image (own objects, archive
members, pinned dependencies' objects, the toolchain's). `nm` gives the symbols the image leaves
undefined and those each object references. The sources each own and pinned object compiles (its
translation unit and headers, from Ninja's deps log) are read as C++ tokens (`lex`): a `file`
line's path, or a path under it, may be spelled in a string literal only by its owner sources
(`spells`), and an initializer (a constructor attribute, an init section's name) only by an `init`
line's owners (`initializers`). check prints a FAIL line per unclassified symbol, per door
reference, per path, per initializer and per definition outside its owners (a `defines` line: a
function detent_cli befriends to read a private word is defined only by its owner object), a PASS
line per image, and exits 1 on
any FAIL;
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
            bare[bare.index("(") + 1 : bare.rindex(")")]
            .replace("(", "<")
            .replace(")", ">")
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


def undefined(
    path: Path, dynamic: bool = False, defined: bool = False
) -> dict[str, set[str]]:
    """Undefined symbols of an object, an image or each archive member, by member ("" else); with
    DEFINED, the external symbols each defines instead (weak ones too)."""
    flags = (["-g", "-U" if DARWIN else "--defined-only"]) if defined else ["-u"]
    command = ["nm", *flags] + (["-D"] if dynamic else []) + [str(path)]
    out: dict[str, set[str]] = defaultdict(set)
    member = ""
    for text in run(*command).splitlines():
        line = text.strip()
        if not line:
            continue
        header = re.match(
            r"^(?:.*\()?([^()\s]+)\)?:$", line
        )  # `lib.a(member.o):` or `member.o:`
        if header:
            member = header.group(1)
            continue
        out[member].add(line.split()[-1])
    return out


def link_command(build: Path, target: str) -> list[str]:
    lines = (
        run("ninja", "-C", str(build), "-t", "commands", target).strip().splitlines()
    )
    if not lines:
        raise Setup(f"ninja has no commands for {target}")
    words = shlex.split(lines[-1])
    compilers = [
        i
        for i, word in enumerate(words)
        if re.search(r"(clang\+\+|g\+\+|c\+\+)(-[\d.]+)?$", word)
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
        (
            f"{owner}{direct.group(1)}:{direct.group(2)}"
            if direct
            else f"{owner}{relative}"
        ),
        file,
        member,
    )


STRING = re.compile(r"(u8|u|U|L)?(R)?\"")
IDENTIFIER = re.compile(r"[A-Za-z_$][A-Za-z0-9_$]*")
NUMBER = re.compile(r"\.?[0-9](?:[eEpP][+-]|'[0-9A-Za-z_]|[0-9A-Za-z_.])*")
ESCAPES = {
    "n": "\n",
    "t": "\t",
    "r": "\r",
    "a": "\a",
    "b": "\b",
    "f": "\f",
    "v": "\v",
    "e": "\x1b",
}
INCLUDE = re.compile(r"#\s*(?:include|include_next|import)\b[^\n]*")


def unescape(body: str) -> str:
    """A string literal's characters as the compiler reads its escapes."""
    out, i = [], 0
    while i < len(body):
        if body[i] != "\\" or i + 1 == len(body):
            out.append(body[i])
            i += 1
            continue
        escape = body[i + 1]
        octal = re.match(r"[0-7]{1,3}", body[i + 1 :])
        hexadecimal = re.match(r"x([0-9A-Fa-f]+)", body[i + 1 :])
        universal = re.match(r"u([0-9A-Fa-f]{4})|U([0-9A-Fa-f]{8})", body[i + 1 :])
        if octal:
            out.append(chr(int(octal.group(0), 8)))
            i += 1 + len(octal.group(0))
        elif hexadecimal:
            out.append(chr(min(int(hexadecimal.group(1), 16), 0x10FFFF)))
            i += 1 + len(hexadecimal.group(0))
        elif universal:
            out.append(
                chr(min(int(universal.group(1) or universal.group(2), 16), 0x10FFFF))
            )
            i += 1 + len(universal.group(0))
        else:
            out.append(ESCAPES.get(escape, escape))
            i += 2
    return "".join(out)


def lex(text: str) -> tuple[list[str], list[str]]:
    """TEXT's string literals, adjacent ones joined as the compiler joins them, and its other tokens
    (identifiers and punctuators; `[[` and `]]` whole). Comments, character literals, numbers and
    `#include` header names are skipped; a `#define` line's tokens are read as code."""
    text = text.replace("\\\r\n", "").replace("\\\n", "")
    literals: list[str] = []
    tokens: list[str] = []
    joining, line_start, i, size = False, True, 0, len(text)
    while i < size:
        c = text[i]
        if c == "\n":
            line_start, i = True, i + 1
            continue
        if c in " \t\r\f\v":
            i += 1
            continue
        if text.startswith("//", i):
            end = text.find("\n", i)
            i = size if end < 0 else end
            continue
        if text.startswith("/*", i):
            end = text.find("*/", i + 2)
            i = size if end < 0 else end + 2
            continue
        include = INCLUDE.match(text, i) if line_start and c == "#" else None
        line_start = False
        if include:
            i = include.end()
            continue
        # Every identifier before i is read whole, so a quote here starts a literal (`return"..."`).
        string = STRING.match(text, i)
        if string:
            start = string.end()
            if string.group(2):  # R"delimiter(...)delimiter"
                opening = text.find("(", start)
                delimiter = text[start:opening] if opening >= 0 else ""
                close = (
                    text.find(")" + delimiter + '"', opening) if opening >= 0 else -1
                )
                body = text[opening + 1 : close] if close >= 0 else text[start:]
                i = close + len(delimiter) + 2 if close >= 0 else size
            else:
                j = start
                while j < size and text[j] not in '"\n':
                    j += 2 if text[j] == "\\" else 1
                body, i = unescape(text[start:j]), j + 1
            if joining:
                literals[-1] += body
            else:
                literals.append(body)
            joining = True
            continue
        joining = False
        if c == "'":  # a character literal: one character, a name built from them is C2
            j = i + 1
            while j < size and text[j] not in "'\n":
                j += 2 if text[j] == "\\" else 1
            i = j + 1
            continue
        if c.isdigit() or (c == "." and text[i + 1 : i + 2].isdigit()):
            i = NUMBER.match(text, i).end()
            continue
        identifier = IDENTIFIER.match(text, i)
        if identifier:
            word = identifier.group(0)
            i = identifier.end()
            if word in ("u8", "u", "U", "L") and text[i : i + 1] == "'":
                continue
            tokens.append(word)
            continue
        width = 2 if text.startswith(("[[", "]]"), i) else 1
        tokens.append(text[i : i + width])
        i += width
    return literals, tokens


def path_pattern(path: str) -> re.Pattern[str]:
    """What spells PATH (absolute: `/proc`) or a path under it in a literal (`literal_spells` reads
    it as a C string with its separators collapsed): its words before a `/` or the literal's end,
    after no identifier character, or at any offset when the words end in a /proc entry (`self`,
    `thread-self`, a pid, a `%` format) or in /dev's `fd`, `stdin` or `tty`. So
    `"/proc/self/environ"`, a bare `"proc"` (`path("/") / "proc"`), `"xproc/self/environ"` and
    `"--proc/self/environ"` (each read from an offset), `"/dev/../proc"`, `"xdev/fd"`; not
    `"/process"`, `"sys/proc.h"` or `"myproc/selfie"`."""
    words = re.escape(path.strip("/"))
    bounded = r"(?<![A-Za-z0-9_$])" + words + r"(?=/|$)"
    if path == "/proc":
        anywhere = words + r"/(?:self|thread-self|[0-9]+|%[A-Za-z]*)(?=/|$)"
    elif path.startswith("/dev/") and path.rsplit("/", 1)[-1] in ("fd", "stdin", "tty"):
        anywhere = words + r"(?=/|$)"
    else:
        return re.compile(bounded)
    return re.compile(f"{bounded}|{anywhere}")


def path_text(literal: str) -> list[str]:
    """LITERAL as the C strings a call reads from it: each NUL ends one (`"/proc\\0"` is `/proc`),
    and `//` and `/./` are one `/`. Each is read as written and with every `NAME/..` folded: the
    kernel folds `..` after a symlink's target (`/dev/fd/..` is `/proc/self`), so both stay."""
    pieces = []
    for piece in literal.split("\0"):
        piece = re.sub(r"(?:^|(?<=/))\.(?:/|$)", "", re.sub(r"/+", "/", piece))
        pieces.append(piece)
        while True:
            folded = re.sub(
                r"(?:^|(?<=/))(?!\.\.(?:/|$))[^/]+/\.\.(?:/|$)", "", piece, count=1
            )
            if folded == piece:
                break
            piece = folded
        if piece != pieces[-1]:
            pieces.append(piece)
    return pieces


def literal_spells(pattern: re.Pattern[str], literal: str) -> bool:
    return any(pattern.search(piece) for piece in path_text(literal))


def spells(path: str, source: str) -> bool:
    """Whether SOURCE's string literals spell PATH or a path under it (`path_pattern`)."""
    pattern = path_pattern(path)
    return any(literal_spells(pattern, literal) for literal in lex(source)[0])


# An initializer that takes the runtime's argc, argv and envp: a constructor attribute (any
# `constructor` token: in __attribute__((...)), [[gnu::constructor]] or a macro's argument), or an init
# section named in a literal, by its name or by Mach-O's section type (`"__DATA,__any,mod_init_funcs"`).
CONSTRUCTOR = {"constructor", "__constructor__"}
INIT_SECTION = re.compile(
    r"(?<![A-Za-z0-9_$])(?:\.preinit_array|\.init_array|\.ctors|\.init|(?:__)?mod_init_funcs?)(?![A-Za-z0-9_$])"
)


def initializers(source: str) -> set[str]:
    """The initializers SOURCE spells: `constructor`, and each init section name in a literal."""
    literals, tokens = lex(source)
    found = {"constructor" for token in tokens if token in CONSTRUCTOR}
    for literal in literals:
        found |= {match.group(0) for match in INIT_SECTION.finditer(literal)}
    return found


class Sources:
    """The files each object of the build compiles: Ninja's deps log (its translation unit and every
    header the compiler read), an archive member's through the archive's inputs. A file's name is
    its path in the checkout, `DEP@PIN/PATH` in a pinned dependency's sources, `build:PATH` for a
    generated one; a file outside them (the toolchain's and the platform's headers) has none (C4)."""

    def __init__(self, build: Path, source: Path, pins: Pins) -> None:
        self.build, self.source, self.pins = build, source.resolve(), pins
        self.deps: dict[Path, list[Path]] = {}
        current: Path | None = None
        for line in run("ninja", "-C", str(build), "-t", "deps").splitlines():
            if not line.strip():
                current = None
            elif not line.startswith(" "):
                target = line.split(": #deps", 1)[0]
                current = (build / target).resolve()
                self.deps[current] = []
            elif current is not None:
                self.deps[current].append((build / line.strip()).resolve())
        self.inputs: dict[Path, list[Path]] = {}
        self.read: dict[Path, tuple[set[str], set[str]]] = {}

    def of(self, path: Path, member: str) -> list[Path]:
        objects = [path.resolve()]
        if member:
            if path not in self.inputs:
                relative = str(path.resolve().relative_to(self.build.resolve()))
                listed = run("ninja", "-C", str(self.build), "-t", "query", relative)
                self.inputs[path] = [
                    (self.build / word).resolve()
                    for word in re.findall(
                        r"^\s{4}(\S+\.o(?:bj)?)$", listed, re.MULTILINE
                    )
                ]
            objects = [o for o in self.inputs[path] if o.name == member]
        files = [file for o in objects for file in self.deps.get(o, [])]
        if not files:
            raise Setup(
                f"{path}{f'({member})' if member else ''}: Ninja's deps log has no sources for it"
            )
        return files

    def name(self, file: Path) -> str | None:
        build = self.build.resolve()
        if file.is_relative_to(build):
            relative = file.relative_to(build)
            dependency = re.match(r"^_deps/([^/]+?)-src/(.+)$", str(relative))
            if dependency:
                return f"{self.pins.of(dependency.group(1))}/{dependency.group(2)}"
            return f"build:{relative}"
        if file.is_relative_to(self.source):
            return str(file.relative_to(self.source))
        return None

    def spelled(self, file: Path, paths: list[str]) -> tuple[set[str], set[str]]:
        """(the list's paths FILE spells, the initializers it spells), read once per file."""
        if file not in self.read:
            try:
                text = file.read_text(errors="replace")
            except OSError as error:
                raise Setup(f"{file}: {error}") from error
            literals, _ = lex(text)
            patterns = [(path, path_pattern(path)) for path in paths]
            self.read[file] = (
                {
                    path
                    for path, pattern in patterns
                    if any(literal_spells(pattern, lit) for lit in literals)
                },
                initializers(text),
            )
        return self.read[file]


class List:
    """LIST's lines: `c NAME`, `c++ NAME` (each a symbol that is no door), `door NAME OWNER...`,
    `file PATH OWNER...` (a path only its owner sources spell, `spells`), `init NAME OWNER...` (an
    initializer only its owner sources spell, `initializers`) and `defines NAME OWNER...` (a symbol
    only its owner objects define; a NAME ending in `::` is every symbol under it)."""

    def __init__(self, path: Path) -> None:
        self.kinds: dict[str, str] = {}
        self.owners: dict[str, set[str]] = {}
        self.files: dict[str, set[str]] = {}
        self.inits: dict[str, set[str]] = {}
        self.defines: dict[str, set[str]] = {}
        for number, text in enumerate(path.read_text().splitlines(), 1):
            line = text.split("#", 1)[0].strip()
            if not line:
                continue
            kind, _, rest = line.partition(" ")
            if kind in ("door", "file", "init", "defines") and rest:
                name, *owners = rest.split()
                if kind == "door":
                    self.owners[name] = set(owners)
                elif kind == "defines":
                    self.defines[name] = set(owners)
                elif kind == "init":
                    self.inits[name] = set(owners)
                elif not name.startswith("/"):
                    raise Setup(
                        f"{path.name}:{number}: a file line names an absolute path: {line}"
                    )
                else:
                    self.files[name] = set(owners)
            elif kind not in ("c", "c++") or not rest:
                raise Setup(
                    f"{path.name}:{number}: not `c NAME`, `c++ NAME`, `door NAME OWNER...`, "
                    f"`file PATH OWNER...`, `init NAME OWNER...` or `defines NAME OWNER...`: {line}"
                )
            else:
                name = rest.strip()
            key = f"{kind} {name}" if kind in ("file", "init", "defines") else name
            if key in self.kinds:
                raise Setup(f"{path.name}:{number}: {name} is listed twice")
            self.kinds[key] = kind


def defines_line(defines: dict[str, set[str]], name: str) -> str | None:
    """The `defines` line NAME falls under: its own, or the longest `PREFIX::` it starts with."""
    if name in defines:
        return name
    under = [line for line in defines if line.endswith("::") and name.startswith(line)]
    return max(under, key=len) if under else None


def mangled_hint(line: str) -> str:
    """What a raw symbol under LINE holds: a C name itself, a C++ one its first name's `<len><name>`."""
    first = line.split("::", 1)[0]
    return f"{len(first)}{first}" if "::" in line else first


class Check:
    """The list against each image of one build; census keeps what the list lacks."""

    def __init__(
        self, build: Path, out: Path, listed: List, pins: Pins, sources: Sources
    ) -> None:
        self.build, self.out, self.listed, self.pins, self.sources = (
            build,
            out,
            listed,
            pins,
            sources,
        )
        self.names = Names()
        self.missing: dict[str, set[str]] = defaultdict(set)
        self.references: dict[str, set[str]] = defaultdict(set)
        self.archives: dict[Path, dict[str, set[str]]] = {}
        self.definitions: dict[Path, dict[str, set[str]]] = {}

    def spelled(
        self, image: str, key: str, path: Path, member: str, seen: set[tuple[str, str]]
    ) -> int:
        """FAIL lines for the paths and initializers the object's sources spell outside their owners,
        once per image and source."""
        failures = 0
        paths = sorted(self.listed.files)
        for file in self.sources.of(path, member):
            source = self.sources.name(file)
            if source is None:
                continue
            files, inits = self.sources.spelled(file, paths)
            for kind, names, owners in (
                ("file", files, self.listed.files),
                ("init", inits, self.listed.inits),
            ):
                for name in sorted(names):
                    if (
                        source in owners.get(name, ())
                        or (kind, f"{name} {source}") in seen
                    ):
                        continue
                    seen.add((kind, f"{name} {source}"))
                    print(
                        f"FAIL imports {image}: {kind} {name} spelled by {source} (in {key}), not its owner"
                    )
                    self.missing[f"{kind} {name}"].add(source)
                    failures += 1
        return failures

    def defined(self, image: str, key: str, path: Path, member: str) -> int:
        """FAIL lines for the symbols the object defines under a `defines` line it does not own."""
        defines = self.listed.defines
        if not defines:
            return 0
        if path not in self.definitions:
            self.definitions[path] = undefined(path, defined=True)
        hints = {mangled_hint(line) for line in defines}
        raws = {
            raw
            for raw in self.definitions[path].get(member, set())
            if Names.plain(raw) in hints
            or any(hint in raw for hint in hints if hint[0].isdigit())
        }
        failures = 0
        for name in sorted(set(self.names(raws).values())):
            line = defines_line(defines, name)
            if line is None or key in defines[line]:
                continue
            print(f"FAIL imports {image}: defines {name} by {key}, not its owner")
            self.missing[f"defines {line}"].add(key)
            failures += 1
        return failures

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
        raws = {
            raw
            for symbols in undefined(file, dynamic=not DARWIN).values()
            for raw in symbols
        }
        imports = self.names(raws)
        for raw, name in sorted(imports.items(), key=lambda item: item[1]):
            if name not in self.listed.kinds:
                print(f"FAIL imports {image}: unclassified {name} ({raw})")
                self.missing["c" if name == Names.plain(raw) else "c++"].add(name)
                failures += 1
        imported = set(imports.values())
        owners = self.listed.owners
        seen: set[tuple[str, str]] = set()
        for entry in entries:
            named = object_key(self.build, entry, self.pins)
            if named is None:
                continue
            key, path, member = named
            if not key.startswith("toolchain:"):
                failures += self.spelled(image, key, path, member, seen)
            if path not in self.archives:
                self.archives[path] = undefined(path)
            failures += self.defined(image, key, path, member)
            for name in self.names(self.archives[path].get(member, set())).values():
                if name in imported or name in owners:
                    self.references[name].add(key)
                if name in owners and key not in owners[name]:
                    print(
                        f"FAIL imports {image}: door {name} referenced by {key}, not its owner"
                    )
                    self.missing[f"door {name}"].add(key)
                    failures += 1
        if not failures:
            doors = (
                " ".join(sorted(name for name in imported if name in owners)) or "none"
            )
            print(
                f"PASS imports {image}: {len(raws)} undefined symbols classified, "
                f"{len(entries)} objects, doors {doors}"
            )
        return failures

    def census(self) -> None:
        for kind in ("c", "c++"):
            for name in sorted(self.missing.get(kind, ())):
                print(f"CENSUS {kind} {name}")
        for door in sorted(
            key
            for key in self.missing
            if key.startswith(("door ", "file ", "init ", "defines "))
        ):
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
        build, pins = options.build.resolve(), Pins(options.source)
        check = Check(
            build, out, List(options.list), pins, Sources(build, options.source, pins)
        )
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

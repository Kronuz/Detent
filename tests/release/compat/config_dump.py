"""A4's effective configuration and operator inputs, by value (config_dump.sh runs it).

config_dump.py MODE DUMPER CORPUS ROOT GOLDEN HEAD_CORPUS NAME=VALUE... [--image ROLE=IMAGE]...
config_dump.py census --image ROLE=IMAGE... INPUTS_TXT
config_dump.py carry PREV_CORPUS HEAD_CORPUS
config_dump.py placeholders NAME=VALUE... -- VALUE...

ROOT holds the rendered corpus (full/, minimal/, rows/). Every dump set (each corpus file through
its loader, detent get's settings, and each role with no file) and every row of CORPUS/inputs.txt
runs through DUMPER; the run's values are written back as their @NAME@ placeholders. MODE:
  print   the dump sets' lines, then each row's KEYS and every line it changes (`row/ID: key=value`,
          `<absent>` for a line it removes); `record` writes them to GOLDEN instead
  check   every line of GOLDEN holds: a set's line unchanged, a row's dump equal to its base's
          lines overlaid with the row's
  later   check, for a later release's DUMPER: its inputs the table does not name are new, not gaps;
          and `carry`: HEAD_CORPUS keeps CORPUS's rows, exclusions and corpus keys
  carry   HEAD_CORPUS's table holds each row of PREV_CORPUS's (ID, BASE, INPUTS, KEYS among its own),
          each exclusion (as one, or as a row naming its input) and each key of each corpus file; a
          minimal/ file keeps exactly PREV's keys
  census  each IMAGE's own census (census_read.py), with no dumper: every line of it has a row or an
          exclusion in INPUTS_TXT (packaging/rpm/build.sh runs it on the RPM's binaries)
Each IMAGE is a built program of ROLE (authority, relay, agent, get) and carries the census of the
table it starts. Its lines must equal the dumper's `inputs ROLE`, so the table the dumper compiles
is the one the image runs, and coverage reads those lines (none when an image differs); a role with no
IMAGE is noted and read from the dumper. detent get's `env PATH` is its exec door's, no table entry: added to get's lines.
Every mode but `later` requires each row's KEYS to differ from its base and its role's minimal dump
(KEYS `-`: the row's dump equals its base's), and the table to name each input of the programs'
tables (the images' census, `inputs ROLE`), each daemon's logging variable (`check` and `record`: the getenv
calls in LOGGER_SOURCES, the pinned logger's and term_color's source directories, os.pathsep-separated),
each leaf key of the corpus and each key a strict loader's list accepts (input_observer), or exclude it
with a reason; an exclusion must name such an input. Dumps run with TZ=UTC0 unless a row sets it.
"""

from __future__ import annotations

import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parent))
import census_read

FILES = [  # the corpus files each dump set reads, in the golden's order, and their roles
    ("detent-authority.json", "authority"),
    ("detent-authority-voter.json", "authority"),
    ("detent-relay.json", "relay"),
    ("managed.json", "managed"),
    ("managed-pool.json", "managed"),
    ("producer.json", "producer"),
    ("detent-agent.json", "agent"),
    ("detent-agent-pool.json", "agent"),
]
ROLE_OF = dict(FILES)
MINIMAL = {
    "authority": "minimal/detent-authority.json",
    "relay": "minimal/detent-relay.json",
    "managed": "minimal/managed.json",
    "agent": "minimal/detent-agent.json",
    "get": "get:minimal/detent-agent.json",
    "set": "set:minimal/detent-agent.json",
    "producer": "minimal/producer.json",
}
# Each loader's corpus files.
LOADER_OF = {
    "detent-authority.json": "authority",
    "detent-authority-voter.json": "authority",
    "authority-secrets.json": "authority",
    "detent-relay.json": "relay",
    "relay-secrets.json": "relay",
    "managed.json": "managed",
    "managed-pool.json": "managed",
    "producer.json": "producer",
    "detent-agent.json": "agent",
    "detent-agent-pool.json": "agent",
}
KEYED = {"process.system_publisher": "SYSTEM_PUBLISHER"}
DAEMONS = ("authority", "relay", "agent")  # the roles that run the pinned logger
PROGRAMS = ("authority", "relay", "agent", "get")  # the roles an image is built for
EXEC_DOOR = {"get": {("env", "PATH")}}  # execvp's lookup of the agent get starts: operator.sh's launch record
KEY_ROLE = {"get": "agent", "set": "agent"}  # whose corpus a role's key exclusions name
ABSENT = "<absent>"
Lines = dict[str, str]

failures: list[str] = []


def fail(message: str) -> None:
    failures.append(f"FAIL config-effective: {message}")


class Row:
    def __init__(self, line: str) -> None:
        fields = [f.strip() for f in line.split(" | ")]
        if len(fields) != 5:
            raise SystemExit(f"FAIL config-effective: setup: inputs.txt: not ID | BASE | INPUTS | KEYS | SITE: {line}")
        self.id, self.base, inputs, keys, self.site = fields
        if "=" in self.id or ": " in self.id:
            raise SystemExit(f"FAIL config-effective: setup: inputs.txt: row id {self.id} holds '=' or ': '")
        self.tokens = inputs.split()
        self.keys = keys.split()
        self.unchanged = self.keys == ["-"]  # accepted, changes nothing: the dump equals its base's
        if self.unchanged:
            self.keys = []
        self.role = role_of(self.base)


def role_of(dump_set: str) -> str:
    if dump_set.startswith("none:"):
        return dump_set[5:]
    if dump_set.startswith(("get:", "set:")):
        return dump_set[:3]
    return ROLE_OF[dump_set.split("/", 1)[1]]


def read_table(path: Path) -> tuple[list[Row], dict[tuple[str, str, str], str]]:
    rows: list[Row] = []
    excluded: dict[tuple[str, str, str], str] = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        match = re.fullmatch(r"exclude (\w+) (flag|removed-flag|env|removed-env|key|command|positional) (\S+): (.+)", line)
        if line.startswith("exclude "):
            if not match:
                raise SystemExit(f"FAIL config-effective: setup: inputs.txt: bad exclusion: {line}")
            excluded[(match[1], match[2], match[3])] = match[4]
        else:
            rows.append(Row(line))
    ids = [row.id for row in rows]
    if len(set(ids)) != len(ids):
        raise SystemExit("FAIL config-effective: setup: inputs.txt: a row id repeats")
    return rows, excluded


class Dumper:
    def __init__(self, path: str, root: Path, values: list[tuple[str, str]]) -> None:
        self.path, self.root = path, root
        self.rendering = dict(values)
        # The values masked by key only: a number or a name another line may hold on some host.
        self.keyed = {key: self.rendering.get(name) for key, name in KEYED.items()}
        self.observed: dict[str, list[tuple[str, str, list[str], list[str]]]] = {}
        pairs = values + [(n + "_SHA256", hashlib.sha256(v.encode()).hexdigest()) for n, v in values if n.endswith("_TOKEN")]
        # Other numbers as a whole value; the system paths as a whole value or a leading directory; any
        # other text anywhere.
        pairs = [(n, v) for n, v in pairs if n not in KEYED.values()]
        whole = [(v, n) for n, v in pairs if v.isdigit() or n.startswith("SYSTEM_")]
        self.whole = dict(whole)
        self.prefixes = [(v + "/", n) for v, n in whole if n.startswith("SYSTEM_")]
        self.texts = sorted(((v, n) for n, v in pairs if v and (v, n) not in whole), key=lambda p: -len(p[0]))

    def render(self, text: str) -> str:
        return re.sub(r"@([A-Z0-9_]+)@", lambda m: self.rendering[m[1]], text)

    def placeholders(self, value: str, key: str = "") -> str:
        if key in KEYED:
            return f"@{KEYED[key]}@" if value == self.keyed[key] else value
        if value in self.whole:
            return f"@{self.whole[value]}@"
        for prefix, name in self.prefixes:
            if value.startswith(prefix):
                return f"@{name}@/" + value[len(prefix):]
        for text, name in self.texts:
            value = value.replace(text, f"@{name}@")
        return value

    def run(self, role: str, file: Path | None, args: list[str], env: dict[str, str]) -> tuple[Lines | None, str]:
        command = [self.path, role]
        if role == "managed":  # detent-agent's arguments, the file as an operator names it
            command += ["-", "--managed", str(file), *args]
        elif role == "producer":  # detent set's arguments, the credential named as an operator names it
            command += ["-", *args]
            env = {"DETENT_PRODUCER_CONFIG": str(file), **env}
        else:
            command += [str(file) if file else "-", *args]
        # A clean environment: no DETENT_* variable, the default directories under ROOT and the dumper's
        # host (D4) rooted at ROOT/system; the cwd is ROOT (a relative path resolves under it).
        environment = {
            "RELEASE_DUMP_ROOT": str(self.root / "system"),
            "PATH": "/usr/bin:/bin",
            "HOME": str(self.root / "home"),
            "XDG_RUNTIME_DIR": str(self.root / "run"),
            "XDG_STATE_HOME": str(self.root / "state"),
            "TZ": "UTC0",  # the logger's timestamps in one zone on every host
        }
        environment.update(env)
        done = subprocess.run(command, env=environment, cwd=self.root, capture_output=True, text=True, check=False)
        if done.returncode != 0:
            return None, done.stderr.strip() or f"exit {done.returncode}"
        lines: Lines = {}
        for line in done.stdout.splitlines():
            if line.startswith("observe\t"):
                kind, scope, accepted, present = (line.split("\t") + ["", ""])[1:5]
                self.observed.setdefault(role, []).append((kind, scope, accepted.split(","), present.split(",")))
                continue
            key, _, value = line.partition("=")
            lines[key] = self.placeholders(value, key)
        return lines, ""

    def inputs(self, role: str) -> set[tuple[str, str]]:
        done = subprocess.run([self.path, "inputs", role], capture_output=True, text=True, check=False)
        if done.returncode != 0:
            raise SystemExit(f"FAIL config-effective: setup: {self.path} inputs {role}: {done.stderr.strip()}")
        return {tuple(line.split(" ", 1)) for line in done.stdout.splitlines()}  # type: ignore[misc]


def dump_sets(root: Path) -> list[tuple[str, str, Path | None]]:
    sets: list[tuple[str, str, Path | None]] = []
    for group in ("full", "minimal"):
        for name, role in FILES:
            if (root / group / name).is_file():
                sets.append((f"{group}/{name}", role, root / group / name))
        if (root / group / "detent-agent.json").is_file():
            sets.append((f"get:{group}/detent-agent.json", "get", root / group / "detent-agent.json"))
            sets.append((f"set:{group}/detent-agent.json", "set", root / group / "detent-agent.json"))
    return sets + [("none:agent", "agent", None), ("none:get", "get", None), ("none:set", "set", None)]


def set_path(document: Any, path: str, value: Any) -> None:
    parts = re.findall(r"\[\d+\]|[^.\[\]]+", path)
    for part in parts[:-1]:
        document = document[int(part[1:-1])] if part.startswith("[") else document[part]
    last = parts[-1]
    if last.startswith("["):
        document[int(last[1:-1])] = value
    else:
        document[last] = value


def run_row(dumper: Dumper, row: Row) -> tuple[Lines | None, str]:
    root = dumper.root
    file = None if row.base.startswith("none:") else root / row.base.removeprefix("get:").removeprefix("set:")
    args: list[str] = []
    env: dict[str, str] = {}
    edits: list[tuple[Path, str, Any]] = []
    placed: list[Path] = []
    for token in row.tokens:
        if token.startswith("env:"):
            name, _, value = token[4:].partition("=")
            env[name] = dumper.render(value)
        elif token.startswith("key:"):
            name, rest = token[4:].split(":", 1)
            path, _, value = rest.partition("=")
            if file is None:
                raise SystemExit(f"FAIL config-effective: setup: row {row.id}: a key edit needs a corpus base")
            edits.append((file.parent / name, path, json.loads(dumper.render(value))))
        elif token.startswith("place:"):
            source, directory = token[6:].split(":", 1)
            placed.append(Path(dumper.render(directory)) / Path(source).name)
            placed[-1].parent.mkdir(mode=0o700, parents=True, exist_ok=True)
            shutil.copyfile(root / source, placed[-1])
            placed[-1].chmod(0o600)
        else:
            args.append(dumper.render(token))
    saved = {path: path.read_bytes() for path, _, _ in edits}
    try:
        for path, where, value in edits:
            document = json.loads(path.read_text(encoding="utf-8"))
            set_path(document, where, value)
            path.write_text(json.dumps(document), encoding="utf-8")
            path.chmod(0o600)
        return dumper.run(row.role, None if placed else file, args, env)
    finally:
        for path, data in saved.items():
            path.write_bytes(data)
            path.chmod(0o600)
        for path in placed:
            path.unlink()


def row_lines(row: Row, dump: Lines, base: Lines) -> Lines:
    """The row's KEYS and every line its dump changes from its base's; <absent> for a removed one."""
    if row.unchanged:
        return {"-": "unchanged"}
    out = {k: v for k, v in dump.items() if k in row.keys or base.get(k) != v}
    out.update({k: ABSENT for k in base if k not in dump})
    return out


def check_row_changes(row: Row, dump: Lines, sets: dict[str, Lines]) -> None:
    """Each KEYS line differs from the base's and the role's minimal dump: no row is checked by name.
    A KEYS `-` row's dump is its base's, line for line."""
    if row.unchanged:
        base = sets.get(row.base, {})
        for key in sorted(set(base) | set(dump)):
            if dump.get(key, ABSENT) != base.get(key, ABSENT):
                fail(f"row {row.id} ({' '.join(row.tokens)}): accepted with no effect, yet {key}: "
                     f"{base.get(key, ABSENT)} became {dump.get(key, ABSENT)}")
        return
    references = [row.base] + ([MINIMAL[row.role]] if MINIMAL[row.role] != row.base else [])
    for key in row.keys:
        if key not in dump or dump[key] == ABSENT:
            fail(f"row {row.id}: {key} is not in its dump")
            continue
        for reference in references:
            if sets.get(reference, {}).get(key) == dump[key]:
                fail(f"row {row.id}: {key}={dump[key]}, as in {reference}: the row does not change it")


def flags_of(row: Row) -> set[tuple[str, str]]:
    out: set[tuple[str, str]] = set()
    for token in row.tokens:
        if token.startswith("env:"):
            out.add(("env", token[4:].split("=", 1)[0]))
        elif token.startswith("-"):
            out.add(("flag", token[: token.index("=") + 1] if "=" in token else token))
    return out


def leaf_paths(value: Any, prefix: str = "") -> list[str]:
    if isinstance(value, dict):
        return [p for k, v in value.items() for p in leaf_paths(v, f"{prefix}.{k}" if prefix else k)]
    if isinstance(value, list) and value and all(isinstance(v, dict) for v in value):
        return sorted({p for v in value for p in leaf_paths(v, prefix + "[]")})
    return [prefix]


def key_names(value: Any) -> set[str]:
    if isinstance(value, dict):
        return set(value) | {n for v in value.values() for n in key_names(v)}
    if isinstance(value, list):
        return {n for v in value for n in key_names(v)}
    return set()


def template(path: Path) -> Any:
    """A corpus template with each unquoted @NAME@ read as 0, enough for its keys."""
    return json.loads(re.sub(r"(?<!\")@[A-Z0-9_]+@(?!\")", "0", path.read_text(encoding="utf-8")))


def images_of(argv: list[str]) -> tuple[list[tuple[str, Path]], list[str]]:
    """ARGV's `--image ROLE=IMAGE` pairs, and the rest of it."""
    images: list[tuple[str, Path]] = []
    rest: list[str] = []
    words = iter(argv)
    for word in words:
        if word != "--image":
            rest.append(word)
            continue
        role, _, path = next(words, "").partition("=")
        if role not in PROGRAMS or not path:
            raise SystemExit(f"FAIL config-effective: setup: --image takes ROLE=IMAGE, ROLE one of {' '.join(PROGRAMS)}")
        images.append((role, Path(path)))
    return images, rest


def image_census(role: str, image: Path) -> set[tuple[str, str]] | None:
    """IMAGE's own census; a FAIL for an image that holds none or a malformed one."""
    try:
        return census_read.census(str(image))[1]
    except (census_read.CensusError, OSError) as error:
        held = census_read.holding(str(image)) if image.is_file() else []
        fail(f"census: {image.name} ({role}): {error} (a record's text is in {held or 'no section'})")
        return None


def uncovered(role: str, listed: set[tuple[str, str]], rows: list[Row],
              excluded: dict[tuple[str, str, str], str]) -> int:
    """Each input of LISTED has a row of ROLE's or an exclusion; how many there are."""
    named = {f for row in rows if row.role == role for f in flags_of(row)}
    for kind, name in sorted(listed):
        if (kind, name) not in named and (role, kind, name) not in excluded:
            fail(f"coverage: {role}'s {kind} {name} has no row in inputs.txt and no exclusion")
    return len(listed)


def census_inputs(dumper: Dumper, images: list[tuple[str, Path]]) -> dict[str, set[tuple[str, str]]] | None:
    """Each role's table lines: the census of the role's images, each equal to the dumper's `inputs ROLE`.
    None when an image's differs or is missing: the FAIL lines say how, and coverage has no table to read."""
    listed: dict[str, set[tuple[str, str]]] = {}
    before = len(failures)
    for role in (*PROGRAMS, "set"):
        table = dumper.inputs(role)
        listed[role] = set(table)
        mine = [image for image_role, image in images if image_role == role]
        if role in PROGRAMS and not mine:
            print(f"NOTE config-effective: census: no image of {role} is given: the dumper's {role} table is read")
        for image in mine:
            lines = image_census(role, image)
            if lines is None:
                continue
            for kind, name in sorted(lines - table):
                fail(f"census: {image.name} has {kind} {name}; the dumper's {role} table has not")
            for kind, name in sorted(table - lines):
                fail(f"census: the dumper's {role} table has {kind} {name}; {image.name} has not")
            if role == "agent":  # set's table is one the agent's hands its words to: its lines are the image's
                for kind, name in sorted(dumper.inputs("set") - lines):
                    fail(f"census: the dumper's set table has {kind} {name}; {image.name} has not")
        listed[role] |= EXEC_DOOR.get(role, set())
    return listed if len(failures) == before else None


def census_only(images: list[tuple[str, Path]], table: Path) -> int:
    """`census`: each image's own lines against the table, with no dumper."""
    rows, excluded = read_table(table)
    if not images:
        raise SystemExit("FAIL config-effective: setup: census needs an --image ROLE=IMAGE")
    done: list[str] = []
    for role, image in images:
        lines = image_census(role, image)
        if lines is not None:
            done.append(f"{image.name} {uncovered(role, lines | EXEC_DOOR.get(role, set()), rows, excluded)}")
    if failures:
        print("\n".join(failures))
        return 1
    print(f"PASS config-effective: census: every input of each image's own table is named in {table.name}: "
          f"{', '.join(done)}")
    return 0


def coverage(dumper: Dumper, corpus: Path, rows: list[Row], excluded: dict[tuple[str, str, str], str],
             logger: set[str], images: list[tuple[str, Path]]) -> int:
    """The table against the programs' own lists: the images' census, the logger's reads and the loaders' keys."""
    covered = 0
    listed = census_inputs(dumper, images)
    if listed is None:
        return 0
    for role in (*PROGRAMS, "set"):
        listed[role] |= {("env", name) for name in logger} if role in DAEMONS else set()
        covered += uncovered(role, listed[role], rows, excluded)
    rows_keys = {(LOADER_OF[t[4:].split(":", 1)[0]], re.sub(r"\[\d+\]", "[]", t[4:].split(":", 1)[1].split("=", 1)[0]))
                 for row in rows for t in row.tokens if t.startswith("key:")}
    leaves: dict[str, set[str]] = {}
    for path in sorted(corpus.glob("*.json")):
        loader = LOADER_OF.get(path.name)
        if loader is None:
            fail(f"coverage: {path.name} has no loader in config_dump.py")
            continue
        for leaf in leaf_paths(template(path)):
            leaves.setdefault(loader, set()).add(leaf)
            if (loader, leaf) not in rows_keys and (loader, "key", leaf) not in excluded:
                fail(f"coverage: {path.name}'s key {leaf} has no row in inputs.txt and no exclusion")
            covered += 1
    # Each list a loader runs on (by its names: one object kind each), against the members the corpus gave it.
    lists: dict[tuple[str, tuple[str, ...]], tuple[str, set[str]]] = {}
    for role in ("authority", "relay", "managed", "producer", "agent"):
        for kind, scope, accepted, present in dumper.observed.get(role, []):
            if kind == "key":
                entry = lists.setdefault((role, tuple(sorted(accepted))), (scope, set()))
                entry[1].update(present)
        if not any(r == role for r, _ in lists):
            fail(f"coverage: the {role} loader reported no key list")
    for (role, accepted), (scope, present) in sorted(lists.items()):
        for name in sorted(set(accepted) - present):
            fail(f"coverage: the {role} loader's list at {scope or '(top level)'} accepts {name}, which no corpus file holds")
    for (role, kind, name), reason in sorted(excluded.items()):
        known = (kind, name) in listed.get(role, set()) if kind != "key" else \
            name in leaves.get(KEY_ROLE.get(role, role), set())
        if not known:
            fail(f"coverage: exclude {role} {kind} {name} names no input the {role} parsers accept ({reason})")
    return covered


def logger_reads() -> set[str]:
    """The getenv names of the pinned logger's sources: LOGGER_SOURCES, a harness input
    (tests/CMakeLists.txt sets it), so each failure here is a setup one."""
    sources = [Path(d) for d in os.environ.get("LOGGER_SOURCES", "").split(os.pathsep) if d]
    if not sources:
        raise SystemExit("FAIL config-effective: setup: LOGGER_SOURCES names no logger source directory")
    read: set[str] = set()
    for directory in sources:
        if not directory.is_dir():
            raise SystemExit(f"FAIL config-effective: setup: LOGGER_SOURCES names {directory}, not a directory")
        for path in sorted(directory.iterdir()):
            if path.suffix in (".h", ".hh", ".cc"):
                read |= set(re.findall(r'getenv\("(\w+)"\)', path.read_text(encoding="utf-8")))
    if not read:
        raise SystemExit(f"FAIL config-effective: setup: no getenv call in LOGGER_SOURCES {os.pathsep.join(map(str, sources))}")
    return read


def carry(prev: Path, head: Path) -> None:
    """HEAD's table and corpus keep PREV's: each row, each exclusion, each corpus key (D9, release to release)."""
    prev_rows, prev_excluded = read_table(prev / "inputs.txt")
    head_rows, head_excluded = read_table(head / "inputs.txt")
    by_id = {row.id: row for row in head_rows}
    for row in prev_rows:
        now = by_id.get(row.id)
        if now is None:
            fail(f"carry: row {row.id} ({' '.join(row.tokens)}) is gone from HEAD's inputs.txt")
        elif (now.base, now.tokens, now.unchanged) != (row.base, row.tokens, row.unchanged) or not set(row.keys) <= set(now.keys):
            fail(f"carry: row {row.id} changed: {row.base} | {' '.join(row.tokens)} | {' '.join(row.keys) or '-'} became "
                 f"{now.base} | {' '.join(now.tokens)} | {' '.join(now.keys) or '-'}")
    for (role, kind, name) in sorted(prev_excluded):
        held = (role, kind, name) in head_excluded or any(
            row.role == role and ((kind, name) in flags_of(row) or
                                  (kind == "key" and any(t.startswith("key:") and t.split(":", 2)[2].split("=", 1)[0] == name
                                                         for t in row.tokens)))
            for row in head_rows)
        if not held:
            fail(f"carry: exclude {role} {kind} {name} is gone from HEAD's inputs.txt, and no row names it")
    for path in sorted(prev.glob("**/*.json")):
        relative = path.relative_to(prev)
        other = head / relative
        if not other.is_file():
            fail(f"carry: corpus file {relative} is gone from HEAD")
            continue
        before, after = set(leaf_paths(template(path))), set(leaf_paths(template(other)))
        for leaf in sorted(before - after):
            fail(f"carry: corpus file {relative} lost key {leaf}")
        if relative.parts[0] == "minimal":  # required keys only: a new one would hide the default it sets
            for leaf in sorted(after - before):
                fail(f"carry: corpus file {relative} gained key {leaf}; minimal/ keeps PREV's keys")


def read_golden(path: Path) -> tuple[dict[str, Lines], dict[str, Lines]]:
    sets: dict[str, Lines] = {}
    rows: dict[str, Lines] = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        where, _, rest = line.partition(": ")
        key, _, value = rest.partition("=")
        target = rows if where.startswith("row/") else sets
        target.setdefault(where.removeprefix("row/"), {})[key] = value
    return sets, rows


def main(argv: list[str]) -> int:
    if argv[0] == "carry":
        carry(Path(argv[1]), Path(argv[2]))
        print("\n".join(failures) if failures else f"PASS config-effective: {argv[2]} keeps {argv[1]}'s table and corpus")
        return 1 if failures else 0
    if argv[0] == "placeholders":  # NAME=VALUE... -- [KEY=]VALUE...: each value as a dump line writes it back
        split = argv.index("--")
        dumper = Dumper("", Path("."), [tuple(a.split("=", 1)) for a in argv[1:split]])  # type: ignore[misc]
        for item in argv[split + 1:]:
            key, _, value = item.rpartition("=")
            print(f"{item} -> {dumper.placeholders(value, key)}")
        return 0
    images, argv = images_of(argv)
    if argv[0] == "census":
        return census_only(images, Path(argv[1]))
    mode, dumper_path, corpus, root, golden, head_corpus = argv[:6]
    logger = logger_reads() if mode in ("check", "record") else set()  # a setup failure, before any dump
    values = [tuple(a.split("=", 1)) for a in argv[6:]]
    dumper = Dumper(dumper_path, Path(root), values)  # type: ignore[arg-type]
    rows, excluded = read_table(Path(corpus) / "inputs.txt")
    if mode == "later":
        if not head_corpus:
            raise SystemExit("FAIL config-effective: setup: --later needs HEAD's corpus")
        carry(Path(corpus), Path(head_corpus))

    now: dict[str, Lines] = {}
    for name, role, file in dump_sets(dumper.root):
        lines, error = dumper.run(role, file, [], {})
        if lines is None:
            print(f"FAIL config-effective: {name} does not load: {error}")
            return 1
        now[name] = lines

    if mode in ("print", "record"):
        out: list[str] = [f"{name}: {k}={v}" for name, lines in now.items() for k, v in lines.items()]
        for row in rows:
            dump, error = run_row(dumper, row)
            if dump is None:
                fail(f"row {row.id} does not load: {error}")
                continue
            check_row_changes(row, dump, now)
            out += [f"row/{row.id}: {k}={v}" for k, v in row_lines(row, dump, now[row.base]).items()]
        covered = coverage(dumper, Path(corpus), rows, excluded, logger, images)
        if failures:
            print("\n".join(failures))
            return 1
        text = "\n".join(out) + "\n"
        if mode == "record":
            Path(golden).write_text(text, encoding="utf-8")
            print(f"PASS config-effective: recorded {golden}: {len(now)} dump sets, {len(rows)} rows, {covered} inputs named")
        else:
            sys.stdout.write(text)
        return 0

    then, then_rows = read_golden(Path(golden))
    added = 0
    for name, lines in then.items():
        for key, value in lines.items():
            if key not in now.get(name, {}):
                fail(f"{name}: {key}: dropped (was {value})")
            elif now[name][key] != value:
                fail(f"{name}: {key}: {value} became {now[name][key]}")
        for key in now.get(name, {}):
            if key not in lines:
                print(f"NOTE config-effective: {name}: {key}={now[name][key]} is new")
                added += 1
    table = {row.id: row for row in rows}
    for row_id in then_rows:
        if row_id not in table:
            fail(f"row {row_id} is recorded and inputs.txt has no such row")
    for row in rows:
        recorded = then_rows.get(row.id)
        if recorded is None:
            fail(f"row {row.id} is not recorded in {golden}")
            continue
        if row.unchanged != (recorded == {"-": "unchanged"}):
            fail(f"row {row.id}: KEYS and its recorded lines disagree on `-`")
            continue
        dump, error = run_row(dumper, row)
        if dump is None:
            fail(f"row {row.id} ({' '.join(row.tokens)}) does not load: {error}")
            continue
        if row.unchanged:
            check_row_changes(row, dump, now)
            continue
        check_row_changes(row, {**then.get(row.base, {}), **recorded}, then)
        expected = {**then.get(row.base, {}), **recorded}
        for key, value in expected.items():
            if value == ABSENT:
                if key in dump:
                    fail(f"row {row.id} ({' '.join(row.tokens)}): {key}={dump[key]}, recorded absent")
            elif key not in dump:
                fail(f"row {row.id} ({' '.join(row.tokens)}): {key}: dropped (was {value})")
            elif dump[key] != value:
                fail(f"row {row.id} ({' '.join(row.tokens)}): {key}: {value} became {dump[key]}")
    covered = 0 if mode == "later" else coverage(dumper, Path(corpus), rows, excluded, logger, images)
    if failures:
        print("\n".join(failures))
        return 1
    lines_checked = sum(len(lines) for lines in then.values())
    print(f"PASS config-effective: {lines_checked} effective values and {len(rows)} operator inputs by value as "
          f"recorded, {added} new; {covered} inputs named")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

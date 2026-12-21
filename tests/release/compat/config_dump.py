"""A4's effective configuration and operator inputs, by value (config_dump.sh runs it).

config_dump.py MODE DUMPER CORPUS ROOT GOLDEN SRC NAME=VALUE...

ROOT holds the rendered corpus (full/, minimal/, rows/). Every dump set (each corpus file through
its loader, detent get's settings, and each role with no file) and every row of CORPUS/inputs.txt
runs through DUMPER; the run's values are written back as their @NAME@ placeholders. MODE:
  print   the dump sets' lines, then each row's KEYS and every line it changes (`row/ID: key=value`,
          `<absent>` for a line it removes); `record` writes them to GOLDEN instead
  check   every line of GOLDEN holds: a set's line unchanged, a row's dump equal to its base's
          lines overlaid with the row's
  later   check, for a later release's DUMPER: its inputs the table does not name are new, not gaps
Every mode but `later` requires each row's KEYS to differ from its base and its role's minimal dump,
and the table to name each input the dumper lists, each leaf key of the corpus and each key the
loaders' field lists accept (or exclude it, with a reason).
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

FILES = [  # the corpus files each dump set reads, in the golden's order, and their roles
    ("detent-authority.json", "authority"),
    ("detent-authority-voter.json", "authority"),
    ("detent-relay.json", "relay"),
    ("managed.json", "managed"),
    ("managed-pool.json", "managed"),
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
}
# Each loader's corpus files and the sources whose field lists name its keys.
LOADER_OF = {
    "detent-authority.json": "authority",
    "detent-authority-voter.json": "authority",
    "authority-secrets.json": "authority",
    "detent-relay.json": "relay",
    "relay-secrets.json": "relay",
    "managed.json": "managed",
    "managed-pool.json": "managed",
    "detent-agent.json": "agent",
    "detent-agent-pool.json": "agent",
}
SOURCES = {
    "authority": ["src/detent_authority/service_options.cc", "src/detent_authority/main.cc"],
    "relay": ["src/detent_relay/configuration.cc", "src/detent_relay/main.cc"],
    "managed": ["src/detent_delivery/configuration.cc"],
    "agent": ["src/detent_agent/config.cc", "src/detent_agent/reader_capacity.hh"],
}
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
        self.role = role_of(self.base)


def role_of(dump_set: str) -> str:
    if dump_set.startswith("none:"):
        return dump_set[5:]
    if dump_set.startswith("get:"):
        return "get"
    return ROLE_OF[dump_set.split("/", 1)[1]]


def read_table(path: Path) -> tuple[list[Row], dict[tuple[str, str, str], str]]:
    rows: list[Row] = []
    excluded: dict[tuple[str, str, str], str] = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        match = re.fullmatch(r"exclude (\w+) (flag|env|key) (\S+): (.+)", line)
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
        pairs = values + [(n + "_SHA256", hashlib.sha256(v.encode()).hexdigest()) for n, v in values if n.endswith("_TOKEN")]
        # Numbers and the system directories are replaced only as a whole value, any other text anywhere.
        whole = [(v, n) for n, v in pairs if v.isdigit() or n.startswith("SYSTEM_")]
        self.whole = dict(whole)
        self.texts = sorted(((v, n) for n, v in pairs if v and (v, n) not in whole), key=lambda p: -len(p[0]))

    def render(self, text: str) -> str:
        return re.sub(r"@([A-Z0-9_]+)@", lambda m: self.rendering[m[1]], text)

    def placeholders(self, value: str) -> str:
        if value in self.whole:
            return f"@{self.whole[value]}@"
        for text, name in self.texts:
            value = value.replace(text, f"@{name}@")
        return value

    def run(self, role: str, file: Path | None, args: list[str], env: dict[str, str]) -> tuple[Lines | None, str]:
        command = [self.path, role]
        if role == "managed":
            command += [str(file), str(self.root / "agent-state")]
        else:
            command += [str(file) if file else "-", *args]
        # A clean environment: no DETENT_* variable, and the default directories under ROOT.
        environment = {
            "PATH": os.environ.get("PATH", "/usr/bin:/bin"),
            "HOME": str(self.root / "home"),
            "XDG_RUNTIME_DIR": str(self.root / "run"),
            "XDG_STATE_HOME": str(self.root / "state"),
        }
        environment.update(env)
        done = subprocess.run(command, env=environment, capture_output=True, text=True, check=False)
        if done.returncode != 0:
            return None, done.stderr.strip() or f"exit {done.returncode}"
        lines: Lines = {}
        for line in done.stdout.splitlines():
            key, _, value = line.partition("=")
            lines[key] = self.placeholders(value)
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
    return sets + [("none:agent", "agent", None), ("none:get", "get", None)]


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
    file = None if row.base.startswith("none:") else root / row.base.removeprefix("get:")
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
    out = {k: v for k, v in dump.items() if k in row.keys or base.get(k) != v}
    out.update({k: ABSENT for k in base if k not in dump})
    return out


def check_row_changes(row: Row, dump: Lines, sets: dict[str, Lines]) -> None:
    """Each KEYS line differs from the base's and the role's minimal dump: no row is checked by name."""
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


def source_keys(src: Path, source: str) -> set[str]:
    """The keys a loader source accepts: its `fields(..., {...})` lists, its process schema's
    `{"key", {"--flag", ...}}` entries and reader_capacity.hh's reader_fields (as reader_*)."""
    text = (src / source).read_text(encoding="utf-8")
    names: set[str] = set()
    for call in re.finditer(r"\bfields\([^{;]*\{([^}]*)\}", text):
        names |= set(re.findall(r'"([a-z][a-z0-9_]*)"', call[1]))
    names |= set(re.findall(r'\{"([a-z][a-z0-9_]*)",\s*\{"--', text))
    for listing in re.finditer(r"reader_fields\[\]\{([^}]*)\}", text):
        names |= {"reader_" + n for n in re.findall(r'"([a-z][a-z0-9_]*)"', listing[1])}
    return names


def coverage(dumper: Dumper, corpus: Path, src: Path, rows: list[Row], excluded: dict[tuple[str, str, str], str]) -> int:
    covered = 0
    for role in ("authority", "relay", "agent", "get"):
        named = {f for row in rows if row.role == role for f in flags_of(row)}
        for kind, name in sorted(dumper.inputs(role)):
            if (kind, name) not in named and (role, kind, name) not in excluded:
                fail(f"coverage: {role}'s {kind} {name} has no row in inputs.txt and no exclusion")
            covered += 1
    rows_keys = {(LOADER_OF[t[4:].split(":", 1)[0]], re.sub(r"\[\d+\]", "[]", t[4:].split(":", 1)[1].split("=", 1)[0]))
                 for row in rows for t in row.tokens if t.startswith("key:")}
    corpus_names: dict[str, set[str]] = {}
    for path in sorted(corpus.glob("*.json")):
        loader = LOADER_OF.get(path.name)
        if loader is None:
            fail(f"coverage: {path.name} has no loader in config_dump.py")
            continue
        document = template(path)
        corpus_names.setdefault(loader, set()).update(key_names(document))
        for leaf in leaf_paths(document):
            if (loader, leaf) not in rows_keys and (loader, "key", leaf) not in excluded:
                fail(f"coverage: {path.name}'s key {leaf} has no row in inputs.txt and no exclusion")
            covered += 1
    for loader, sources in SOURCES.items():
        for source in sources:
            names = source_keys(src, source)
            if len(names) < 3:
                fail(f"coverage: {source}: no field list found")
            for name in sorted(names - corpus_names.get(loader, set())):
                fail(f"coverage: {source} accepts {name}, which no corpus file of the {loader} holds")
    return covered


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
    mode, dumper_path, corpus, root, golden, src = argv[:6]
    values = [tuple(a.split("=", 1)) for a in argv[6:]]
    dumper = Dumper(dumper_path, Path(root), values)  # type: ignore[arg-type]
    rows, excluded = read_table(Path(corpus) / "inputs.txt")

    now: dict[str, Lines] = {}
    for name, role, file in dump_sets(dumper.root):
        lines, error = dumper.run(role, file, [], {})
        if lines is None:
            print(f"FAIL config-effective: {name} does not load: {error}")
            return 1
        now[name] = lines

    covered = 0 if mode == "later" else coverage(dumper, Path(corpus), Path(src), rows, excluded)

    if mode in ("print", "record"):
        out: list[str] = [f"{name}: {k}={v}" for name, lines in now.items() for k, v in lines.items()]
        for row in rows:
            dump, error = run_row(dumper, row)
            if dump is None:
                fail(f"row {row.id} does not load: {error}")
                continue
            check_row_changes(row, dump, now)
            out += [f"row/{row.id}: {k}={v}" for k, v in row_lines(row, dump, now[row.base]).items()]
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
        check_row_changes(row, {**then.get(row.base, {}), **recorded}, then)
        dump, error = run_row(dumper, row)
        if dump is None:
            fail(f"row {row.id} ({' '.join(row.tokens)}) does not load: {error}")
            continue
        expected = {**then.get(row.base, {}), **recorded}
        for key, value in expected.items():
            if value == ABSENT:
                if key in dump:
                    fail(f"row {row.id} ({' '.join(row.tokens)}): {key}={dump[key]}, recorded absent")
            elif key not in dump:
                fail(f"row {row.id} ({' '.join(row.tokens)}): {key}: dropped (was {value})")
            elif dump[key] != value:
                fail(f"row {row.id} ({' '.join(row.tokens)}): {key}: {value} became {dump[key]}")
    if failures:
        print("\n".join(failures))
        return 1
    lines_checked = sum(len(lines) for lines in then.values())
    print(f"PASS config-effective: {lines_checked} effective values and {len(rows)} operator inputs by value as "
          f"recorded, {added} new; {covered} inputs named")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

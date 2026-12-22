#!/usr/bin/env python3
"""Founding's lifecycle model (docs/design/quickstart-zero-config.md, "Founding lifecycle").

Founding writes every file it creates into its staging directory `S/.founding`, under an exclusive
flock on that directory, renames it onto `S/founded` with one rename(2), and syncs `S`; it never
writes the configuration directory `C`. The model runs that over a filesystem whose directory
operations (create, rename, unlink) become durable only at the directory's sync, with `C`, `S` and
the runtime directory `R` on different mounts (under systemd's `ProtectSystem=strict`, `/etc` is
read-only and `StateDirectory` and `RuntimeDirectory` are mounts of their own), `C` and the root
read-only to the service account in system mode, and checks:

  kill      a start killed after any operation, its operations kept but unsynced; a restart killed
            after any operation; a restart to the end.
  power     a crash after any operation, with any subset of each directory's unsynced operations
            lost; readers die with the host. Then a restart to the end.
  two       two first starts: every choice of who moves for the first 8 steps (alternating after),
            with no kill or the first killed at every fourth step.
  late      a second start whose three unlocked reads fall at any three steps of a first founding.
  hosts     every operator-state host of design rounds 2 to 4 (twelve, the four `.new` names among
            them), `S/founded` as an operator's file, link, non-empty directory or empty directory,
            leftover staging directories, the RPM's samples, and system mode without `C` or `S`.
  operator  every crash state of a first founding (kill and power), plus an operator's file at each
            name of `C`, of `S` and of `S/founded` it lacks, then a start.

Invariants: a start ends running or refused naming one entry; founding writes nothing under `C`
(not even `C` itself). Running, `S/founded` holds exactly the
founded names of one founding (an operator's later file aside), no staging entry is left, the store
`S/authority` is that founding's, every client file a living reader saw holds the committed values,
and the authority serves only once its configuration is durable. Refused, every entry is as it was
and nothing was written. An operator's file is never changed. Each design choice is removed in turn
(`--ablate`) to show the check that fails without it. Exits 0 when the design holds and every
ablation breaks it. Stdlib only; run with `python3 -I`.
"""

from __future__ import annotations

import argparse
import itertools
import random
import sys
from collections.abc import Generator, Iterator

C, S, R = "C", "S", "R"  # configuration, state and runtime directories
T, G = f"{S}/founded", f"{S}/.founding"
AUTH = f"{S}/authority"
HAND_MAIN = f"{C}/detent-authority.json"  # release 1's hand-written main file
IDENTITY = ("ca.key", "node.key", "ca.pem", "node.pem")
CONFIG = (
    "authority-secrets.json",
    "managed.json",
    "producer.json",
    "detent-authority.json",
)
FOUNDED = frozenset(CONFIG) | {"tls"} | {f"tls/{n}" for n in IDENTITY}
MAIN = f"{T}/detent-authority.json"
CLIENT = (f"{T}/managed.json", f"{T}/producer.json")

OPERATOR = ("operator", "prod")
ABLATIONS = [
    "none",
    "lock",  # no flock on the staging directory
    "lastsync",  # no sync of S after the rename
    "runsync",  # a start running from S/founded does not sync S first
    "readorder",  # the unlocked reads with S/founded first
    "inplace",  # no rename: founding writes into S/founded itself
    "elsewhere",  # the staging directory in R, renamed across to S/founded
    "nonempty",  # a non-empty S/founded admitted
    "cleanup",  # a leftover staging directory not emptied
    "inconfig",  # revision 4: staged in C/.founding, renamed onto C/founded
]


def set_layout(ablate: str) -> None:
    """The founded and staging names: in `S`, or in `C` under the `inconfig` ablation (revision 4)."""
    global T, G, MAIN, CLIENT
    home = C if ablate == "inconfig" else S
    T, G = f"{home}/founded", f"{home}/.founding"
    MAIN = f"{T}/detent-authority.json"
    CLIENT = (f"{T}/managed.json", f"{T}/producer.json")


_inodes = itertools.count(1)


class FsError(Exception):
    def __init__(self, code: str) -> None:
        super().__init__(code)
        self.code = code


def parent(path: str) -> str:
    return path.rsplit("/", 1)[0] if "/" in path else ""


def ancestors(path: str) -> list[str]:
    parts = path.split("/")
    return [""] + ["/".join(parts[:i]) for i in range(1, len(parts))]


def under(path: str, directory: str) -> bool:
    return path == directory or path.startswith(directory + "/")


def moved(path: str, src: str, dst: str) -> str:
    return dst + path[len(src) :] if under(path, src) else path


def is_dir(value: object) -> bool:
    return isinstance(value, tuple) and value[0] == "dir"


def mount(path: str) -> str:
    for m in (C, S, R):
        if under(path, m):
            return m
    return ""


Op = tuple[str, str, object]


def apply(state: dict[str, object], op: Op) -> None:
    kind, path, arg = op
    if kind == "put":
        state[path] = arg
    elif kind == "remove":
        state.pop(path, None)
    elif path in state:  # rename; a lost creation leaves nothing to move
        dst = str(arg)
        for p in [p for p in state if under(p, dst)]:
            del state[p]
        for p in [p for p in state if under(p, path)]:
            state[moved(p, path, dst)] = state.pop(p)


class FS:
    """Visible entries plus, per directory, the operations its sync has not yet made durable."""

    def __init__(self, entries: dict[str, object]) -> None:
        self.entries = {
            p: (("dir", next(_inodes)) if v == "dir" else v) for p, v in entries.items()
        }
        self.durable = dict(self.entries)
        self.pending: dict[str, list[Op]] = {}
        self.seen: dict[str, set[object]] = {}
        self.violations: list[str] = []
        # directories the account cannot change
        self.readonly: frozenset[str] = frozenset()
        self.observe()

    def clone(self) -> FS:
        other = FS({})
        other.entries, other.durable = dict(self.entries), dict(self.durable)
        other.pending = {d: list(ops) for d, ops in self.pending.items()}
        other.seen = {n: set(v) for n, v in self.seen.items()}
        other.violations = list(self.violations)
        other.readonly = self.readonly
        return other

    def observe(self) -> None:  # a reader may open a client file at any moment
        for name in CLIENT:
            if name in self.entries:
                self.seen.setdefault(name, set()).add(self.entries[name])

    def children(self, directory: str) -> list[str]:
        return sorted(p for p in self.entries if p.startswith(directory + "/"))

    def record(self, directory: str, op: Op) -> None:
        kind, path, arg = op
        for name in (path, str(arg)) if kind == "rename" else (path,):
            if under(name, C):
                self.violations.append("founding wrote " + name)
        self.pending.setdefault(directory, []).append(op)
        self.observe()

    def writable(self, *paths: str) -> None:
        if any(parent(p) in self.readonly for p in paths):
            raise FsError("EACCES")

    def place(self, path: str, value: object) -> None:
        """An operator's durable entry, its missing ancestors created: not founding's write."""
        for d in ancestors(path)[1:]:
            if d not in self.entries:
                self.entries[d] = self.durable[d] = ("dir", next(_inodes))
        self.entries[path] = self.durable[path] = value

    def put(self, path: str, value: object) -> None:
        if not is_dir(self.entries.get(parent(path))):
            raise FsError("ENOENT")
        self.writable(path)
        self.entries[path] = value
        self.record(parent(path), ("put", path, value))

    def mkdir(self, path: str) -> None:
        self.put(path, ("dir", next(_inodes)))

    def remove(self, path: str) -> None:
        if self.children(path):
            raise FsError("ENOTEMPTY")
        self.writable(path)
        self.entries.pop(path, None)
        self.record(parent(path), ("remove", path, None))

    def rename(self, src: str, dst: str) -> None:
        """rename(2): replaces an absent name, a file by a file, or an empty directory by one."""
        if src not in self.entries or not is_dir(self.entries.get(parent(dst))):
            raise FsError("ENOENT")
        self.writable(src, dst)
        if mount(src) != mount(dst):
            raise FsError("EXDEV")
        old = self.entries.get(dst)
        if old is not None:
            if is_dir(self.entries[src]) != is_dir(old):
                raise FsError("ENOTDIR")
            if self.children(dst):
                raise FsError("ENOTEMPTY")
        apply(self.entries, ("rename", src, dst))
        self.pending = {
            moved(d, src, dst): (
                [(k, moved(p, src, dst), a) for k, p, a in ops]
                if under(d, src)
                else ops
            )
            for d, ops in self.pending.items()
        }
        self.record(parent(dst), ("rename", src, dst))

    def sync(self, directory: str) -> None:
        for op in self.pending.pop(directory, []):
            apply(self.durable, op)

    def power_states(self) -> Iterator[FS]:
        """Every durable state a power loss can leave: any subset of each directory's operations."""
        dirs = sorted(self.pending)
        choices = [
            list(itertools.product((False, True), repeat=len(self.pending[d])))
            for d in dirs
        ]
        for pick in itertools.product(*choices):
            state = dict(self.durable)
            for d, keep in zip(dirs, pick):
                for op, kept in zip(self.pending[d], keep):
                    if kept:
                        apply(state, op)
            state = {
                p: v
                for p, v in state.items()
                if all(a in state for a in ancestors(p)[1:])
            }
            after = FS({})
            after.entries, after.durable = dict(state), dict(state)
            after.readonly = self.readonly
            after.violations = list(
                self.violations
            )  # readers die with the host; what served stays
            yield after


Step = Generator[str, None, str]


def mkdir_synced(fs: FS, path: str) -> Step:
    """Creates `path` if absent and syncs its parent either way: a killed start's mkdir is unsynced."""
    if path not in fs.entries:
        fs.mkdir(path)
        yield "mkdir " + path
    fs.sync(parent(path))
    yield "sync " + parent(path)
    return "ok"


def rmtree(fs: FS, directory: str) -> Step:
    for p in reversed(fs.children(directory)):
        fs.remove(p)
        yield "remove " + p
    if directory in fs.entries:
        fs.remove(directory)
        yield "remove " + directory
    return "ok"


def publish(fs: FS, directory: str, files: list[tuple[str, object]]) -> Step:
    """consensus join_detail::publish: stage each `<name>.new`, rename each, the last after a sync."""
    for (
        path,
        value,
    ) in files:  # stage removes a leftover `.new`, then creates it exclusively
        fs.put(path + ".new", value)
        yield "stage " + path
    for i, (path, _) in enumerate(files):
        if i and i + 1 == len(files):
            fs.sync(directory)
            yield "sync before " + path
        fs.rename(path + ".new", path)
        yield "rename " + path
    fs.sync(directory)
    yield "sync " + directory
    return "ok"


def table(fs: FS, system: bool, ablate: str) -> Step:
    """D1's rows: S/authority, then the hand-written main file, then S/founded, in that order."""
    reads = ["authority", "hand", "target"]
    if ablate == "readorder":
        reads.reverse()
    seen: dict[str, object] = {}
    for read in reads:
        if read == "authority":
            seen[read] = any(p.startswith(AUTH + "/") for p in fs.entries)
        elif read == "hand":
            seen[read] = HAND_MAIN in fs.entries
        else:
            seen[read] = (fs.entries.get(T), fs.children(T))
        yield "read " + read
    if seen["hand"]:
        return "hand"
    target, kids = seen["target"]  # type: ignore[misc]
    if MAIN in kids:
        return "founded"
    if seen["authority"]:
        return "refused " + AUTH
    if target is not None and ablate != "nonempty":
        if not is_dir(target):
            return "refused " + T
        if kids:
            return "refused " + kids[0]
    if system and not is_dir(fs.entries.get(parent(T))):  # the package's
        return "refused " + parent(T)
    return "found"


def serve(fs: FS) -> Step:
    """The release 1 path from S/founded's main file: it opens S/authority and writes there."""
    main = fs.entries[MAIN]
    if fs.durable.get(MAIN) != main or any(
        a not in fs.durable for a in ancestors(MAIN)
    ):
        fs.violations.append("served a configuration a power loss can lose")
    if AUTH not in fs.entries:
        fs.mkdir(AUTH)
        yield "mkdir " + AUTH
        fs.sync(S)
        yield "sync " + S
    if f"{AUTH}/log" not in fs.entries:
        fs.put(f"{AUTH}/log", ("log", main[1]))  # type: ignore[index]
        yield "write log"
        fs.sync(AUTH)
        yield "sync " + AUTH
    return "run"


def found(
    fs: FS,
    locks: dict[int, str],
    who: str,
    ablate: str,
    counter: Iterator[int],
    system: bool = False,
) -> Step:
    """One start of detent-authority with no configuration named (the design's table)."""
    row = yield from table(
        fs, system, ablate
    )  # unlocked: a refused start writes nothing
    if row == "hand":
        return "run"
    if row == "founded":
        if ablate != "runsync":
            fs.sync(parent(T))
            yield "sync " + parent(T)
        return (yield from serve(fs))
    if row != "found":
        return row
    stage = {"inplace": T, "elsewhere": f"{R}/.founding"}.get(ablate, G)
    held: int | None = None
    try:
        if ablate == "inconfig":  # revision 4 created C in user mode
            yield from mkdir_synced(fs, C)
        if not system:
            yield from mkdir_synced(fs, S)
        while (
            True
        ):  # the flock on the staging directory, held on the inode its name still names
            if stage not in fs.entries:
                fs.mkdir(stage)
                yield "mkdir " + stage
            inode = fs.entries[stage][1]  # type: ignore[index]
            yield "open " + stage
            if ablate != "lock":
                while locks.get(inode) not in (None, who):
                    yield "wait"
                locks[inode], held = who, inode
                yield "lock"
            current = fs.entries.get(stage)
            if is_dir(current) and current[1] == inode:  # type: ignore[index]
                break
            locks.pop(inode, None)
            held = None
            yield "staging renamed by another start"
        row = yield from table(fs, system, ablate)  # under the lock
        if row != "found":
            if stage != T:
                yield from rmtree(fs, stage)
            if row == "hand":
                return "run"
            if row == "founded":
                fs.sync(parent(T))
                yield "sync " + parent(T)
                return (yield from serve(fs))
            return row
        if ablate != "cleanup":
            for p in reversed(fs.children(stage)):  # a killed founding's leftover
                fs.remove(p)
                yield "clear " + p
        vid = f"{who}{next(counter)}"
        tls = f"{stage}/tls"
        if tls not in fs.entries:
            fs.mkdir(tls)
            yield "mkdir " + tls
        yield from publish(fs, tls, [(f"{tls}/{n}", (n, vid)) for n in IDENTITY])
        yield from publish(fs, stage, [(f"{stage}/{n}", (n, vid)) for n in CONFIG])
        if stage != T:
            fs.rename(stage, T)
            yield "rename onto " + T
        if ablate != "lastsync":
            fs.sync(parent(T))
            yield "sync " + parent(T)
        if held is not None:
            locks.pop(held, None)
            held = None
        return (yield from serve(fs))
    except FsError as error:
        return "error " + error.code
    finally:
        if held is not None and locks.get(held) == who:
            del locks[held]


def advance(gen: Step, k: int) -> str | None:
    for _ in range(k):
        try:
            next(gen)
        except StopIteration as stop:
            return stop.value
    return None


def run_to_end(gen: Step) -> str:
    while True:
        try:
            next(gen)
        except StopIteration as stop:
            return stop.value


def steps_of(fs: FS, ablate: str, system: bool = False) -> int:
    gen = found(fs.clone(), {}, "x", ablate, itertools.count(), system)
    n = 0
    while True:
        try:
            next(gen)
            n += 1
        except StopIteration:
            return n


def check(fs: FS, outcome: str) -> list[str]:
    if outcome != "run":
        return [outcome]
    bad = list(fs.violations)
    values = [fs.entries.get(f"{T}/{n}") for n in sorted(FOUNDED) if n != "tls"]
    vids = {v[1] if isinstance(v, tuple) and not is_dir(v) else None for v in values}
    if len(vids) != 1 or None in vids:
        bad.append(
            "load: files of different foundings or missing "
            + repr(sorted(map(str, vids)))
        )
    extra = [
        p
        for p in fs.children(T)
        if p[len(T) + 1 :] not in FOUNDED and fs.entries[p] != OPERATOR
    ]
    if extra:
        bad.append("founded holds names founding does not write " + repr(extra))
    if fs.children(G):
        bad.append("staging left holding " + repr(fs.children(G)))
    committed = fs.entries.get(MAIN, ("", None))[1]  # type: ignore[index]
    log = fs.entries.get(f"{AUTH}/log")
    if log is not None and log[1] != committed:  # type: ignore[index]
        bad.append("S/authority holds another founding's store")
    for name in CLIENT:
        seen = fs.seen.get(name, set())
        stale = {v for v in seen if v != OPERATOR and v[1] != committed}  # type: ignore[index]
        if stale:
            bad.append(f"stale client {name.rsplit('/', 1)[1]}")
    return bad


def crash_states(
    initial: FS, ablate: str, k: int, power: bool
) -> tuple[str | None, list[FS]]:
    """A first start crashed after k steps: killed (operations kept, unsynced) or a power loss."""
    fs = initial.clone()
    gen = found(fs, {}, "a", ablate, itertools.count(1000))
    done = advance(gen, k)
    gen.close()
    return done, (list(fs.power_states()) if power else [fs])


def scenario_kill(initial: FS, ablate: str, power: bool) -> tuple[int, list[str]]:
    runs, failures = 0, []
    counter = itertools.count()
    for k1 in range(steps_of(initial, ablate) + 1):
        done, states = crash_states(initial, ablate, k1, power)
        if done is not None and done != "run":
            runs += 1
            failures.append(f"first start: {done}")
            continue
        for state in states:
            n2 = steps_of(state, ablate)
            for k2 in range(n2 + 1) if not power else [n2 + 1]:
                second = state.clone()
                g2 = found(second, {}, "b", ablate, counter)
                done2 = advance(g2, k2)
                if done2 is None and k2 <= n2:
                    g2.close()  # killed: its flock goes with it
                    last = second.clone()
                    outcome = run_to_end(found(last, {}, "c", ablate, counter))
                else:
                    last = second
                    outcome = done2 if done2 is not None else run_to_end(g2)
                runs += 1
                for why in check(last, outcome):
                    failures.append(
                        f"crash after {k1}{' (power)' if power else ''}, restart killed after {k2}: {why}"
                    )
    return runs, failures


def scenario_two(initial: FS, ablate: str, sample: int) -> tuple[int, list[str]]:
    runs, failures = 0, []
    span = 2 * steps_of(initial, ablate) + 8
    schedules: Iterator[tuple[int, ...]]
    if ablate == "lock":
        rng = random.Random(7)
        schedules = (
            tuple(rng.randrange(2) for _ in range(span)) for _ in range(sample)
        )
    else:  # the lock serializes the rest
        schedules = itertools.product((0, 1), repeat=8)
    for schedule in schedules:
        for kill_at in [None, *range(0, span, 4)]:
            fs, locks, counter = initial.clone(), {}, itertools.count()
            gens = [
                found(fs, locks, "a", ablate, counter),
                found(fs, locks, "b", ablate, counter),
            ]
            outcome: list[str | None] = [None, None]
            t = 0
            while None in outcome:
                pick = schedule[t] if t < len(schedule) else t % 2
                if outcome[pick] is not None:
                    pick = 1 - pick
                if kill_at is not None and t == kill_at and outcome[0] is None:
                    gens[0].close()
                    outcome[0] = "killed"
                elif t > 50 * span:
                    outcome = ["deadlock", "deadlock"]
                else:
                    try:
                        next(gens[pick])
                    except StopIteration as stop:
                        outcome[pick] = stop.value
                t += 1
            runs += 1
            final = (
                run_to_end(found(fs, {}, "z", ablate, counter))
                if "killed" in outcome
                else outcome[1]
            )
            for who, result in zip("ab", outcome):
                if result not in ("run", "killed"):
                    failures.append(
                        f"two starts {schedule[:8]} kill {kill_at}: {who} {result}"
                    )
            for why in check(fs, final or ""):
                failures.append(f"two starts {schedule[:8]} kill {kill_at}: {why}")
    return runs, failures


def scenario_late(initial: FS, ablate: str) -> tuple[int, list[str]]:
    runs, failures = 0, []
    n = steps_of(initial, ablate)
    for at in itertools.combinations_with_replacement(range(n + 1), 3):
        fs, locks, counter = initial.clone(), {}, itertools.count()
        first = found(fs, locks, "a", ablate, counter)
        second = found(fs, locks, "b", ablate, counter)
        moved_to, first_outcome = 0, None
        for step in at:
            while moved_to < step and first_outcome is None:
                try:
                    next(first)
                except StopIteration as stop:
                    first_outcome = stop.value
                moved_to += 1
            next(second)  # one unlocked read
        if first_outcome is None:
            first_outcome = run_to_end(first)
        second_outcome = run_to_end(second)
        runs += 1
        for who, result in (("first", first_outcome), ("second", second_outcome)):
            if result != "run":
                failures.append(f"late reads at {at}: {who} {result}")
        for why in check(fs, second_outcome):
            failures.append(f"late reads at {at}: {why}")
    return runs, failures


BASE = {"": "dir", C: "dir", S: "dir", R: "dir"}
P_NAMES = [
    f"{C}/{n}"
    for n in (
        "managed.json",
        "producer.json",
        "authority-secrets.json",
        "detent-agent.json",
        "detent-relay.json",
        "detent-authority.json.new",
        "authority-secrets.json.new",
        "managed.json.new",
        "producer.json.new",
    )
]
T_NAMES = [
    f"{T}/{n}"
    for n in (
        "detent-authority.json.new",
        "authority-secrets.json",
        "managed.json",
        "producer.json",
        "managed.json.new",
        "tls/ca.key",
    )
]
S_NAMES = [f"{S}/agent/owner.lock", f"{S}/producer/0123", f"{S}/detent-authority.json"]
AGENT_STORE = {S: "dir", f"{S}/agent": "dir", f"{S}/agent/owner.lock": "x"}

# name: (entries, expected outcome, system mode); "run" means founded cleanly.
HOSTS: dict[str, tuple[dict[str, object], str, bool]] = {
    "lost configuration": (
        {**BASE, AUTH: "dir", f"{AUTH}/log": "x"},
        "refused " + AUTH,
        False,
    ),
    "user agent host": ({**BASE, f"{C}/managed.json": OPERATOR}, "run", False),
    "user agent host with its store": (
        {**BASE, f"{C}/managed.json": OPERATOR, **AGENT_STORE},
        "run",
        False,
    ),
    "system agent host": (
        {
            **BASE,
            f"{C}/managed.json": OPERATOR,
            f"{C}/detent-agent.json": OPERATOR,
        },
        "run",
        True,
    ),
    "producer host": ({**BASE, f"{C}/producer.json": OPERATOR}, "run", False),
    "agent main file only": (
        {**BASE, f"{C}/detent-agent.json": OPERATOR},
        "run",
        False,
    ),
    "relay host": ({**BASE, f"{C}/detent-relay.json": OPERATOR}, "run", False),
    "secrets only": ({**BASE, f"{C}/authority-secrets.json": OPERATOR}, "run", False),
    **{
        f"operator's {n}": ({**BASE, f"{C}/{n}": OPERATOR}, "run", False)
        for n in (
            "detent-authority.json.new",
            "authority-secrets.json.new",
            "managed.json.new",
            "producer.json.new",
        )
    },
    "founded is an operator's file": ({**BASE, T: OPERATOR}, "refused " + T, False),
    "founded is a link": ({**BASE, T: ("link", "/elsewhere")}, "refused " + T, False),
    **{
        f"founded holds an operator's {n[len(T) + 1 :]}": (
            {
                **BASE,
                T: "dir",
                **({f"{T}/tls": "dir"} if "/tls/" in n else {}),
                n: OPERATOR,
            },
            "refused " + (f"{T}/tls" if "/tls/" in n else n),
            False,
        )
        for n in T_NAMES
    },
    "founded is an empty directory": ({**BASE, T: "dir"}, "run", False),
    "leftover staging with a foreign entry": (
        {**BASE, G: "dir", f"{G}/stray": ("stray", "old")},
        "run",
        False,
    ),
    "leftover staging with .new files": (
        {
            **BASE,
            G: "dir",
            f"{G}/managed.json.new": ("managed.json", "old"),
            f"{G}/tls": "dir",
            f"{G}/tls/ca.key.new": ("ca.key", "old"),
        },
        "run",
        False,
    ),
    "RPM host: the package's samples": (
        {
            **BASE,
            f"{C}/detent-authority.json.sample": OPERATOR,
            f"{C}/detent-relay.json.sample": OPERATOR,
        },
        "run",
        True,
    ),
    "system mode without C": ({"": "dir", S: "dir", R: "dir"}, "run", True),
    "system mode without S": ({"": "dir", C: "dir", R: "dir"}, "refused " + S, True),
    "user mode without C": ({"": "dir", S: "dir", R: "dir"}, "run", False),
}


def outcome_on(initial: FS, ablate: str, system: bool) -> tuple[FS, str]:
    fs = initial.clone()
    if system:
        # root's, and read-only under ProtectSystem=strict
        fs.readonly = frozenset({"", C})
    return fs, run_to_end(found(fs, {}, "a", ablate, itertools.count(), system))


def judge(
    before: FS, fs: FS, outcome: str, expected: str, guard: list[str]
) -> list[str]:
    """Refused: every entry as it was, nothing written. Run: founded cleanly, guarded names kept."""
    if expected != "run":
        if outcome != expected:
            return [f"{outcome}, not {expected}"]
        if fs.entries != before.entries or fs.pending != before.pending:
            return ["refused but wrote"]
        return []
    bad = check(fs, outcome)
    replaceable = (
        {T} if is_dir(before.entries.get(T)) and not before.children(T) else set()
    )
    changed = [
        p
        for p, v in before.entries.items()
        if fs.entries.get(p) != v and not under(p, G) and p not in replaceable
    ]
    if changed:
        bad.append("changed " + repr(changed))
    bad += [
        f"changed the operator's {n}" for n in guard if fs.entries.get(n) != OPERATOR
    ]
    return bad


def scenario_hosts(ablate: str) -> tuple[int, list[str]]:
    failures = []
    for name, (entries, expected, system) in HOSTS.items():
        before = FS(entries)
        fs, outcome = outcome_on(before, ablate, system)
        guard = [p for p, v in entries.items() if v == OPERATOR]
        failures += [
            f"host {name}: {why}" for why in judge(before, fs, outcome, expected, guard)
        ]
    return len(HOSTS), failures


def scenario_operator(ablate: str) -> tuple[int, list[str]]:
    """Each crash state of a first founding, plus an operator's file at each name it lacks."""
    runs, failures = 0, []
    fresh = FS({"": "dir", R: "dir"})
    for power in (False, True):
        for k in range(steps_of(fresh, ablate) + 1):
            _, states = crash_states(fresh, ablate, k, power)
            for state in states:
                for name in P_NAMES + S_NAMES + T_NAMES:
                    if name in state.entries:
                        continue
                    before = state.clone()
                    before.place(name, OPERATOR)
                    founded_before = MAIN in before.entries
                    if under(name, T) and not founded_before:
                        kids = before.children(T)
                        expected = "refused " + kids[0]
                    else:
                        expected = "run"
                    fs, outcome = outcome_on(before, ablate, False)
                    runs += 1
                    for why in judge(before, fs, outcome, expected, [name]):
                        failures.append(
                            f"crash after {k}{' (power)' if power else ''} + {name}: {why}"
                        )
    return runs, failures


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--ablate", choices=ABLATIONS, default=None)
    args = parser.parse_args()
    fresh = FS({"": "dir", R: "dir"})
    agent_only = FS({"": "dir", R: "dir", **AGENT_STORE})
    status = 0
    for ablate in [args.ablate] if args.ablate else ABLATIONS:
        set_layout(ablate)
        total, failures = 0, []
        for name, initial in (("fresh", fresh), ("agent store present", agent_only)):
            for power in (False, True):
                runs, bad = scenario_kill(initial, ablate, power)
                total += runs
                failures += [f"{name}: {b}" for b in bad]
            runs, bad = scenario_two(initial, ablate, sample=800)
            total += runs
            failures += [f"{name}: {b}" for b in bad]
        runs, bad = scenario_late(fresh, ablate)
        total += runs
        failures += [f"fresh: {b}" for b in bad]
        hosts, host_bad = scenario_hosts(ablate)
        states, op_bad = scenario_operator(ablate)
        holds = not failures and not host_bad and not op_bad
        hosts_ok = hosts - len({f.split(":")[0] for f in host_bad})
        op_ok = states - len({f.split(": ")[0] for f in op_bad})
        print(
            f"{ablate:9} runs {total:7}  failures {len(failures):6}  hosts {hosts_ok}/{hosts}"
            f"  operator states {op_ok}/{states}"
        )
        for line in failures[:2] + host_bad[:2] + op_bad[:2]:
            print("   e.g.", line)
        expected = ablate == "none"
        if holds != expected:
            status = 1
            print(
                f"   UNEXPECTED: the design {'fails' if expected else 'holds without this choice'}"
            )
    print("RESULT", "pass" if status == 0 else "FAIL")
    return status


if __name__ == "__main__":
    sys.exit(main())

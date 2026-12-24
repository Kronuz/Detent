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
            leftover staging directories, the RPM's samples, system mode without `C` or `S`, and
            `S/authority.history` without `S/authority` (N22).
  principal R1: root's `--system` start beside the account's `S` (N21), then the unit's start, and
            beside a root-owned `S`; root's user-mode start with the account's `HOME` and no `S`, in
            both layouts, then the account's. Each root start is refused before any write.
  planted   R2: another user creates `S` (a directory or a link) between a user-mode start's
            unlocked reads and the door's provisioning call, and on macOS `C` instead; the start
            refuses `S` naming it and writes nothing beneath it, or founds in an `S` that is its own.
  stores    R1 and R2 at D4's store `S/agent` and D5's state `S/producer/<cluster>`, created in
            user mode through the same door: fresh, root, another user's `S` before the read, and
            another user's directory or link planted at `S` (on macOS also at `C`) at every step
            before `S` exists; each creates beneath an `S` that is the caller's own, or is refused
            naming `S` with nothing written beneath it, and root creates nothing.
  operator  every crash state of a first founding (kill and power), plus an operator's file at each
            name of `C`, of `S` and of `S/founded` it lacks, then a start.
  macOS     kill, power, hosts and operator again with macOS's user layout, `S` = `C/state`
            (`config.cc:59-60`), created by release 1's `provision_directory` (N23).
  readers   every program that reads `S` or `S/founded` (authority start and `--status`, the agent,
            `detent get`, `detent-agent --status`, `detent set`), by `S`'s owner, another local
            user and root, in each mode, `HOME` set or not, against release 1 (B9, B10). An oracle
            of the design's answers; its authority start is checked against the lifecycle's
            `found()` for the callers this filesystem expresses (`S`'s owner, and root), on a fresh
            and a founded host, in both layouts.

Adversaries: kills and power loss; a second start; an operator's file at every name; root (R1);
another local user who creates `S` or its first missing component between the reads and the first
write (R2), at founding and at D4's and D5's creations. Not modeled: permission bits (the kernel
lets a caller create only where it may write); a rename of `S`'s name after the check, which
writes relative to the checked descriptor do not follow; links, which the filesystem here never
resolves (a write beneath one fails `ENOENT`), while the kernel follows a link at any component but
`S` itself: a link at macOS's `C` leads to the residual the design states (N30).

Invariants: no start founds as root, and nothing creates `S` implicitly as root (R1); every
directory founding, D4 or D5 writes is `S` or beneath it, and `S` opened as the caller's own,
through the one door (R2); a start ends running or refused naming one entry; founding
writes nothing under `C`
(macOS user mode: nothing but `C` itself and `S` within it, `provision_directory`'s). Running,
`S/founded` holds exactly the founded names of one founding (an operator's later file aside), each
`0600`, no staging entry is left, the store `S/authority` is that founding's, every client file a
living reader saw holds the committed values, and the authority serves only once its configuration
is durable. Refused, every entry is as it was and nothing was written. An operator's file is never
changed. Readers: a reader outside `S`'s owner never needs `S`, an unreachable `S` is absence and
never an error, every answer release 1 gives on a host it can have is kept, and only `S`'s owner
founds or reads the founded files. Each design choice is removed in turn (`--ablate`) to show the
check that fails without it. Exits 0 when the design holds and every ablation breaks it. Stdlib
only; run with `python3 -I`.
"""

from __future__ import annotations

import argparse
import itertools
import random
import sys
from collections.abc import Generator, Iterator

C, R = "C", "R"  # configuration and runtime directories
HAND_MAIN = f"{C}/detent-authority.json"  # release 1's hand-written main file
IDENTITY = ("ca.key", "node.key", "ca.pem", "node.pem")
CONFIG = (
    "authority-secrets.json",
    "managed.json",
    "producer.json",
    "detent-authority.json",
)
FOUNDED = frozenset(CONFIG) | {"tls"} | {f"tls/{n}" for n in IDENTITY}
ACCOUNT = "account"  # S's owner: the user, or the service account under --system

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
    "history",  # N22: the lost-configuration row reads S/authority alone
    "certmode",  # N19: the certificates at 0644 through the identity's one PosixIO
    "owner",  # R2 removed: S read and founded whoever owns it (N21)
    "descriptor",  # R2 kept at the door's read, not on its provisioning call's descriptor
    "root",  # R1 removed: founding, D4 and D5 admitted for effective uid 0
    "storepath",  # D4's store provisioned by full path (release 1), not through the door
    "statepath",  # D5's state provisioned by full path, not through the door
    "b9",  # under --system, the generation directory defaults only behind D3's gate in S
    "b10",  # release 1's idiom: an unlocatable or unsearchable S throws
]

# The layout: S, the founded and staging names, the store; set by set_layout.
S, T, G, AUTH, HIST, MAIN = "S", "", "", "", "", ""
CLIENT: tuple[str, ...] = ()
MACOS = False


def set_layout(ablate: str, macos: bool = False) -> None:
    """`S` beside `C`, or macOS user mode's `C/state`; founded and staging names in `S`, or in `C`
    under the `inconfig` ablation (revision 4)."""
    global S, T, G, AUTH, HIST, MAIN, CLIENT, MACOS
    MACOS = macos
    S = f"{C}/state" if macos else "S"
    home = C if ablate == "inconfig" else S
    T, G = f"{home}/founded", f"{home}/.founding"
    AUTH, HIST = f"{S}/authority", f"{S}/authority.history"
    MAIN = f"{T}/detent-authority.json"
    CLIENT = (f"{T}/managed.json", f"{T}/producer.json")
    layout_hosts()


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
            p: (("dir", next(_inodes), ACCOUNT) if v == "dir" else v)
            for p, v in entries.items()
        }
        self.durable = dict(self.entries)
        self.pending: dict[str, list[Op]] = {}
        self.seen: dict[str, set[object]] = {}
        self.violations: list[str] = []
        # directories the account cannot change
        self.readonly: frozenset[str] = frozenset()
        self.euid = ACCOUNT  # the starting process's effective user
        self.observe()

    def clone(self) -> FS:
        other = FS({})
        other.entries, other.durable = dict(self.entries), dict(self.durable)
        other.pending = {d: list(ops) for d, ops in self.pending.items()}
        other.seen = {n: set(v) for n, v in self.seen.items()}
        other.violations = list(self.violations)
        other.readonly = self.readonly
        other.euid = self.euid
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
            # macOS user mode: provision_directory creates C and S = C/state when absent
            mine = MACOS and (under(name, S) or (kind == "put" and name == C))
            if under(name, C) and not mine:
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
                self.entries[d] = self.durable[d] = ("dir", next(_inodes), ACCOUNT)
        self.entries[path] = self.durable[path] = value

    def put(self, path: str, value: object) -> None:
        if not is_dir(self.entries.get(parent(path))):
            raise FsError("ENOENT")
        self.writable(path)
        self.entries[path] = value
        self.record(parent(path), ("put", path, value))

    def mkdir(self, path: str) -> None:
        self.put(path, ("dir", next(_inodes), self.euid))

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
            after.readonly, after.euid = self.readonly, self.euid
            after.violations = list(
                self.violations
            )  # readers die with the host; what served stays
            yield after


Step = Generator[str, None, str]


def provision(fs: FS, path: str) -> Step:
    """release 1's provision_directory (`directory.cc:65-133`): each missing component of `path`
    created, each parent synced either way, since a killed start's mkdir may be unsynced."""
    for d in [*ancestors(path)[1:], path]:
        if d not in fs.entries:
            fs.mkdir(d)
            yield "mkdir " + d
        fs.sync(parent(d))
        yield "sync " + parent(d)
    return "ok"


def door(fs: FS, system: bool, ablate: str) -> Step:
    """C3a's one provisioning call, used by founding, D4 and D5: in user mode
    `provision_directory(S, 0700)`, which creates or opens `S` relative to its parent's descriptor;
    under `--system` the package's `S` opened. R2 on the returned descriptor: a directory (opened
    `O_NOFOLLOW | O_DIRECTORY`) the effective user owns. Callers write relative to it."""
    if not system:
        yield from provision(fs, S)
    opened = fs.entries.get(S)
    if ablate in ("owner", "descriptor"):
        return "ok"
    if not is_dir(opened):
        return "refused " + S
    if opened[2] != fs.euid:  # type: ignore[index]
        return f"refused {S} owned by {opened[2]}"  # type: ignore[index]
    return "ok"


def rmtree(fs: FS, directory: str) -> Step:
    for p in reversed(fs.children(directory)):
        fs.remove(p)
        yield "remove " + p
    if directory in fs.entries:
        fs.remove(directory)
        yield "remove " + directory
    return "ok"


def publish(
    fs: FS, directory: str, files: list[tuple[str, tuple[str, str]]], mode: int
) -> Step:
    """consensus join_detail::publish through one PosixIO, every file at its one `mode`: stage
    each `<name>.new`, rename each, the last after a sync."""
    for path, value in files:  # stage removes a leftover `.new`, creates it exclusively
        if path.endswith(".key") and mode & 0o077:
            raise FsError("EPERM")  # stage refuses a key at group or other access
        fs.put(path + ".new", (*value, mode))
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
    """D1's rows: R1 (root never founds), R2 (S opens as the caller's own, or is absent in user
    mode), the store's two names, the hand-written main file, then S/founded. A main file wins over
    every S row."""
    state = fs.entries.get(S)
    refusal = None
    if fs.euid == "root" and ablate != "root":
        refusal = "refused root"  # R1: release 1's refusal and the remedy line
    elif state is not None and not is_dir(state):
        refusal = "refused " + S  # R2: O_NOFOLLOW | O_DIRECTORY (N25)
    elif state is not None and state[2] != fs.euid and ablate != "owner":  # type: ignore[index]
        refusal = f"refused {S} owned by {state[2]}"  # type: ignore[index]  # R2: fstat
    if refusal is not None:  # no read in S, and nothing written
        return "hand" if HAND_MAIN in fs.entries else refusal
    reads = ["authority", "hand", "target"]
    if ablate == "readorder":
        reads.reverse()
    store = (AUTH,) if ablate == "history" else (AUTH, HIST)
    seen: dict[str, object] = {}
    for read in reads:
        if read == "authority":
            seen[read] = next((d for d in store if fs.children(d)), None)
        elif read == "hand":
            seen[read] = HAND_MAIN in fs.entries
        else:
            target = fs.entries.get(T)
            if is_dir(target) and target[2] != fs.euid and fs.euid != "root":  # type: ignore[index]
                return "error EACCES"  # another's 0700 directory
            seen[read] = (target, fs.children(T))
        yield "read " + read
    if seen["hand"]:
        return "hand"
    target, kids = seen["target"]  # type: ignore[misc]
    if MAIN in kids:
        return "founded"
    if seen["authority"]:
        return f"refused {seen['authority']}"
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
    if (
        AUTH not in fs.entries or HIST not in fs.entries
    ):  # both, then S synced, then either written
        for d in (AUTH, HIST):
            if d not in fs.entries:
                fs.mkdir(d)
                yield "mkdir " + d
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
            yield from provision(fs, C)
        opened = yield from door(
            fs, system, ablate
        )  # R2 on the descriptor it writes relative to
        if opened != "ok":
            return opened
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
        certificates = 0o644 if ablate == "certmode" else 0o600
        yield from publish(
            fs, tls, [(f"{tls}/{n}", (n, vid)) for n in IDENTITY], certificates
        )
        yield from publish(
            fs, stage, [(f"{stage}/{n}", (n, vid)) for n in CONFIG], 0o600
        )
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


# D4's store and D5's state beneath S: the directory each creates, D5's state file in it, and the
# ablation that provisions the directory by full path, as release 1 does (`managed_host.cc:235-237`).
CREATORS: dict[str, tuple[str, str | None, str]] = {
    "D4 store": ("agent", None, "storepath"),
    "D5 state": ("producer", "producer/c1", "statepath"),
}


def create_beneath(
    fs: FS, directory: str, file: str | None, by_path: bool, ablate: str
) -> Step:
    """D4's store or D5's state in user mode, the managed file or credential named: R1 first, the
    door's read (D3's gate or D5's lookup; an `S` absent or not the caller's own reads as absence),
    then the door's provisioning call and each name created relative to its descriptor."""
    if fs.euid == "root" and ablate != "root":
        return "refused root"  # R1: nothing implicitly as root
    yield "read " + S
    path = f"{S}/{directory}"
    try:
        if by_path:  # release 1: provision_directory on the full path enters an existing S unchecked
            yield from provision(fs, path)
        else:
            opened = yield from door(fs, False, ablate)
            if opened != "ok":
                return opened
            if path not in fs.entries:  # mkdirat on the door's descriptor
                fs.mkdir(path)
                yield "mkdir " + path
                fs.sync(S)
                yield "sync " + S
        if file is not None:  # openat on the directory's descriptor, O_NOFOLLOW, 0600
            fs.put(f"{S}/{file}", ("state", 0o600))
            yield "create " + file
            fs.sync(path)
            yield "sync " + path
        return "created"
    except FsError as error:
        return "error " + error.code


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
    if any(
        isinstance(v, tuple) and not is_dir(v) and len(v) > 2 and v[2] != 0o600
        for v in values
    ):
        bad.append("a founded file not 0600")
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


BASE: dict[str, object] = {}
P_NAMES: list[str] = []
T_NAMES: list[str] = []
S_NAMES: list[str] = []
AGENT_STORE: dict[str, object] = {}
HOSTS: dict[str, tuple[dict[str, object], str, bool]] = {}


def layout_hosts() -> None:
    """The operator-state names and hosts of the current layout, D1's names in `S`."""
    global BASE, P_NAMES, T_NAMES, S_NAMES, AGENT_STORE, HOSTS
    F, ST = f"{S}/founded", f"{S}/.founding"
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
        f"{F}/{n}"
        for n in (
            "detent-authority.json.new",
            "authority-secrets.json",
            "managed.json",
            "producer.json",
            "managed.json.new",
            "tls/ca.key",
        )
    ]
    S_NAMES = [
        f"{S}/agent/owner.lock",
        f"{S}/producer/0123",
        f"{S}/detent-authority.json",
    ]
    AGENT_STORE = {S: "dir", f"{S}/agent": "dir", f"{S}/agent/owner.lock": "x"}

    # name: (entries, expected outcome, system mode); "run" means founded cleanly.
    HOSTS = {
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
        "secrets only": (
            {**BASE, f"{C}/authority-secrets.json": OPERATOR},
            "run",
            False,
        ),
        **{
            f"operator's {n}": ({**BASE, f"{C}/{n}": OPERATOR}, "run", False)
            for n in (
                "detent-authority.json.new",
                "authority-secrets.json.new",
                "managed.json.new",
                "producer.json.new",
            )
        },
        "S is a link": ({**BASE, S: ("link", "/elsewhere")}, "refused " + S, False),
        "S is a file": ({**BASE, S: OPERATOR}, "refused " + S, False),
        "founded is an operator's file": ({**BASE, F: OPERATOR}, "refused " + F, False),
        "founded is a link": (
            {**BASE, F: ("link", "/elsewhere")},
            "refused " + F,
            False,
        ),
        **{
            f"founded holds an operator's {n[len(F) + 1 :]}": (
                {
                    **BASE,
                    F: "dir",
                    **({f"{F}/tls": "dir"} if "/tls/" in n else {}),
                    n: OPERATOR,
                },
                "refused " + (f"{F}/tls" if "/tls/" in n else n),
                False,
            )
            for n in T_NAMES
        },
        "founded is an empty directory": ({**BASE, F: "dir"}, "run", False),
        "leftover staging with a foreign entry": (
            {**BASE, ST: "dir", f"{ST}/stray": ("stray", "old")},
            "run",
            False,
        ),
        "leftover staging with .new files": (
            {
                **BASE,
                ST: "dir",
                f"{ST}/managed.json.new": ("managed.json", "old"),
                f"{ST}/tls": "dir",
                f"{ST}/tls/ca.key.new": ("ca.key", "old"),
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
        "system mode without S": (
            {"": "dir", C: "dir", R: "dir"},
            "refused " + S,
            True,
        ),
        "user mode without C": (
            {"": "dir", R: "dir"} if MACOS else {"": "dir", S: "dir", R: "dir"},
            "run",
            False,
        ),
        "history without its store": (
            {**BASE, HIST: "dir", f"{HIST}/0": "x"},
            "refused " + HIST,
            False,
        ),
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
    failures, runs = [], 0
    for name, (entries, expected, system) in HOSTS.items():
        if (
            system and MACOS
        ):  # macOS system mode is /var/db/detent, beside C: the first layout
            continue
        before = FS(entries)
        fs, outcome = outcome_on(before, ablate, system)
        guard = [p for p, v in entries.items() if v == OPERATOR]
        runs += 1
        failures += [
            f"host {name}: {why}" for why in judge(before, fs, outcome, expected, guard)
        ]
    return runs, failures


def scenario_principal(ablate: str) -> tuple[int, list[str]]:
    """R1: root's start writes nothing, then the owner's start founds where it may: under
    `--system` beside the account's `S` (N21) and beside a root-owned `S` (the first layout), and in
    user mode with the account's `HOME` (or `XDG_STATE_HOME`, one directory alike) and no `S`, in
    both layouts, on macOS with and without `C`."""
    hosts: list[tuple[str, dict[str, object], bool, bool]] = []
    if not MACOS:
        hosts.append(("--system beside the account's S", BASE, True, True))
        hosts.append(("--system beside a root-owned S", BASE, True, False))
    hosts.append(
        ("user mode, the account's HOME, no S", {"": "dir", R: "dir"}, False, True)
    )
    if MACOS:
        hosts.append(
            (
                "user mode, the account's C, no S",
                {"": "dir", C: "dir", R: "dir"},
                False,
                True,
            )
        )
    runs, failures = 0, []
    for name, entries, system, owners in hosts:
        before = FS(entries)
        if system:
            before.readonly = frozenset({"", C})
        if not owners:  # rc.d's start_precmd before it hands S to the account
            before.entries[S] = before.durable[S] = ("dir", next(_inodes), "root")
        fs = before.clone()
        fs.euid = "root"
        outcome = run_to_end(found(fs, {}, "r", ablate, itertools.count(), system))
        failures += [
            f"host root start, {name}: {why}"
            for why in judge(before, fs, outcome, "refused root", [])
        ]
        runs += 1
        if not owners:
            continue
        fs.euid = ACCOUNT
        outcome = run_to_end(found(fs, {}, "a", ablate, itertools.count(), system))
        failures += [
            f"host the owner's start after root's, {name}: {why}"
            for why in check(fs, outcome)
        ]
        runs += 1
    return runs, failures


def scenario_planted(ablate: str) -> tuple[int, list[str]]:
    """R2's adversary: another user, `mallory`, creates a directory or a link after a user-mode
    start's unlocked reads and before `provision_directory`, at `S` itself or (macOS) at its first
    missing component `C`. At `S` the start is refused naming it and writes nothing beneath it; at
    `C` (outside the invariant: a `HOME` the caller lets another user write) it founds, in an `S`
    that is the caller's own. The model has no permission bits: the kernel decides who may plant."""
    plants: list[tuple[str, object, str]] = [
        (S, "dir", f"refused {S} owned by mallory"),
        (S, ("link", 0), "refused " + S),
    ]
    if MACOS:
        plants.append((C, "dir", "run"))
    runs, failures = 0, []
    for path, kind, expected in plants:
        fs = FS({"": "dir", R: "dir", **({C: "dir"} if MACOS and path == S else {})})
        gen = found(fs, {}, "a", ablate, itertools.count(), False)
        outcome = advance(gen, 3)  # the table's three unlocked reads
        name = f"host planted {'link' if kind != 'dir' else 'directory'} at {path}"
        runs += 1
        if outcome is not None:
            failures.append(f"{name}: {outcome} before the plant")
            continue
        planted = ("dir", next(_inodes), "mallory") if kind == "dir" else kind
        fs.entries[path] = fs.durable[path] = planted
        written: list[str] = []
        record = fs.record

        def recording(
            directory: str, op: Op, record=record, written: list[str] = written
        ) -> None:
            written.append(op[1])
            record(directory, op)

        fs.record = recording  # type: ignore[method-assign]
        outcome = run_to_end(gen)
        beneath = [p for p in written if under(p, path) and p != path]
        if expected == "run":
            failures += [f"{name}: {why}" for why in check(fs, outcome)]
            if not (is_dir(fs.entries.get(S)) and fs.entries[S][2] == ACCOUNT):  # type: ignore[index]
                failures.append(f"{name}: founded in an S that is not the caller's own")
            continue
        if outcome != expected:
            failures.append(f"{name}: {outcome}, not {expected}")
        if beneath:
            failures.append(f"{name}: wrote beneath it {beneath[:2]}")
    return runs, failures


def scenario_stores(ablate: str) -> tuple[int, list[str]]:
    """R1 and R2 at D4's and D5's creations beneath `S`, user mode: a fresh `HOME` creates beneath
    the caller's own `S`; root creates nothing; another user's `S` before the read, or a directory
    or link planted at `S` at every step before `S` exists, is refused naming `S` with nothing
    written beneath it; on macOS a directory planted at `C` leaves `S` the caller's own."""
    runs, failures = 0, []
    for site, (directory, file, by_path_ablation) in CREATORS.items():

        def start(
            fs: FS,
            directory: str = directory,
            file: str | None = file,
            by_path: bool = ablate == by_path_ablation,
        ) -> Step:
            return create_beneath(fs, directory, file, by_path, ablate)

        def written_by(fs: FS) -> list[str]:
            written: list[str] = []
            record = fs.record

            def recording(where: str, op: Op) -> None:
                written.append(op[1])
                record(where, op)

            fs.record = recording  # type: ignore[method-assign]
            return written

        fresh = {"": "dir", R: "dir"}
        fs = FS(fresh)
        outcome = run_to_end(start(fs))
        runs += 1
        mine = all(
            is_dir(fs.entries.get(p)) and fs.entries[p][2] == ACCOUNT  # type: ignore[index]
            for p in (S, f"{S}/{directory}")
        ) and (file is None or f"{S}/{file}" in fs.entries)
        if outcome != "created" or not mine or fs.violations:
            failures.append(f"host {site} fresh: {outcome}, {fs.violations[:1]}")

        before = FS(fresh)
        fs = before.clone()
        fs.euid = "root"
        outcome = run_to_end(start(fs))
        runs += 1
        if outcome != "refused root" or fs.entries != before.entries:
            failures.append(
                f"host {site} as root: {outcome}, not refused root with nothing created"
            )

        fs = FS(fresh)
        fs.entries[S] = fs.durable[S] = ("dir", next(_inodes), "mallory")
        written = written_by(fs)
        outcome = run_to_end(start(fs))
        runs += 1
        beneath = [p for p in written if under(p, S) and p != S]
        if outcome != f"refused {S} owned by mallory" or beneath:
            failures.append(
                f"host {site} beside another's S: {outcome}, wrote {beneath[:2]}"
            )

        plants: list[tuple[str, object, str]] = [
            (S, "dir", f"refused {S} owned by mallory"),
            (S, ("link", 0), "refused " + S),
        ]
        if MACOS:
            plants.append((C, "dir", "created"))
        for path, kind, expected in plants:
            for k in itertools.count():
                fs = FS(fresh)
                gen = start(fs)
                if advance(gen, k) is not None or path in fs.entries:
                    break  # every step before the planted name exists
                if parent(path) not in fs.entries:
                    continue  # the adversary plants only in a directory that exists
                planted = ("dir", next(_inodes), "mallory") if kind == "dir" else kind
                fs.entries[path] = fs.durable[path] = planted
                written = written_by(fs)
                outcome = run_to_end(gen)
                runs += 1
                name = f"host {site} planted {'link' if kind != 'dir' else 'directory'} at {path} after {k}"
                if outcome != expected:
                    failures.append(f"{name}: {outcome}, not {expected}")
                beneath = [p for p in written if under(p, path) and p != path]
                if expected == "created":
                    if not (is_dir(fs.entries.get(S)) and fs.entries[S][2] == ACCOUNT):  # type: ignore[index]
                        failures.append(
                            f"{name}: created in an S that is not the caller's own"
                        )
                elif beneath:
                    failures.append(f"{name}: wrote beneath it {beneath[:2]}")
    return runs, failures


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


# Readers of S (B9, B10). The callers: S's owner (the user, or the service account under
# --system), another local user, root. A caller locates S (user mode needs XDG_STATE_HOME or HOME,
# config.cc:55-65), lstats it, and reads in it only when it owns it; anything else is absence.
CALLERS = ("owner", "other", "root")
READS = (
    "authority start",
    "authority --status",
    "agent run",
    "detent get",
    "agent --status",
    "detent set",
)


def release1(read: str, hand: bool) -> str:
    """Release 1 with nothing named and no `detent-agent.json` (C7 drops the RPM's)."""
    return {
        "authority start": "run C"
        if hand
        else "refused no configuration file",  # main.cc:128
        "authority --status": "status C"
        if hand
        else "status defaults",  # main.cc:325-337
        "agent run": "refused no source",  # agent main.cc:168
        "detent get": "refused no source",  # agent main.cc:302-303
        "agent --status": "status",  # agent main.cc:192-215, no generation line
        "detent set": "refused unknown command",  # agent main.cc:425-426
    }[read]


def design_read(
    read: str, system: bool, caller: str, env: str, host: str, ablate: str
) -> str:
    """The design's answer (D1, D3, D5): S is the caller's only when it locates and owns it."""
    if (
        not system and env == "nohome"
    ):  # XDG_CONFIG_HOME set; HOME, XDG_STATE_HOME unset
        if ablate == "b10":
            return "error cannot locate state directory"  # config.cc:65
        view = "absent"
    elif (
        not system and caller == "other"
    ):  # another user's HOME: lstat of S fails EACCES
        if ablate == "b10":
            return "error EACCES"  # std::filesystem::exists, config.cc:101,128
        view = "absent"
    elif caller == "owner":
        view = "mine"
    else:
        view = "foreign"  # present and another's: never read
    founded = host == "founded" and view == "mine"

    # the private reader admits files the caller or root owns (config_trust_internal.hh:154-156)
    def own(answer: str) -> str:
        return answer if caller == "owner" else "error private configuration ownership"

    if read == "authority start":
        if host == "hand":
            return "run C"
        if founded:
            return own("run founded")
        if view == "mine":
            return "found"
        if caller == "root":  # R1, before any read in S
            return "refused root"
        if view == "foreign":  # R2 (N21)
            return f"refused {S} owned by {ACCOUNT}"
        return "refused no configuration file"
    if read == "authority --status":
        if host == "hand":
            return "status C"
        return own("status founded") if founded else "status defaults"
    managed = founded  # D3's gate, S/founded/managed.json
    generation = managed or (system and ablate != "b9")  # B9: the system agent's store
    if read == "agent run":
        return own("run managed") if managed else "refused no source"
    if read == "detent get":
        return "read agent store" if generation else "refused no source"
    if read == "agent --status":
        return "status +generation" if generation else "status"
    return own("set applied") if founded else "refused no producer credential"


def scenario_readers(ablate: str) -> tuple[int, list[str]]:
    runs, failures = 0, []
    got: dict[tuple[str, str, str, str], str] = {}
    for mode, env in (("system", ""), ("user", "home"), ("user", "nohome")):
        for caller in CALLERS:
            for host in ("founded", "fresh", "hand"):
                for read in READS:
                    answer = design_read(
                        read, mode == "system", caller, env, host, ablate
                    )
                    got[(f"{mode} {env}".strip(), caller, host, read)] = answer
                    was = release1(read, host == "hand")
                    case = f"readers {f'{mode} {env}'.strip()} {caller} {host}: {read}"
                    runs += 1
                    if answer.startswith("error"):  # an unreachable S is absence
                        failures.append(f"{case}: {answer}")
                    # a host release 1 can have, or one whose founding the caller cannot see
                    kept = host != "founded" or caller != "owner"
                    if (
                        kept
                        and not was.startswith("refused")
                        and answer.split(" +")[0] != was
                    ):
                        failures.append(f"{case}: {answer}, release 1 {was}")
                    if caller != "owner" and answer in ("found", "run founded"):
                        failures.append(
                            f"{case}: {answer} by a caller that does not own S"
                        )
    owner = {
        "authority start": "run founded",
        "authority --status": "status founded",
        "agent run": "run managed",
        "detent get": "read agent store",
        "agent --status": "status +generation",
        "detent set": "set applied",
    }
    for mode in ("system", "user home"):
        for read, want in owner.items():
            if got[(mode, "owner", "founded", read)] != want:
                failures.append(f"readers {mode} owner founded: {read}: not {want}")
        if got[(mode, "owner", "fresh", "authority start")] != "found":
            failures.append(f"readers {mode} owner fresh: does not found")
    for caller in ("other", "root"):  # B9: a reader outside the account never needs S
        for read in ("detent get", "agent --status"):
            answer, account = got[("system", caller, "founded", read)], owner[read]
            if answer != account:
                failures.append(
                    f"readers system {caller} founded: {read}: {answer}, not {account}"
                )
    runs_l, bad_l = lifecycle_starts(ablate)
    return runs + runs_l, failures + bad_l


def lifecycle_starts(ablate: str) -> tuple[int, list[str]]:
    """The oracle's authority start equals the lifecycle's `found()` (R1, R2) for S's owner and root,
    on a fresh and a founded host, under --system (the first layout) and in user mode (both)."""
    runs, failures = 0, []
    for macos in (False, True):
        set_layout(ablate, macos)
        for system in (False,) if macos else (True, False):
            mode = "system" if system else "user home"
            base = FS(BASE if system else {"": "dir", R: "dir"})
            if system:
                base.readonly = frozenset({"", C})
            founded = base.clone()
            run_to_end(found(founded, {}, "o", ablate, itertools.count(), system))
            for host, initial in (("fresh", base), ("founded", founded)):
                for caller, euid in (("owner", ACCOUNT), ("root", "root")):
                    want = design_read(
                        "authority start", system, caller, "home", host, ablate
                    )
                    fs = initial.clone()
                    fs.euid = euid
                    got = run_to_end(
                        found(fs, {}, "s", ablate, itertools.count(), system)
                    )
                    same = (
                        want in ("found", "run founded")
                        if got == "run"
                        else got == want
                    )
                    runs += 1
                    if not same:
                        where = "macOS " if macos else ""
                        failures.append(
                            f"readers {where}{mode} {caller} {host}: authority start: "
                            f"lifecycle {got}, design {want}"
                        )
    return runs, failures


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--ablate", choices=ABLATIONS, default=None)
    args = parser.parse_args()
    status = 0
    for ablate in [args.ablate] if args.ablate else ABLATIONS:
        total, failures, hosts, host_bad, states, op_bad = 0, [], 0, [], 0, []
        for macos in (False, True):
            set_layout(ablate, macos)
            where = "macOS user mode: " if macos else ""
            fresh = FS({"": "dir", R: "dir"})
            initials = [("fresh", fresh)]
            if (
                not macos
            ):  # macOS's C/state needs C: its agent store is the fresh host's
                initials.append(
                    ("agent store present", FS({"": "dir", R: "dir", **AGENT_STORE}))
                )
            for name, initial in initials:
                for power in (False, True):
                    runs, bad = scenario_kill(initial, ablate, power)
                    total += runs
                    failures += [f"{where}{name}: {b}" for b in bad]
                if not macos:  # the flock's interleavings do not depend on where S lies
                    runs, bad = scenario_two(initial, ablate, sample=800)
                    total += runs
                    failures += [f"{name}: {b}" for b in bad]
            if not macos:
                runs, bad = scenario_late(fresh, ablate)
                total += runs
                failures += [f"fresh: {b}" for b in bad]
            scenarios = [
                scenario_hosts,
                scenario_principal,
                scenario_planted,
                scenario_stores,
            ]
            for scenario in scenarios:
                runs, bad = scenario(ablate)
                hosts += runs
                host_bad += [where + b for b in bad]
            runs, bad = scenario_operator(ablate)
            states += runs
            op_bad += [where + b for b in bad]
        readers, reader_bad = scenario_readers(ablate)
        holds = not failures and not host_bad and not op_bad and not reader_bad
        hosts_ok = hosts - len({f.split(":")[0] for f in host_bad})
        op_ok = states - len({f.split(": ")[0] for f in op_bad})
        readers_ok = readers - len({f.rsplit(": ", 1)[0] for f in reader_bad})
        print(
            f"{ablate:9} runs {total:7}  failures {len(failures):6}  hosts {hosts_ok}/{hosts}"
            f"  operator states {op_ok}/{states}  readers {readers_ok}/{readers}"
        )
        for line in failures[:2] + host_bad[:2] + op_bad[:2] + reader_bad[:2]:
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

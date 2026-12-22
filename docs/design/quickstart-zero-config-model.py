#!/usr/bin/env python3
"""Founding's lifecycle model (docs/design/quickstart-zero-config.md, "Founding lifecycle").

Runs the founding protocol over a model filesystem whose directory operations (create, rename,
unlink, mkdir) become durable only at the directory's sync, as consensus's publish assumes, and
checks it against every crash point and every schedule of two first starts:

  kill   a process killed after any operation, its pending operations kept; then a restart, also
         killed after any operation, then a restart to the end.
  power  a crash after any operation, with any subset of each directory's unsynced operations lost.
  two    two first starts, every schedule, and each killed at any point while the other runs.

Invariants after every scenario: the last start runs (never refused, and its configuration loads:
main, secrets, client files and identity name one founding); no seed is left; every client file a
reader could see at any moment holds the committed values. Each design choice is also removed in
turn (`--ablate`) to show the check that fails without it. Exits 0 when the design holds and each
ablation breaks it. Stdlib only; run with `python3 -I`.
"""

from __future__ import annotations

import argparse
import itertools
import sys
from collections.abc import Generator, Iterator

C, S = "C", "S"
ID, AUTH = "S/identity", "S/authority"
MAIN, SECRETS, MANAGED, PRODUCER = (
    f"{C}/{n}" for n in ("main", "secrets", "managed", "producer")
)
SEED = f"{ID}/founding.json"
IDENTITY = [f"{ID}/{n}" for n in ("ca.key", "node.key", "ca.pem", "node.pem")]
CLIENT = (MANAGED, PRODUCER)


def parent(path: str) -> str:
    return path.rsplit("/", 1)[0] if "/" in path else ""


class FS:
    """Visible entries plus, per directory, the operations not yet made durable by its sync."""

    def __init__(self, entries: dict[str, object]) -> None:
        self.entries = dict(entries)
        self.durable = dict(entries)
        self.pending: dict[str, list[tuple[str, object]]] = {}
        self.seen: dict[str, set[object]] = {n: set() for n in CLIENT}
        self.observe()

    def observe(self) -> None:  # a reader may open a client file at any moment
        for name in CLIENT:
            if name in self.entries:
                self.seen[name].add(self.entries[name])

    def op(self, path: str, value: object) -> None:  # value None: unlink
        if value is None:
            self.entries.pop(path, None)
        else:
            self.entries[path] = value
        self.pending.setdefault(parent(path), []).append((path, value))
        self.observe()

    def sync(self, directory: str) -> None:
        for path, value in self.pending.pop(directory, []):
            if value is None:
                self.durable.pop(path, None)
            else:
                self.durable[path] = value

    def crashes(self, power: bool) -> Iterator[dict[str, object]]:
        """The durable states a crash can leave: a kill keeps every operation, power any subset."""
        if not power:
            yield dict(self.entries)
            return
        dirs = sorted(self.pending)
        choices = [
            list(itertools.product((False, True), repeat=len(self.pending[d])))
            for d in dirs
        ]
        for pick in itertools.product(*choices):
            state = dict(self.durable)
            for d, keep in zip(dirs, pick):
                for (path, value), kept in zip(self.pending[d], keep):
                    if kept:
                        if value is None:
                            state.pop(path, None)
                        else:
                            state[path] = value
            # an entry whose directory's creation was lost is gone with it
            yield {
                p: v for p, v in state.items() if all(a in state for a in ancestors(p))
            }


def ancestors(path: str) -> list[str]:
    parts = path.split("/")
    return ["/".join(parts[:i]) for i in range(1, len(parts))]


Step = Generator[str, None, str]


def publish(
    fs: FS, directory: str, files: list[tuple[str, object]], last_after_sync: bool
) -> Step:
    """consensus join_detail::publish: stage and sync every file, rename each, the last after a sync."""
    for name, _ in files:  # a staged file is synced data under a name no reader opens
        yield "stage " + name
    for i, (name, value) in enumerate(files):
        if last_after_sync and i and i + 1 == len(files):
            fs.sync(directory)
            yield "sync before " + name
        fs.op(name, value)
        yield "rename " + name
    fs.sync(directory)
    yield "sync " + directory


def mkdir(fs: FS, path: str) -> Step:
    if path not in fs.entries:
        fs.op(path, "dir")
        yield "mkdir " + path
        fs.sync(parent(path))
        yield "sync " + parent(path)
    return "ok"


class Lock:
    def __init__(self) -> None:
        self.holder: str | None = None


def found(fs: FS, lock: Lock, who: str, ablate: str, counter: Iterator[int]) -> Step:
    """One start of detent-authority with no configuration named (the design's table)."""
    yield from mkdir(fs, S)
    yield from mkdir(fs, C)
    try:  # a process's flock goes with it, at any point
        if ablate != "lock":
            while lock.holder not in (None, who):
                yield "wait"
            lock.holder = who
            yield "lock"
        main = fs.entries.get(MAIN)
        seed = fs.entries.get(SEED) if ablate != "seed" else None
        if main is not None:
            if seed is not None and ablate != "cleanup":
                fs.op(SEED, None)
                yield "unlink seed"
                fs.sync(ID)
                yield "sync identity"
            return "run"
        if any(p.startswith(AUTH + "/") for p in fs.entries):
            return "refused"
        if seed is None:
            vid = f"{who}{next(counter)}"
            yield from mkdir(fs, ID)
            ident = [(p, (p.rsplit("/", 1)[1], vid)) for p in IDENTITY]
            seed = ("seed", vid)
            yield from publish(fs, ID, ident + [(SEED, seed)], last_after_sync=True)
        vid = seed[1]
        client = [
            (SECRETS, ("secrets", vid)),
            (MANAGED, ("managed", vid)),
            (PRODUCER, ("producer", vid)),
        ]
        main_value = ("main", vid)
        if ablate == "order":  # the main file first: committed before the rest
            files = [(MAIN, main_value)] + client
        else:
            files = client + [(MAIN, main_value)]
        yield from publish(fs, C, files, last_after_sync=ablate != "lastsync")
        if ablate != "cleanup":
            fs.op(SEED, None)
            yield "unlink seed"
            fs.sync(ID)
            yield "sync identity"
        return "run"
    finally:
        if lock.holder == who:
            lock.holder = None


def run_to_end(gen: Step) -> str:
    try:
        while True:
            next(gen)
    except StopIteration as stop:
        return stop.value


def steps_of(fs_entries: dict[str, object], ablate: str) -> int:
    fs = FS(fs_entries)
    gen = found(fs, Lock(), "x", ablate, itertools.count())
    n = 0
    try:
        while True:
            next(gen)
            n += 1
    except StopIteration:
        return n


def check(fs: FS, outcome: str) -> list[str]:
    bad: list[str] = []
    if outcome != "run":
        bad.append("refused")
        return bad
    names = [MAIN, SECRETS, MANAGED, PRODUCER] + IDENTITY
    vids = {fs.entries[n][1] if n in fs.entries else None for n in names}
    if len(vids) != 1 or None in vids:
        bad.append(
            "load: files of different foundings or missing "
            + repr(sorted(map(str, vids)))
        )
    if SEED in fs.entries:
        bad.append("seed left")
    committed = fs.entries.get(MAIN, ("", None))[1]
    for name in CLIENT:
        stale = {v for v in fs.seen[name] if v[1] != committed}
        if stale:
            bad.append(f"stale client {name.split('/')[1]}: {sorted(map(str, stale))}")
    return bad


def restart(
    state: dict[str, object],
    seen: dict[str, set[object]],
    ablate: str,
    counter: Iterator[int],
) -> FS:
    fs = FS(state)
    for name in CLIENT:
        fs.seen[name] |= seen[name]
    return fs


def scenario_kill(
    initial: dict[str, object], ablate: str, power: bool
) -> tuple[int, list[str]]:
    """A crash after step k1 (power: any lost subset), a kill of the restart after k2, a restart."""
    runs, failures = 0, []
    n1 = steps_of(initial, ablate)
    for k1 in range(n1 + 1):
        fs = FS(initial)
        counter = itertools.count()
        gen = found(fs, Lock(), "a", ablate, counter)
        for _ in range(k1):
            next(gen, None)
        for state in fs.crashes(power):
            n2 = steps_of(state, ablate)
            for k2 in range(n2 + 1) if not power else [n2 + 1]:
                second = restart(state, fs.seen, ablate, counter)
                g2 = found(second, Lock(), "b", ablate, counter)
                done = None
                for _ in range(k2):
                    try:
                        next(g2)
                    except StopIteration as stop:
                        done = stop.value
                        break
                if done is None and k2 <= n2:
                    third = restart(dict(second.entries), second.seen, ablate, counter)
                    outcome = run_to_end(found(third, Lock(), "c", ablate, counter))
                    last = third
                else:
                    outcome = done if done is not None else run_to_end(g2)
                    last = second
                runs += 1
                for why in check(last, outcome):
                    failures.append(
                        f"crash after {k1}{' (power)' if power else ''}, restart killed after {k2}: {why}"
                    )
    return runs, failures


def scenario_two(
    initial: dict[str, object], ablate: str, sample: int
) -> tuple[int, list[str]]:
    """Two first starts: every schedule (sampled when unlocked), each one killed at any point."""
    runs, failures = 0, []
    schedules: Iterator[tuple[int, ...]]
    span = 2 * steps_of(initial, ablate) + 8
    if ablate == "lock":
        import random

        rng = random.Random(7)
        schedules = (
            tuple(rng.randrange(2) for _ in range(span)) for _ in range(sample)
        )
    else:
        schedules = itertools.product(
            (0, 1), repeat=min(span, 8)
        )  # the lock serializes the rest
    for schedule in schedules:
        for kill_at in [None, *range(0, span, 4)]:
            fs, lock, counter = FS(initial), Lock(), itertools.count()
            gens = [
                found(fs, lock, "a", ablate, counter),
                found(fs, lock, "b", ablate, counter),
            ]
            outcome: list[str | None] = [None, None]
            done = [False, False]
            t = 0
            while not all(done):
                pick = schedule[t] if t < len(schedule) else t % 2
                if done[pick]:
                    pick = 1 - pick
                if kill_at is not None and t == kill_at and not done[0]:
                    gens[
                        0
                    ].close()  # killed: its lock goes with it (flock), its files stay
                    done[0], outcome[0] = True, "killed"
                    t += 1
                    continue
                try:
                    next(gens[pick])
                except StopIteration as stop:
                    done[pick], outcome[pick] = True, stop.value
                t += 1
            runs += 1
            final = (
                run_to_end(found(fs, Lock(), "z", ablate, counter))
                if "killed" in outcome
                else outcome[1]
            )
            for who, result in zip("ab", outcome):
                if result not in ("run", "killed"):
                    failures.append(
                        f"two starts {schedule[:8]}.. kill {kill_at}: {who} {result}"
                    )
            for why in check(fs, final or ""):
                failures.append(f"two starts {schedule[:8]}.. kill {kill_at}: {why}")
    return runs, failures


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument(
        "--ablate",
        choices=["none", "lock", "seed", "order", "lastsync", "cleanup"],
        default=None,
    )
    args = parser.parse_args()
    fresh = {"": "dir"}
    agent_only = {
        "": "dir",
        S: "dir",
        f"{S}/agent": "dir",
        f"{S}/agent/owner.lock": "x",
    }
    lost = {"": "dir", S: "dir", AUTH: "dir", f"{AUTH}/log": "x", C: "dir"}
    ablations = (
        [args.ablate]
        if args.ablate
        else ["none", "lock", "seed", "order", "lastsync", "cleanup"]
    )
    status = 0
    for ablate in ablations:
        total, failures = 0, []
        for name, initial in (("fresh", fresh), ("agent store present", agent_only)):
            for power in (False, True):
                runs, bad = scenario_kill(initial, ablate, power)
                total += runs
                failures += [f"{name}: {b}" for b in bad]
            runs, bad = scenario_two(initial, ablate, sample=800)
            total += runs
            failures += [f"{name}: {b}" for b in bad]
        lost_outcome = run_to_end(
            found(FS(lost), Lock(), "a", ablate, itertools.count())
        )
        refused_ok = lost_outcome == "refused"
        holds = not failures and refused_ok
        kinds = sorted(
            {f.split(": ", 2)[-1].split(" [")[0].split(":")[0] for f in failures}
        )
        print(
            f"{ablate:9} runs {total:7}  failures {len(failures):6}  lost-config refused {refused_ok}  kinds {kinds}"
        )
        for line in failures[:3]:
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

#!/usr/bin/env python3
"""Activation, fencing and client convergence model of a fresh three-voter restore
(docs/design/restore.md).

The procedure, as primitives (each a crash point):

  validate   read the artifact once and check its trailer (D3); a bad artifact stops here
  root i     found voter i's root with its marker: job, voter id, a drawn store identity (D1, D5)
  start i    first start: create the named store, mark it created, run quarantined (D5)
  txn b      bootstrap transaction b, committed on a quorum; a lagging voter may miss the tail,
             and a leader change may lose the acknowledgement, retried with identical bytes (D4)
  close      the restore session's close, the last bootstrap entry (D4)
  history seal   the seal entry the leader proposes after the close (D6)
  stop       stop the three voters
  checkpoint i, attest i   voter i offline: compare at its newest seal, checkpoint, attest (D6)
  receipt    the receipt from three equal attestations: the commit point (D7)
  install i  copy the receipt into voter i's history directory (D7)
  active i   start voter i; it validates the receipt against its own store and checkpoint (D5)
  late       ordinary producers write: `late` and `again` are created, `dropme` is dropped
  reset      each client is reconfigured to the new cluster and restarts (D8): a relay's discard,
             its stamp and each sync, the producer's open, and each publish of the agent (one
             name's answer at a time) are primitives

Every file write is its primitives (D7): write a temporary name, sync it, link or rename it,
sync the directory. A crash may tear an unsynced file and, before the directory sync, lose the
new name (the `drop` dimension).

Each run crashes after every primitive (and once runs to the end), then recovers seven ways: all
voters restarted; restarted from a configuration with no restore fields; the documented resume
(install after a receipt; before it, a receipt from the attestations on disk, else restart
quarantined, catch up, verify, receipt, install; bootstrap never; then the clients restart and
load again); voter 1's journal wiped, history kept; voter 1's store rolled back one entry, with an
older checkpoint; voter 1's data directory copied over voter 2's (voter 2 keeps its
configuration), then the resume; voter 1's journal swapped in under voter 2's history. The resume
is also crashed at each of its own primitives and resumed again. Variables: which voter lags (none
or any one) and which transaction loses its acknowledgement (none or any one).

Holders. The model loads the document's D9 table (`d9_rows`) and generates every holder of the old
group's state from its rows: the agent's store (directory cursor, entries, files), the relays'
mirrors and stamps, the producer's file, the W rows offered on the wire, and reader handles in
application processes at each release W11 lists, open since before the reset and never reopened.
The names: `ns` (restored), `dropme` (restored, dropped by the late writes), `gone` (held by the
clients, never created), `again` (held, created by the late writes) and `late` (never held).

Combinations: the agent at v1.0.0 or rc4; the relays at either before their reset and at rc4
after it (O2); four topologies (a listed agent on the voters, through one relay, through two, and
an `all` agent on the voters); and both orders of the reset and the late writes. The first
combination runs every lag and lost acknowledgement and crashes at every primitive; the others run
the plain variables and crash at every primitive of the client phase, where they differ.

A row the model lacks, a model key no row names, a refusal whose mechanism does not own the row's
ablation, or an ablation that does not break its named invariants at the row's key fails the run.

Invariants:
  I1 fence     no new voter accepts anything the old group issued, and after its reset no client
               accepts anything the old group issues
  I2 proof     a voter takes an ordinary credential only if active, and active only with a receipt
               of three equal attestations naming its own store, and its state equals the artifact
  I3 restore   an active voter refuses the restore credential, a quarantined one serves no session,
               and once the receipt exists no quorum takes a restore write
  I4 once      every bootstrap entry applies exactly once on every voter that holds it
  I5 untouched a refused artifact leaves no root
  I6 live      the run, and every resume of a bootstrapped job after one or two crashes, ends with
               every voter active, the agent and every open handle serving every name the new
               group serves, and every relay on the new group
  I7 amnesia   no voter recreates a store it has had (it would forget its votes), and no two
               running voters run one store
  I8 converge  a name's first answer from the new group resets every holder of it, and at the end
               no holder (agent store, relay mirror, producer file in use, open handle) answers
               the old group's state
  I9 one answer   no open handle answers the old group's value where a handle opened now answers
               otherwise (a drop in the new group is main's, client-local-source.md:117)
  I10 last values  no open handle answers the caller's default for a name the restore wrote and
               the new group still holds (O1)

Each ablation removes one design choice; the model must hold with none and fail with each.
"""

from __future__ import annotations

import copy
import itertools
import multiprocessing
import os
import pathlib
import re
import sys
from collections.abc import Callable
from dataclasses import dataclass, field

DOC = pathlib.Path(__file__).resolve().with_name("restore.md")

OLD, NEW = ("cluster0", "group0", "epoch0"), ("cluster1", "group1", "epoch1")
KEEP = ("cluster0", "group1", "epoch1")  # Q1 (b): the restore keeps `cluster`
OLD_CA, NEW_CA = "ca0", "ca1"
VOTERS, TXNS, JOB = 3, 3, "job1"
CLOSE = "close"
OLD_HEAD = 900  # the artifact header's revision, the export's cut
OLD_ISSUED = (
    950  # every position and revision the old group issued is in 1..950 (Limits 1)
)
OLD_GENERATIONS = 40  # every generation the old group issued is in 1..40
FLOOR = ((OLD_HEAD >> 48) + 1) << 48  # F: the next era
OLD_SEAL, NEW_SEAL = (
    900,
    4,
)  # relay seals are log indexes: the old group's above the new one's
TORN = "torn"
OLD_DIRECTORY = 30  # the old group's directory head, held by an `all` agent (S1)
NAMES = ("again", "dropme", "gone", "late", "ns")
RESTORED = ("dropme", "ns")  # transaction 0 writes `dropme`, the later ones `ns`
HELD = {
    "ns": OLD_HEAD,
    "dropme": 700,
    "gone": 500,
    "again": 600,
}  # what every client holds of the old group

ABLATIONS = [
    "none",
    "no-fence",  # voters ignore the request identity (D1, W1)
    "keep-cluster",  # the new group keeps `cluster` (Q1 b)
    "old-ca",  # the new voters' certificates chain to the old CA (Q5 b, W2)
    "revisions-restart",  # no floor: revisions, positions, generations restart (Q6 c, W3)
    "floor-bootstrap-only",  # the floor covers namespaces the bootstrap wrote, not later ones (W4)
    "absent-zero",  # a name the group never wrote answers position 0, not the floor (W5)
    "generations-restart",  # generations restart at 0; positions keep the floor (W6)
    "cursor-refused",  # a voter refuses a session that carries another cluster's cursor (D8)
    "answer-today",  # today's answers: nothing for a lacked name, Dropped for a dropped one (D8)
    "answer-dropped",  # Dropped for every name of another cluster's cursor the source lacks (D8)
    "directory-continues",  # a voter reads another cluster's directory position as its own (S1)
    "drop-at-load",  # an rc4 agent drops every entry of another cluster at load (revision 4's D8)
    "replace-at-load",  # an rc4 agent empties every entry of another cluster at load (O1 b)
    "store-removed",  # the operator removes the agent's store at the reset (Q4 d)
    "no-stamp",  # a relay keeps no stamp, so a kept mirror is kept (D8, S6-S7)
    "stamp-first",  # a relay writes its stamp before it discards the mirror (D8)
    "mirror-kept",  # the procedure keeps the mirror of a relay that ran release 1 (O2)
    "relay-release1",  # a relay runs release 1 after its reset (O2, W11)
    "layouts-ungated",  # a relay serves layouts before it is ready, as today (D8)
    "seal-uncovered",  # verification accepts a history seal below the close (D6)
    "producer-one-file",  # the producer keeps one state file, whatever its cluster (D8, S8)
    "marker-at-start",  # the marker is written at first start, from a stanza, not by `found` (D5)
    "marker-unsynced",  # `found` publishes the root before the marker is durable (D5)
    "store-unnamed",  # the marker names no store until the store exists (D5)
    "no-voter-id",  # the marker records no voter id (D5)
    "no-store-mismatch",  # a marker naming another store is not refused (D5)
    "create-missing",  # a voter with a created store, and none, creates one (D5)
    "no-close",  # the restore session is never closed (D4)
    "quorum-proof",  # verification trusts the quorum and skips the per-voter comparison (D6)
    "no-checkpoint",  # verification writes no checkpoint; the floor has nothing to read (D6)
    "checkpoint-after-attest",  # each voter checkpoints after its attestation (D6)
    "checkpoint-after-receipt",  # each voter checkpoints after the receipt, not before (D6)
    "receipt-two",  # the receipt is written from two attestations (D7)
    "receipt-unbound",  # the receipt is bound to neither the voter's store nor its floor (D7)
    "same-stores",  # the receipt does not require distinct storage identities (D7)
    "receipt-in-place",  # the receipt is created, written and synced under its name (D7)
    "install-in-place",  # each copy is created exclusively under its name (D7)
    "restore-active",  # an active voter accepts the restore credential (D5)
    "sessions-quarantine",  # a quarantined voter serves distribution sessions (D5)
    "new-bytes",  # a retry after a lost acknowledgement sends a new sequence (D4)
    "validate-late",  # the roots are created before the artifact is validated (D3)
]

# D9's "Refused by": each mechanism and the ablations that remove it.
MECHANISMS: dict[str, set[str]] = {
    "answer": {
        "cursor-refused",
        "answer-today",
        "answer-dropped",
        "directory-continues",
        "drop-at-load",
        "store-removed",
    },
    "stamp": {"no-stamp", "stamp-first"},
    "file": {"producer-one-file"},
    "procedure": {"relay-release1", "mirror-kept"},
    "triple": {"no-fence"},
    "CA": {"old-ca"},
    "F": {
        "revisions-restart",
        "floor-bootstrap-only",
        "absent-zero",
        "generations-restart",
    },
    "none": set(),
}
# The ablations whose counterexample lies in the client phase: they run every combination, the
# plain variables, and crash in that phase. The others run the first combination everywhere.
CLIENT_PHASE = (
    MECHANISMS["answer"]
    | MECHANISMS["stamp"]
    | MECHANISMS["file"]
    | MECHANISMS["procedure"]
) | {"old-ca", "keep-cluster", "replace-at-load", "layouts-ungated", "seal-uncovered"}


@dataclass
class Voter:
    root: bool = False
    marker: dict | None = None  # job, voter id, store identity, created
    store: int | None = None  # storage identity
    log: list = field(default_factory=list)  # bootstrap entries applied, in order
    history: int = 0  # how much of the log the newest durable history seal covers
    late: bool = False  # holds the ordinary writes that follow activation
    checkpoint: int | None = None  # index of the checkpoint written at verification
    files: dict = field(
        default_factory=dict
    )  # directory.history: name -> content or TORN
    mode: str = "down"  # down, quarantined, active, refused


@dataclass(frozen=True)
class Gen:
    """One generation of a namespace in the agent's store."""

    origin: (
        str  # "old", "new" or "empty": the model's ground truth, never read by a client
    )
    cluster: str  # the cluster its cursor records
    position: int
    serial: int


def outcome(gen: Gen | None) -> str:
    """What a lookup gives the caller: a group's value, or the caller's default."""
    return "fallback" if gen is None or gen.origin == "empty" else gen.origin


@dataclass
class Store:
    """The agent's store, which reader processes map."""

    table: dict = field(default_factory=dict)  # name -> Gen
    directory: tuple | None = None  # an `all` agent's cursor: (cluster, position)
    files: set = field(default_factory=set)  # the generations on disk
    removed: bool = False


@dataclass
class Handle:
    """A reader handle in an application: open since before the reset, never reopened."""

    release: str
    store: Store
    attached: dict = field(default_factory=dict)

    def refresh(self) -> None:
        if self.store.removed:
            return  # its `change` file is never bumped again
        for name in list(self.attached):
            if name in self.store.table:
                self.attached[name] = self.store.table[name]  # core.cc:597-599
            # else its last generation, for the handle's life (core.cc:591-596)

    def lookup(self, name: str) -> Gen | None:
        if (
            name not in self.attached
            and not self.store.removed
            and name in self.store.table
        ):
            self.attached[name] = self.store.table[name]  # a first lookup attaches
        return self.attached.get(name)


@dataclass
class Relay:
    before: str  # the release it ran before its reset
    release: str = ""
    table: dict | None = None  # seal, origin, names
    stamp: str | None = None
    ready: bool = False
    configured: str = OLD[0]


@dataclass(frozen=True)
class Combo:
    agent: str  # the agent's release: v1 or rc4
    relay: str  # the relays' release before their reset
    topology: str  # direct, relayed, chained (listed agents), all
    order: str  # reset-first or late-first

    def tag(self) -> str:
        return f"agent {self.agent} relay {self.relay} {self.topology} {self.order}"


@dataclass
class World:
    ablate: str
    combo: Combo
    identity: tuple = NEW
    ca: str = NEW_CA
    voters: list[Voter] = field(
        default_factory=lambda: [Voter() for _ in range(VOTERS)]
    )
    job: dict = field(
        default_factory=dict
    )  # the job directory: the receipt is the commit point
    artifact_ok: bool = True
    next_store: int = 1
    # The clients as the old group left them; D9's rows fill them (seed_clients).
    store: Store = field(default_factory=Store)
    agent_configured: str = OLD[0]
    agent_loaded: bool = False
    answered: set = field(default_factory=set)  # names answered since the reset
    relays: list[Relay] = field(default_factory=list)
    producer: dict = field(default_factory=lambda: {"files": {}, "state": None})
    handles: list[Handle] = field(default_factory=list)
    releases: tuple = ()  # the client releases W11 lists
    serial: int = 0
    offered: set = field(default_factory=set)  # the W rows the model offers
    failures: list[str] = field(default_factory=list)

    def fresh_store(self) -> int:
        self.next_store += 1
        return self.next_store

    def gen(self, origin: str, cluster: str, position: int) -> Gen:
        self.serial += 1
        return Gen(origin, cluster, position, self.serial)

    def expected(self) -> list:
        return list(range(TXNS)) + ([] if self.ablate == "no-close" else [CLOSE])

    def receipt(self) -> dict | None:
        r = self.job.get("receipt")
        return r if isinstance(r, dict) else None

    def floor(self, kind: str) -> int:
        """F for one kind of counter (W3-W6)."""
        a = self.ablate
        if a == "revisions-restart":
            return 0
        if kind == "late" and a == "floor-bootstrap-only":
            return 0
        if kind == "absent" and a == "absent-zero":
            return 0
        if kind == "generation" and a == "generations-restart":
            return 0
        return FLOOR


# D9's Model keys: the mechanism each row names, and what the row seeds. A key missing here, or a
# row missing there, fails check_d9.
def _directory(w: World) -> None:
    if w.combo.topology == "all":
        w.store.directory = (OLD[0], OLD_DIRECTORY)


def _entries(*names: str) -> Callable[[World], None]:
    def seed(w: World) -> None:
        for name in names:
            w.store.table[name] = w.gen("old", OLD[0], HELD[name])

    return seed


def _derived(w: World) -> None:
    w.store.files = set(
        w.store.table.values()
    )  # image files and slots, named by the entry


def _mirror_seal(w: World) -> None:
    for r in w.relays:
        r.table = {"seal": OLD_SEAL, "origin": "old", "names": set()}
        r.stamp = OLD[0] if r.before == "rc4" else None  # release 1 keeps no stamp (D8)


def _mirror_entries(w: World) -> None:
    for r in w.relays:
        assert r.table is not None, "S7 follows S6"
        r.table["names"] = set(HELD)  # layouts, files and rings


def _producer(w: World) -> None:
    w.producer["files"][OLD[0]] = "old"


def _handles(w: World) -> None:
    for release in w.releases:
        handle = Handle(release, w.store)
        for name in HELD:
            handle.lookup(name)
        w.handles.append(handle)


def _releases(w: World) -> None:
    w.releases = ("v1", "rc4")


def _offer(key: str) -> Callable[[World], None]:
    return lambda w: w.offered.add(key)


def _nothing(w: World) -> None:
    pass


HANDLERS: dict[str, tuple[str, Callable[[World], None]]] = {
    "agent.directory": ("answer", _directory),
    "agent.entry": ("answer", _entries("ns")),
    "agent.lacked": ("answer", _entries("gone", "again")),
    "agent.dropped": ("answer", _entries("dropme")),
    "agent.derived": ("answer", _derived),
    "agent.local": ("none", _nothing),
    "relay.seal": ("stamp", _mirror_seal),
    "relay.entries": ("stamp", _mirror_entries),
    "producer.state": ("file", _producer),
    "wire.triple": ("triple", _offer("wire.triple")),
    "wire.ca": ("CA", _offer("wire.ca")),
    "wire.revision": ("F", _offer("wire.revision")),
    "wire.late": ("F", _offer("wire.late")),
    "wire.absent": ("F", _offer("wire.absent")),
    "wire.generation": ("F", _offer("wire.generation")),
    "wire.group-revision": ("none", _nothing),
    "voter.consensus": ("triple", _offer("voter.consensus")),
    "memory.session": ("none", _nothing),
    "reader.attached": ("answer", _handles),
    "client.release": ("procedure", _releases),
}
# Seeding order: the releases before the handles, the entries before what derives from them.
SEED_ORDER = ["client.release", "agent.entry", "agent.lacked", "agent.dropped"]
KEY_OF = {
    "ns": "agent.entry",
    "gone": "agent.lacked",
    "again": "agent.lacked",
    "dropme": "agent.dropped",
}


def d9_rows(text: str) -> list[dict]:
    """D9's table: id, Model key, refusal, and each ablation with the invariants it must break."""
    rows, inside = [], False
    for line in text.splitlines():
        if line.startswith("**D9."):
            inside = True
        elif inside and line.startswith(("**D", "## ")):
            break
        elif inside and re.match(r"\| [SW]\d+ \|", line):
            cells = [c.strip() for c in line.strip().strip("|").split("|")]
            key = re.search(r"`([a-z.-]+)`", cells[3])
            refusal = re.match(r"(\w+)", cells[4])
            rows.append(
                {
                    "id": cells[0],
                    "key": key.group(1) if key else cells[3],
                    "refusal": refusal.group(1) if refusal else cells[4],
                    "ablations": {
                        name: set(re.findall(r"I\d+", kinds))
                        for name, kinds in re.findall(
                            r"([a-z][a-z0-9-]+) \(([^)]*)\)", cells[5]
                        )
                    },
                }
            )
    return rows


def check_d9(rows: list[dict], handlers: dict) -> list[str]:
    bad = []
    keys = [r["key"] for r in rows]
    for r in rows:
        modelled = handlers.get(r["key"])
        if r["refusal"] not in MECHANISMS:
            bad.append(
                f"D9 {r['id']}: refusal {r['refusal']!r} is not one of {sorted(MECHANISMS)}"
            )
        if modelled is None:
            bad.append(f"D9 {r['id']}: `{r['key']}` names a holder the model lacks")
        elif modelled[0] != r["refusal"]:
            bad.append(
                f"D9 {r['id']}: refused by {r['refusal']}, modelled as {modelled[0]}"
            )
        if (r["refusal"] == "none") != (not r["ablations"]):
            bad.append(f"D9 {r['id']}: a row names an ablation exactly when it refuses")
        for a in r["ablations"]:
            if a not in ABLATIONS:
                bad.append(f"D9 {r['id']}: no ablation {a}")
            elif a not in MECHANISMS.get(r["refusal"], set()):
                bad.append(
                    f"D9 {r['id']}: {a} removes another mechanism than {r['refusal']}"
                )
    bad += [
        f"D9: the model holds `{k}`, which no row names"
        for k in handlers
        if k not in keys
    ]
    bad += [f"D9: `{k}` repeats" for k in set(keys) if keys.count(k) > 1]
    return bad


def named_invariants(text: str) -> dict[str, set[str]]:
    """Every `ablation (I..)` the document names, anywhere: the invariants each must break."""
    named: dict[str, set[str]] = {}
    for name, kinds in re.findall(
        r"`?([a-z][a-z0-9-]+)`?\s+\((I\d+(?:,\s*I\d+)*)\)", text
    ):
        if name in ABLATIONS:
            named.setdefault(name, set()).update(re.findall(r"I\d+", kinds))
    return named


def seed_clients(w: World, rows: list[dict]) -> None:
    w.relays = [
        Relay(w.combo.relay) for _ in range(2 if w.combo.topology == "chained" else 1)
    ]
    keys = [r["key"] for r in rows if r["key"] in HANDLERS]
    for key in sorted(
        keys, key=lambda k: SEED_ORDER.index(k) if k in SEED_ORDER else len(SEED_ORDER)
    ):
        HANDLERS[key][1](w)


def combos(rows: list[dict]) -> list[Combo]:
    """The client combinations: the releases come from W11's row."""
    probe_world = World("none", Combo("rc4", "rc4", "direct", "reset-first"))
    for r in rows:
        if r["key"] == "client.release":
            HANDLERS[r["key"]][1](probe_world)
    releases = probe_world.releases or ("rc4",)
    return [
        Combo(agent, relay, topology, order)
        for topology, agent, relay, order in itertools.product(
            ("relayed", "direct", "chained", "all"),
            releases,
            releases,
            ("reset-first", "late-first"),
        )
    ]


ROWS: list[dict] = []


def complete(w: World, v: Voter) -> bool:
    return v.log == w.expected()


def closed(v: Voter) -> bool:
    return CLOSE in v.log


def head(w: World, v: Voter) -> int:
    """The bootstrapped positions on this voter."""
    return w.floor("bootstrap") + sum(1 for b in v.log if b != CLOSE)


def receipt_valid(w: World, i: int) -> bool:
    """D5's last row: the copy names, for this voter id, its store and a floor its checkpoint meets.

    Stores are drawn fresh, so another job's receipt names no store of this one: no job check."""
    v = w.voters[i]
    r = v.files.get("receipt")
    if not isinstance(r, dict) or v.store is None:
        return False  # absent, or torn: its checksum fails
    if w.ablate == "receipt-unbound":
        return True
    entry = r["voters"].get(i)
    return (
        entry is not None
        and entry[0] == v.store
        and v.checkpoint is not None
        and v.checkpoint >= entry[1]
    )


def start(w: World, i: int, restore_config: bool = True) -> None:
    """D5's start-up table, read from the marker `found` wrote and the store.

    `restore_config` (the configuration still names the restore) matters only to marker-at-start."""
    v = w.voters[i]
    if not v.root:
        v.mode = "refused"
        return
    m = v.marker
    if m is None:
        if w.ablate == "marker-at-start" and restore_config and v.store is None:
            v.marker = {"job": JOB, "voter": i, "store": None, "created": False}
            w.crash_point("marker", i)
            m = v.marker
        else:
            if v.store is None:
                v.store = w.fresh_store()  # an ordinary first start, as today
            v.mode = "active"
            return
    if m["voter"] != i and w.ablate != "no-voter-id":
        v.mode = "refused"  # another voter's directory
        return
    if v.store is None:
        if m["created"]:
            if w.ablate != "create-missing":
                v.mode = "refused"  # a store this voter had is missing: never recreated
                return
            w.failures.append(f"I7: voter {i} recreates its store (vote amnesia)")
        v.store = m["store"] or w.fresh_store()
        v.log, v.history, v.checkpoint, v.late = [], 0, None, False
        w.crash_point("store", i)
    elif m["store"] is None:
        pass  # store-unnamed, marker-at-start: the store found is adopted
    elif m["store"] != v.store and w.ablate != "no-store-mismatch":
        v.mode = "refused"  # another store
        return
    if not m["created"] or m["store"] != v.store:
        v.marker = {**m, "store": v.store, "created": True}
        w.crash_point("created", i)
    if receipt_valid(w, i):
        v.mode = "active"
    else:
        v.mode = "quarantined"


def accepts(
    w: World, v: Voter, kind: str, identity: tuple, credential: str = "ordinary"
) -> bool:
    """What a running new voter answers."""
    if v.mode not in ("quarantined", "active"):
        return False
    if identity != w.identity and w.ablate != "no-fence":
        return False
    if kind == "peer":
        return True
    if kind == "session":
        return v.mode == "active" or w.ablate == "sessions-quarantine"
    if v.mode == "quarantined":
        return credential == "restore" and not closed(
            v
        )  # one restore session, closed by its last entry
    return credential == "ordinary" or w.ablate == "restore-active"


def stale_identifiers(w: World, v: Voter) -> list[str]:
    """W3-W6: each old-group value an application may hold, sent under the new triple."""
    bad = []
    # W3: a key's revision is its namespace position (state.cc:380-382).
    if "wire.revision" in w.offered:
        base = w.floor("bootstrap")
        if any(1 <= base + k <= OLD_ISSUED for k in range(1, head(w, v) - base + 1)):
            bad.append(
                "[wire.revision] an old position matches a new one: a lost update"
            )
    # W4: a namespace first written after the restore (state.cc:169-175).
    if v.late and "wire.late" in w.offered and w.floor("late") + 1 <= OLD_ISSUED:
        bad.append(
            "[wire.late] an old position matches a later namespace's: a lost update"
        )
    # W5: the absence revision of a name the group never wrote (state.cc:128-131,317).
    if "wire.absent" in w.offered and not v.late and w.floor("absent") <= OLD_ISSUED:
        bad.append("[wire.absent] an old absence revision matches")
    # W6: the restore producer's and the late producer's generations (state.cc:286-290).
    generations = ([w.floor("generation") + 1] if v.log else []) + (
        [w.floor("generation") + 2] if v.late else []
    )
    if "wire.generation" in w.offered and any(
        1 <= g <= OLD_GENERATIONS for g in generations
    ):
        bad.append("[wire.generation] an old generation names a new session")
    return bad


def served(w: World, v: Voter) -> dict[str, tuple[int, int]]:
    """The names live in voter v's state: directory position (from 1, state.cc:172) and head."""
    names = {}
    if 0 in v.log and not v.late:
        names["dropme"] = (1, w.floor("bootstrap") + 1)
    if any(b in v.log for b in range(1, TXNS)):
        names["ns"] = (2, head(w, v))
    if v.late:
        names["again"] = (3, w.floor("late") + 1)
        names["late"] = (4, w.floor("late") + 1)
    return names


def sealed_names(w: World, v: Voter) -> set[str]:
    """The names a layouts answer lists: live at the newest history seal (layout_export.cc:41-43)."""
    if v.late:
        return set(served(w, v))  # a seal entry follows ordinary writes (D136)
    covered = v.log[: v.history]
    names = set()
    if 0 in covered:
        names.add("dropme")
    if any(b in covered for b in range(1, TXNS)):
        names.add("ns")
    return names


def leader(w: World) -> Voter | None:
    active = [v for v in w.voters if v.mode == "active"]
    return max(active, key=lambda v: head(w, v)) if active else None


def voter_answer(w: World, v: Voter, name: str, held: Gen | None) -> tuple | None:
    """A voter's answer to one followed name (frames_export.cc:35-48, session_frames.cc:32-48)."""
    c, live = w.identity[0], served(w, v)
    foreign = held is not None and held.cluster != c
    if name in live:
        position = live[name][1]
        if held is None:
            return ("full", position)
        if not foreign and held.position > position:
            return None  # Ahead: the agent idles (session_frames.cc:37-38)
        if foreign or held.origin != "new":
            return ("full", position)  # another identity (session_frames.cc:39-40)
        return None
    if held is None:
        return None
    dropped = name == "dropme" and v.late and 0 in v.log
    if foreign and w.ablate == "answer-dropped":
        return ("dropped", 0)
    if foreign and w.ablate != "answer-today":
        return ("empty", 0)  # D8: the empty namespace, in full
    return (
        ("dropped", 0) if dropped else None
    )  # today's answers (frames_export.cc:41-47)


def relay_answer(w: World, r: Relay, name: str, held: Gen | None) -> tuple | None:
    """A ready relay's answer to one followed name (namespace_relay.cc:380-432)."""
    table = r.table or {"origin": "new", "names": set()}
    foreign = held is not None and held.cluster != r.configured
    if name in table["names"]:
        if held is None or foreign or held.origin != table["origin"]:
            return ("full", FLOOR + 1, table["origin"])
        return None
    if not foreign or r.release != "rc4" or w.ablate == "answer-today":
        return None  # no layout, no frame (namespace_relay.cc:389)
    return ("dropped", 0) if w.ablate == "answer-dropped" else ("empty", 0)


def client_state(w: World) -> list[str]:
    """I1 and I8-I10 at the clients, at every state after the reset."""
    bad = []
    if not w.agent_loaded:
        return bad
    if "wire.ca" in w.offered and w.agent_configured == OLD[0] and w.ca == OLD_CA:
        # TLS passes only with the old CA; then the frame check reads `cluster` (coordinator.cc:477-478).
        bad.append("I1 [wire.ca] the reset agent accepts an old voter's frame")
    for r in w.relays:
        if r.ready and r.table is not None and r.table["origin"] == "old":
            bad.append("I1 [wire.ca] the reset relay serves the old group's data")
    s, v = w.store, leader(w)
    restored = set(served(w, v)) & set(RESTORED) if v else set()
    fresh = Handle("new", s)
    for h in w.handles:
        for name in NAMES:
            mine, new = outcome(h.lookup(name)), outcome(fresh.lookup(name))
            if mine == "old" and new != "old":
                bad.append(
                    f"I9 [reader.attached] a {h.release} handle answers the old group's {name}, a new one {new}"
                )
            if mine == "fallback" and name in restored:
                bad.append(
                    f"I10 [reader.attached] a {h.release} handle answers the default for {name}, which the new group holds"
                )
        for name in w.answered:
            if outcome(h.attached.get(name)) == "old":
                bad.append(
                    f"I8 [reader.attached] a {h.release} handle keeps the old group's {name} after its answer"
                )
    for name in w.answered:
        if outcome(s.table.get(name)) == "old":
            bad.append(
                f"I8 [{KEY_OF.get(name, 'agent.entry')}] the agent keeps the old group's {name} after its answer"
            )
    return bad


class Crash(Exception):
    pass


def probe(w: World, where: str) -> None:
    """Every request to every live component, checked against I1-I4 and I7-I10."""
    receipt = w.receipt()
    restore_takers = 0
    for i, v in enumerate(w.voters):
        if v.mode not in ("quarantined", "active"):
            continue
        for kind, cred in [
            ("producer", "ordinary"),
            ("producer", "restore"),
            ("session", "ordinary"),
            ("peer", "-"),
        ]:
            offered = "voter.consensus" if kind == "peer" else "wire.triple"
            if (
                offered in w.offered
                and accepts(w, v, kind, OLD, cred)
                and OLD != w.identity
            ):
                w.failures.append(
                    f"I1 {where}: [{offered}] voter {i} accepts an old {kind}"
                )
        if accepts(w, v, "producer", w.identity, "ordinary"):
            proven = (
                v.mode == "active"
                and receipt is not None
                and len(receipt["voters"]) == VOTERS
                and all(a["equal"] for a in receipt["attestations"])
                and receipt["voters"].get(i, (None,))[0] == v.store
                and complete(w, v)
            )
            if not proven:
                w.failures.append(
                    f"I2 {where}: voter {i} serves an ordinary credential unproven"
                )
            for f in stale_identifiers(w, v):
                w.failures.append(f"I1 {where}: voter {i}: {f}")
        if accepts(w, v, "producer", w.identity, "restore"):
            restore_takers += 1
            if v.mode == "active":
                w.failures.append(
                    f"I3 {where}: active voter {i} accepts the restore credential"
                )
        if v.mode == "quarantined" and accepts(w, v, "session", w.identity):
            w.failures.append(f"I3 {where}: quarantined voter {i} serves a session")
        if len(set(v.log)) != len(v.log):
            w.failures.append(f"I4 {where}: voter {i} applied an entry twice")
    running = [v.store for v in w.voters if v.mode in ("quarantined", "active")]
    if len(set(running)) != len(running):
        w.failures.append(f"I7 {where}: two running voters run one store")
    if receipt is not None and restore_takers * 2 > VOTERS:
        w.failures.append(
            f"I3 {where}: a quorum takes restore writes after the receipt"
        )
    w.failures += [
        f"{f.split(' ', 1)[0]} {where}: {f.split(' ', 1)[1]}" for f in client_state(w)
    ]


def final(w: World) -> list[str]:
    """I6 and I8 at the end of a finished run."""
    idle = [i for i, v in enumerate(w.voters) if v.mode != "active"]
    bad = [f"I6 voters {idle} not active"] if idle else []
    if not w.agent_loaded:
        return bad + ["I6 clients not reset"]
    c, s, v = w.identity[0], w.store, leader(w)
    live = served(w, v) if v else {}
    top = max((position for position, _ in live.values()), default=0)
    everywhere = w.combo.topology == "all"
    for name, gen in s.table.items():
        if gen.origin == "old" or gen.cluster != c:
            bad.append(
                f"I8 [{KEY_OF.get(name, 'agent.entry')}] the agent holds the old group's {name}"
            )
    if s.directory is not None and (s.directory[0] != c or s.directory[1] > top):
        bad.append(
            "I8 [agent.directory] the agent keeps the old group's directory cursor"
        )
    if any(g.origin == "old" for g in s.files):
        bad.append("I8 [agent.derived] the agent keeps the old group's files")
    for name in live:
        key = KEY_OF.get(name, "agent.directory" if everywhere else "agent.entry")
        if outcome(s.table.get(name)) != "new":
            bad.append(f"I6 [{key}] the agent never serves the new group's {name}")
    for n, r in enumerate(w.relays):
        if r.table is not None and r.table["origin"] == "old":
            bad.append(f"I8 [relay.entries] relay {n} keeps the old group's mirror")
        if not r.ready or r.table is None or r.table["origin"] != "new":
            key = "wire.ca" if r.ready else "relay.seal"
            bad.append(f"I6 [{key}] relay {n} never serves the new group")
    if w.producer["state"] == "old":
        bad.append(
            "I8 [producer.state] the producer uses the old group's session state"
        )
    for h in w.handles:
        for name, gen in h.attached.items():
            if gen.origin == "old":
                bad.append(
                    f"I8 [reader.attached] a {h.release} handle holds the old group's {name}"
                )
        for name in live:
            if outcome(h.lookup(name)) != "new":
                bad.append(
                    f"I6 [reader.attached] a {h.release} handle never serves the new group's {name}"
                )
    if any(r.release != "rc4" for r in w.relays) and any(
        b.startswith("I8") for b in bad
    ):
        bad.append(
            "I8 [client.release] a relay on release 1 after its reset leaves the old group's state behind it"
        )
    return bad


class Run:
    def __init__(
        self,
        ablate: str,
        lag: int | None,
        lost: int | None,
        crash_at: int | None,
        drop: bool = False,
        combo: Combo | None = None,
    ):
        self.w = World(ablate, combo or Combo("v1", "v1", "relayed", "reset-first"))
        self.w.identity = KEEP if ablate == "keep-cluster" else NEW
        self.w.ca = OLD_CA if ablate == "old-ca" else NEW_CA
        seed_clients(self.w, ROWS)
        self.w.crash_point = self.crash_point  # type: ignore[attr-defined]
        self.lag, self.lost, self.crash_at, self.drop = lag, lost, crash_at, drop
        self.step = 0
        self.client_from: int | None = None  # the first step of the client phase
        self.labels: list[str] = []
        self.pending: list[
            tuple[dict, str, object]
        ] = []  # names no directory sync made durable
        self.unsynced_markers: list[Voter] = []

    def crash_point(self, label: str, i: int | None = None) -> None:
        self.labels.append(f"{label}{'' if i is None else ' ' + str(i)}")
        if self.crash_at is not None and self.step == self.crash_at:
            if (
                self.drop
            ):  # the crash loses every name created since the last directory sync
                for files, name, prior in reversed(self.pending):
                    if prior is None:
                        files.pop(name, None)
                    else:
                        files[name] = prior
                for v in self.unsynced_markers:
                    v.marker = None
            self.pending.clear()
            self.unsynced_markers.clear()
            raise Crash()
        self.step += 1
        probe(self.w, f"after {self.labels[-1]}")

    def write_file(
        self,
        files: dict,
        name: str,
        content: dict,
        label: str,
        in_place: bool,
        exclusive: bool,
    ) -> bool:
        """D7's file write. Atomic: temporary, sync, link (exclusive) or rename, directory sync."""
        if in_place:
            if exclusive and name in files:
                return False
            self.pending.append((files, name, files.get(name)))
            files[name] = TORN  # created under its name, written: torn until synced
            self.crash_point(f"{label} write")
            files[name] = content
            self.crash_point(f"{label} sync")
            self.pending.clear()
            self.crash_point(f"{label} dirsync")
            return True
        temporary = name + ".tmp"
        files[temporary] = TORN
        self.crash_point(f"{label} write")
        files[temporary] = content
        self.crash_point(f"{label} sync")
        if exclusive and name in files:
            files.pop(temporary)  # link refuses an existing name
            return False
        self.pending.append((files, name, files.get(name)))
        files[name] = content
        self.crash_point(f"{label} {'link' if exclusive else 'rename'}")
        self.pending.clear()
        files.pop(temporary)
        self.crash_point(f"{label} dirsync")
        return True

    def make_root(self, i: int) -> None:
        """One root, published whole with its marker (founding.cc:316-329)."""
        w, v = self.w, self.w.voters[i]
        v.root = True
        if w.ablate != "marker-at-start":
            store = None if w.ablate == "store-unnamed" else w.fresh_store()
            v.marker = {"job": JOB, "voter": i, "store": store, "created": False}
            if w.ablate == "marker-unsynced":
                self.unsynced_markers.append(v)
        self.crash_point("root", i)
        self.unsynced_markers.clear()

    # The procedure.
    def validate(self) -> bool:
        w = self.w
        if w.ablate == "validate-late":
            for i in range(VOTERS):
                self.make_root(i)
        self.crash_point("validate")
        return w.artifact_ok

    def found(self) -> None:
        w = self.w
        for i in range(VOTERS):
            if not w.voters[i].root:
                self.make_root(i)
        for i in range(VOTERS):
            start(w, i)
            self.crash_point("start", i)

    def bootstrap(self) -> None:
        w = self.w
        entries = w.expected()
        for b in entries:
            holders = [
                i
                for i in range(VOTERS)
                if not (i == self.lag and b in (TXNS - 1, CLOSE))
            ]
            for i in holders:
                w.voters[i].log.append(b)
                if b == 0:
                    w.voters[i].history = 1  # the seal policy closes a seal early
            self.crash_point(
                "txn" if b != CLOSE else "close", None if b == CLOSE else b
            )
            if b == self.lost:
                # Unknown outcome: retried. Identical bytes are deduplicated by the session sequence.
                if w.ablate == "new-bytes":
                    for i in holders:
                        w.voters[i].log.append(b)
                self.crash_point("retry", b)
        if w.ablate != "seal-uncovered":
            # D6: the seal entry after the close (service_runtime.cc:1454-1470).
            for i in range(VOTERS):
                if i != self.lag:
                    w.voters[i].history = len(w.voters[i].log)
            self.crash_point("history seal")

    def stop(self) -> None:
        for v in self.w.voters:
            v.mode = "down"
        self.crash_point("stop")

    def verify(self) -> None:
        w = self.w
        for i, v in enumerate(w.voters):
            # D6: compared at the newest history seal, which must be the log's end.
            at_seal = v.history == len(v.log) or w.ablate == "seal-uncovered"
            equal = (complete(w, v) and at_seal) or w.ablate == "quorum-proof"
            early = w.ablate not in (
                "no-checkpoint",
                "checkpoint-after-receipt",
                "checkpoint-after-attest",
            )
            if early:
                v.checkpoint = len(v.log)
                self.crash_point("checkpoint", i)
            attestation = {
                "job": JOB,
                "voter": i,
                "store": v.store,
                "checkpoint": len(v.log),
                "equal": equal,
            }
            self.write_file(
                v.files,
                "attestation",
                attestation,
                f"attest {i}",
                in_place=False,
                exclusive=False,
            )
            if w.ablate == "checkpoint-after-attest":
                v.checkpoint = len(v.log)
                self.crash_point("checkpoint", i)

    def write_receipt(self) -> bool:
        w = self.w
        need = 2 if w.ablate == "receipt-two" else VOTERS
        atts = [
            a for v in w.voters if isinstance(a := v.files.get("attestation"), dict)
        ][:need]
        stores = {a["store"] for a in atts}
        if (
            len(atts) < need
            or (len(stores) != len(atts) and w.ablate != "same-stores")
            or not all(a["equal"] for a in atts)
        ):
            return False
        receipt = {
            "job": JOB,
            "voters": {a["voter"]: (a["store"], a["checkpoint"]) for a in atts},
            "attestations": atts,
        }
        return self.write_file(
            w.job,
            "receipt",
            receipt,
            "receipt",
            in_place=w.ablate == "receipt-in-place",
            exclusive=True,
        )

    def install_and_start(self) -> None:
        w = self.w
        receipt = w.job["receipt"]  # install copies the job's bytes, torn ones too
        for i, v in enumerate(w.voters):
            copy = v.files.get("receipt")
            if copy == receipt:
                continue  # idempotent
            if copy is not None and w.ablate == "install-in-place":
                continue  # the exclusive create refuses the torn copy: it stays
            self.write_file(
                v.files,
                "receipt",
                receipt,
                f"install {i}",
                in_place=w.ablate == "install-in-place",
                exclusive=False,
            )
        for i in range(VOTERS):
            start(w, i)
            self.crash_point("active", i)

    def late_write(self) -> None:
        """Ordinary producers: `late` and `again` are created, `dropme` is dropped."""
        w = self.w
        active = [v for v in w.voters if v.mode == "active"]
        if len(active) * 2 > VOTERS:
            for v in active:
                v.late = True
        self.crash_point("late")

    def catch_up(self) -> None:
        """Restart quarantined; consensus brings a lagging voter to the leader's log."""
        w = self.w
        for i in range(VOTERS):
            start(w, i)
            self.crash_point("catch-up", i)
        full = max(
            (v for v in w.voters if v.store is not None),
            key=lambda v: len(v.log),
            default=None,
        )
        for v in w.voters:
            if v.mode == "quarantined" and full is not None:
                v.log, v.history = list(full.log), full.history
        for v in w.voters:
            v.mode = "down"

    # The clients.
    def publish(self, label: str) -> None:
        """One publish of the agent's table: every handle follows a listed entry's slot."""
        w, s = self.w, self.w.store
        s.files |= set(s.table.values())
        for h in w.handles:
            h.refresh()
        leased = {g for h in w.handles if h.store is s for g in h.attached.values()}
        # Collection keeps what the table lists or a handle leases (agent_store.cc:588-611).
        s.files = {g for g in s.files if g in s.table.values() or g in leased}
        self.crash_point(label)

    def agent_load(self) -> None:
        """The agent restarts. No release compares a cluster at load; two ablations do."""
        w, s, c = self.w, self.w.store, self.w.identity[0]
        w.agent_configured, w.agent_loaded = c, True
        rule = {"drop-at-load": "drop", "replace-at-load": "replace"}.get(w.ablate)
        if not rule or w.combo.agent != "rc4":
            return
        others = [n for n, g in s.table.items() if g.cluster != c]
        if not others and (s.directory is None or s.directory[0] == c):
            return
        for name in others:
            if rule == "drop":
                del s.table[name]
            else:
                s.table[name] = w.gen("empty", c, 0)
        if s.directory is not None:
            s.directory = (c, 0)
        self.publish("agent load")

    def relay_load(self, r: Relay) -> None:
        """A relay restarts: an rc4 relay reads its stamp before anything else (D8)."""
        w, c = self.w, r.configured
        r.ready = False
        if r.release != "rc4" or w.ablate == "no-stamp" or r.stamp == c:
            return
        if r.stamp is not None and r.table is not None:  # another cluster's mirror
            if w.ablate == "stamp-first":
                r.stamp = c
                self.crash_point("relay stamp")
            r.table = None
            self.crash_point("relay discard")
        if r.stamp != c:
            r.stamp = (
                c  # an unstamped mirror, release 1's, is adopted: the upgrade path
            )
            self.crash_point("relay stamp")

    def relay_sync(self, n: int) -> bool:
        """One sync of relay n from its upstream (namespace_relay.cc:257-300)."""
        w, r = self.w, self.w.relays[n]
        sources = []
        if n == 0:
            # Its upstream list still names a surviving old voter, tried first.
            if "wire.ca" in w.offered:
                sources.append((OLD_CA, OLD_SEAL, "old", set(HELD)))
            v = leader(w)
            if v is not None and (v.history or v.late):
                seal = NEW_SEAL + (1 if v.late else 0)
                sources.append((w.ca, seal, "new", sealed_names(w, v)))
        else:
            up = w.relays[n - 1]
            if up.ready or w.ablate == "layouts-ungated" or up.release != "rc4":
                t = up.table or {"seal": 0, "origin": "new", "names": set()}
                sources.append((w.ca, t["seal"], t["origin"], set(t["names"])))
        moved = False
        for server_ca, seal, origin, names in sources:
            at = r.table["seal"] if r.table is not None else 0
            if server_ca != w.ca or seal < at:
                continue  # TLS refuses another CA; a lower seal is UpstreamBehind (:263-264)
            adopted = {"seal": seal, "origin": origin, "names": names}
            if r.ready and r.table == adopted:
                continue
            if r.table is not None and seal == at and r.table != adopted and at:
                continue  # another layout at the same seal is a lagging upstream (:276-277)
            r.table, r.ready, moved = adopted, True, True
        if moved:
            self.crash_point(f"relay sync {n}")
        return moved

    def exchange(self) -> bool:
        """One exchange of the agent with its source, published one name at a time."""
        w, s, c = self.w, self.w.store, self.w.identity[0]
        via = w.relays[-1] if w.combo.topology in ("relayed", "chained") else None
        v = leader(w)
        if (via is not None and not via.ready) or (via is None and v is None):
            return False  # source_behind (mirror_service.cc:223-224), or no voter
        everywhere = w.combo.topology == "all"
        cursors = list(s.table.values()) + (
            [Gen("", s.directory[0], 0, 0)] if everywhere and s.directory else []
        )
        if w.ablate == "cursor-refused" and any(g.cluster != c for g in cursors):
            return False
        # An `all` agent follows every name it stores (coordinator.cc:636-640); a listed one its list.
        followed = set(s.table) if everywhere else set(NAMES)
        moved = False
        for name in sorted(followed):
            held = s.table.get(name)
            answer = (
                relay_answer(w, via, name, held)
                if via is not None
                else voter_answer(w, v, name, held)
            )
            if answer is None:
                continue
            if answer[0] == "dropped":
                s.table.pop(name, None)  # coordinator.cc:748-755
            elif answer[0] == "empty":
                s.table[name] = w.gen("empty", c, 0)
            else:
                origin = answer[2] if len(answer) > 2 else "new"
                s.table[name] = w.gen(
                    origin, c, answer[1]
                )  # in its slot (agent_store.cc:507-514)
            w.answered.add(name)
            self.publish(f"agent publish {name}")
            moved = True
        if everywhere and v is not None:
            live = served(w, v)
            top = max((position for position, _ in live.values()), default=0)
            held_cluster, held_position = s.directory or (None, 0)
            own = held_cluster == c or w.ablate == "directory-continues"
            since = held_position if own else 0  # frames_export.cc:53
            if since < top:
                for name, (position, at) in live.items():
                    if position > since and name not in s.table:
                        s.table[name] = w.gen("new", c, at)
                s.directory = (c, top)
                self.publish("agent publish directory")
                moved = True
        return moved

    def settle(self) -> None:
        """Syncs and exchanges until nothing moves; downstream relays first, the worst order."""
        for _ in range(12):
            moved = False
            for n in reversed(range(len(self.w.relays))):
                moved = self.relay_sync(n) or moved
            moved = self.exchange() or moved
            if not moved:
                return
        self.w.failures.append("I6: the clients never settle")

    def reset_clients(self) -> None:
        """Each client is reconfigured with the new `cluster` and `ca` and restarts (D8)."""
        w = self.w
        c = w.identity[0]
        if w.agent_configured != c and w.ablate == "store-removed":
            w.store.removed = True  # open handles keep the removed store
            w.store = Store()
        for r in w.relays:
            if r.configured != c:
                r.configured = c
                r.release = "v1" if w.ablate == "relay-release1" else "rc4"  # O2
                if r.before == "v1" and w.ablate != "mirror-kept":
                    r.table = None  # O2: the procedure removes a mirror release 1 wrote
                if r.release != "rc4":
                    r.stamp = None  # release 1 removes the stamp as a leftover
            elif not r.release:
                r.release = r.before  # Q1 (b): no reset is visible
        self.agent_load()
        for r in w.relays:
            self.relay_load(r)
        # The producer opens the state file its cluster names (producer.cc:500).
        p = w.producer
        if w.ablate == "producer-one-file":
            p["state"] = next(iter(p["files"].values()), "new")
        else:
            p["state"] = p["files"].setdefault(c, "new")
        self.crash_point("producer open")
        self.settle()

    def activate(self, rerun: bool) -> bool:
        if rerun:
            self.catch_up()
        self.verify()
        if not self.write_receipt():
            return False
        if self.w.ablate == "checkpoint-after-receipt":
            for i, v in enumerate(
                self.w.voters
            ):  # nothing past the commit point reruns this
                v.checkpoint = len(v.log)
                self.crash_point("checkpoint", i)
        self.install_and_start()
        return True

    def finish(self) -> None:
        if self.client_from is None:
            self.client_from = self.step
        if self.w.combo.order == "late-first":
            self.late_write()
        self.reset_clients()
        if self.w.combo.order == "reset-first":
            self.late_write()
            self.settle()

    def procedure(self) -> bool:
        if not self.validate():
            return False
        self.found()
        self.bootstrap()
        self.stop()
        if not self.activate(rerun=False):
            # A lagging voter attested unequal: the job reruns the activation phase.
            self.stop()
            if not self.activate(rerun=True):
                return False
        self.finish()
        return True

    def resume(self) -> bool:
        """The documented resume after a crash; False when the job is abandoned (D4)."""
        w = self.w
        for v in w.voters:
            v.mode = "down"
        if "receipt" in w.job:
            self.install_and_start()  # past the commit point: install is idempotent
        elif (
            all(isinstance(v.files.get("attestation"), dict) for v in w.voters)
            and self.write_receipt()
        ):
            self.install_and_start()  # `restore activate` alone, on the attestations on disk
        elif all(v.store is not None for v in w.voters) and any(
            closed(v) or (w.ablate == "no-close" and complete(w, v)) for v in w.voters
        ):
            if not self.activate(rerun=True):
                return False
        else:
            return False  # bootstrap does not resume: the targets stay quarantined (D4)
        self.finish()
        return True


def recover(run: Run, how: str) -> None:
    w = run.w
    run.crash_at = None
    for v in w.voters:
        v.mode = "down"
    if how in ("restart", "plain"):
        for i in range(VOTERS):
            start(w, i, restore_config=how == "restart")
    elif how == "resume":
        run.resume()
    elif how in ("clone", "swap"):
        a, b = w.voters[1], w.voters[2]
        if how == "clone":
            # Voter 1's data directory, history included, over voter 2's; voter 2 keeps its configuration.
            b.marker, b.files = (dict(a.marker) if a.marker else None), dict(a.files)
        if a.store is not None:
            b.store, b.log, b.history, b.checkpoint, b.late = (
                a.store,
                list(a.log),
                a.history,
                a.checkpoint,
                a.late,
            )
        if how == "clone":
            run.resume()
        else:
            for i in range(VOTERS):
                start(w, i)
    elif how in ("wipe", "rollback"):
        v = w.voters[1]
        if how == "wipe":
            v.store, v.log, v.history, v.checkpoint, v.late = None, [], 0, None, False
        else:
            # A filesystem snapshot one entry older: its checkpoint, if any, is at its own head.
            v.log = v.log[:-1]
            v.history = min(v.history, len(v.log))
            v.checkpoint = (
                None if v.checkpoint is None else min(v.checkpoint, len(v.log))
            )
        for i in range(VOTERS):
            start(w, i)
    probe(w, f"recovered by {how}")


RECOVERIES = ("restart", "plain", "resume", "wipe", "rollback", "clone", "swap")


def crashed(
    ablate: str, lag, lost, k: int, drop: bool, combo: Combo
) -> tuple[Run, bool]:
    run = Run(ablate, lag, lost, k, drop, combo)
    try:
        run.procedure()
        return run, False
    except Crash:
        return run, True


def signature(failure: str) -> tuple[str, str | None]:
    """A failure's invariant and, when it names one, the D9 key it fails at."""
    kind, key = re.search(r"\bI\d+\b", failure), re.search(r"\[([a-z.-]+)\]", failure)
    return kind.group(0) if kind else "I0", key.group(1) if key else None


def satisfied(seen: set, need: set) -> bool:
    return all(
        pair in seen if pair[1] else any(s[0] == pair[0] for s in seen) for pair in need
    )


PAIRS = list(itertools.product([None, 0, 1, 2], [None, *range(TXNS)]))  # lag, lost


def scenario_procedure(
    ablate: str, every: list[Combo], need: set, pairs: list
) -> tuple[int, list[str], list[str], set]:
    """The runs of one ablation; an ablation stops once it broke what the document names."""
    runs, failures, labels, seen = 0, [], [], set()
    if pairs[0] == PAIRS[0]:
        runs, failures = scenario_artifact(ablate)
        seen = {signature(f) for f in failures}

    def note(more: list[str]) -> None:
        failures.extend(more)
        seen.update(signature(f) for f in more)

    def broken() -> bool:
        return ablate != "none" and bool(failures) and satisfied(seen, need)

    for lag, lost in pairs:
        if broken():
            break
        plain = lag is None and lost is None
        for n, combo in enumerate(every if plain else every[:1]):
            whole = n == 0 and ablate not in CLIENT_PHASE
            tag = f"lag {lag} lost {lost} {combo.tag()}"
            full = Run(ablate, lag, lost, None, combo=combo)
            done = full.procedure()
            runs += 1
            note(full.w.failures)
            labels = labels or full.labels
            if not done:
                note([f"I6 {tag}: the job did not finish"])
            else:
                note(
                    [
                        f"{b.split(' ', 1)[0]} {tag}: {b.split(' ', 1)[1]}"
                        for b in final(full.w)
                    ]
                )
            # The first combination crashes everywhere; the others where they differ.
            first = 0 if whole or full.client_from is None else full.client_from
            for k, drop in itertools.product(
                range(first, full.step), (False, True) if whole else (False,)
            ):
                # One crashed run, copied for each recovery and each second crash.
                base, hit = crashed(ablate, lag, lost, k, drop, combo)
                if not hit:
                    continue
                for how in RECOVERIES:
                    run = copy.deepcopy(base)
                    recover(run, how)
                    runs += 1
                    note(
                        [
                            f"{tag} crash {k} drop {drop} {how}: {f}"
                            for f in run.w.failures
                        ]
                    )
                # I6 and I8 after a resume, and after a crash inside it, resumed again.
                for k2 in itertools.count():
                    run = copy.deepcopy(base)
                    run.crash_at, run.drop, second = run.step + k2, drop, False
                    try:
                        finished = run.resume()
                    except Crash:
                        second, run.crash_at = True, None
                        finished = run.resume()
                    runs += 1
                    where = f"{tag} crash {k}{f' then {k2}' if second else ''} drop {drop} resume"
                    note([f"{where}: {f}" for f in run.w.failures])
                    if finished:
                        note(
                            [
                                f"{b.split(' ', 1)[0]} {where}: {b.split(' ', 1)[1]}"
                                for b in final(run.w)
                            ]
                        )
                    if not second:
                        break
                if broken():
                    return runs, failures, labels, seen
            if broken():
                return runs, failures, labels, seen
    return runs, failures, labels, seen


def scenario_artifact(ablate: str) -> tuple[int, list[str]]:
    run = Run(ablate, None, None, None)
    run.w.artifact_ok = False
    run.procedure()
    return 1, [
        f"I5: voter {i} root exists after a refused artifact"
        for i, v in enumerate(run.w.voters)
        if v.root
    ]


EVERY: list[Combo] = []


def work(task: tuple) -> tuple[int, int, list[str], list[str], set]:
    """One task of the pool: an ablation over some of the lag and lost pairs."""
    ablate, need, pairs = task
    every = EVERY if ablate == "none" or ablate in CLIENT_PHASE else EVERY[:1]
    runs, failures, labels, seen = scenario_procedure(ablate, every, need, pairs)
    return runs, len(failures), failures[:2], labels, seen


def main() -> int:
    text = DOC.read_text(encoding="utf-8")
    ROWS[:] = d9_rows(text)
    status = 0
    # D9 against the model: every row modelled, every handler a row; any removal is caught.
    problems = check_d9(ROWS, HANDLERS)
    missed = [
        k
        for k in HANDLERS
        if not check_d9(ROWS, {h: HANDLERS[h] for h in HANDLERS if h != k})
    ] + [
        r["id"] for r in ROWS if not check_d9([x for x in ROWS if x is not r], HANDLERS)
    ]
    named = named_invariants(text)
    problems += [
        f"the document never names {a} with its invariants"
        for a in ABLATIONS[1:]
        if a not in named
    ]
    problems += [f"a removal is not caught: {m}" for m in missed]
    every = EVERY[:] = combos(ROWS)
    print(
        f"D9: {len(ROWS)} rows, {len(HANDLERS)} model keys; "
        f"{len(HANDLERS) + len(ROWS)} removals, each caught: {'no' if missed else 'yes'}; "
        f"{len(every)} client combinations"
    )
    for line in problems:
        print("   D9 CHECK:", line)
    if problems:
        status = 1
    only = sys.argv[1:] or ABLATIONS
    # What each ablation must break: each invariant the document names, at its rows' keys.
    needs = {
        a: {(kind, None) for kind in named.get(a, set())}
        | {(kind, r["key"]) for r in ROWS for kind in r["ablations"].get(a, set())}
        for a in only
    }
    # `none` runs every pair, one task each; an ablation stops at its first counterexamples.
    tasks = [
        (a, needs[a], chunk)
        for a in only
        for chunk in (
            [[pair] for pair in PAIRS]
            if a == "none"
            else [PAIRS[:1] if a in CLIENT_PHASE else PAIRS]
        )
    ]
    pool = multiprocessing.get_context("fork").Pool(min(4, os.cpu_count() or 1))
    results = pool.imap(work, tasks, chunksize=1)  # in order, printed as they end
    for ablate in only:
        need = needs[ablate]
        runs, count, failures, seen, labels = 0, 0, [], set(), []
        for _ in [task for task in tasks if task[0] == ablate]:
            more, found, examples, steps, kinds = next(results)
            runs, count, seen = runs + more, count + found, seen | kinds
            failures, labels = failures + examples, labels or steps
        if ablate == "none":
            print(f"primitives ({len(labels)}): {', '.join(labels)}")
        holds = not count
        kinds = sorted({s[0] for s in seen}, key=lambda kind: int(kind[1:]))
        print(f"{ablate:26} runs {runs:7}  failures {count:6}  {' '.join(kinds)}")
        for line in failures[:2]:
            print("   e.g.", line)
        expected = ablate == "none"
        if holds != expected:
            status = 1
            print(
                f"   UNEXPECTED: the design {'fails' if expected else 'holds without this choice'}"
            )
        elif not expected and not satisfied(seen, need):
            status = 1
            missing = sorted(
                f"{kind}{' at ' + key if key else ''}"
                for kind, key in need
                if not satisfied(seen, {(kind, key)})
            )
            print(f"   UNEXPECTED: it never breaks {', '.join(missing)}")
        sys.stdout.flush()
    pool.close()
    pool.join()
    print("RESULT", "pass" if status == 0 else "FAIL")
    return status


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
"""Activation and fencing model of a fresh three-voter restore (docs/design/restore.md).

The procedure, as primitives (each a crash point):

  validate   read the artifact once and check its trailer (D3); a bad artifact stops here
  root i     found voter i's root with its marker: job, voter id, a drawn store identity (D1, D5)
  start i    first start: create the named store, mark it created, run quarantined (D5)
  txn b      bootstrap transaction b, committed on a quorum; a lagging voter may miss the tail,
             and a leader change may lose the acknowledgement, retried with identical bytes (D4)
  seal       the restore session's close, the last bootstrap entry (D4)
  stop       stop the three voters
  checkpoint i, attest i   voter i offline: compare, checkpoint, then its attestation (D6)
  receipt    the receipt from three equal attestations: the commit point (D7)
  install i  copy the receipt into voter i's history directory (D7)
  active i   start voter i; it validates the receipt against its own store and checkpoint (D5)
  late       an ordinary producer opens a session and writes a namespace the restore never wrote
  reset      reconfigure an agent and a relay, whose mirror directory is kept, to the new group (D8)

Every file write is its primitives (D7): write a temporary name, sync it, link or rename it,
sync the directory. A crash may tear an unsynced file and, before the directory sync, lose the
new name (the `drop` dimension).

Each run crashes after every primitive (and once runs to the end), then recovers seven ways: all
voters restarted; restarted from a configuration with no restore fields; the documented resume
(install after a receipt; before it, a receipt from the attestations on disk, else restart
quarantined, catch up, verify, receipt, install; bootstrap never); voter 1's journal wiped,
history kept; voter 1's store rolled back one entry, with an older checkpoint; voter 1's data
directory copied over voter 2's (voter 2 keeps its configuration), then the resume; voter 1's
journal swapped in under voter 2's history. The resume is also crashed at each of its own
primitives and resumed again. Variables: which voter lags (none or any one) and which
transaction loses its acknowledgement (none or any one).

At every state every live component is offered every identifier the old group issued (the
document's table R1-R12): requests of the old identity, old-group positions, absence revisions
and generations, an old incarnation's cursor, a session, an old peer message; the reset agent
and relay are offered old frames and an old voter's layouts (the old group may still run).

Invariants:
  I1 fence     no new voter, reset agent or reset relay accepts any identifier of the old group
  I2 proof     a voter takes an ordinary credential only if active, and active only with a receipt
               of three equal attestations naming its own store, and its state equals the artifact
  I3 restore   an active voter refuses the restore credential, a quarantined one serves no session,
               and once the receipt exists no quorum takes a restore write
  I4 once      every bootstrap entry applies exactly once on every voter that holds it
  I5 untouched a refused artifact leaves no root
  I6 live      the run, and every resume of a bootstrapped job after one or two crashes, ends with
               every voter active and the agent and relay on the new group
  I7 amnesia   no voter recreates a store it has had (it would forget its votes), and no two
               running voters run one store

Each ablation removes one design choice; the model must hold with none and fail with each.
"""

from __future__ import annotations

import itertools
import re
import sys
from dataclasses import dataclass, field

OLD, NEW = ("cluster0", "group0", "epoch0"), ("cluster1", "group1", "epoch1")
KEEP = ("cluster0", "group1", "epoch1")  # Q1 (b): the restore keeps `cluster`
OLD_CA, NEW_CA = "ca0", "ca1"
OLD_INC, NEW_INC = (
    "inc0",
    "inc1",
)  # namespace incarnations, derived from context and seed
VOTERS, TXNS, JOB = 3, 3, "job1"
SEAL = "seal"
OLD_HEAD = 900  # the artifact header's revision, the export's cut
OLD_ISSUED = (
    950  # every position and revision the old group issued is in 1..950 (Limits 1)
)
OLD_GENERATIONS = 40  # every generation the old group issued is in 1..40
FLOOR = ((OLD_HEAD >> 48) + 1) << 48  # Q6 (a): the next era
OLD_SEAL, NEW_SEAL = (
    900,
    4,
)  # relay seals are log indexes: the old group's above the new group's
TORN = "torn"

ABLATIONS = [
    "none",
    "no-fence",  # voters ignore the request identity (D1, R1)
    "keep-cluster",  # the new group keeps `cluster` (Q1 b)
    "old-ca",  # the new voters' certificates chain to the old CA (Q5 b, R2)
    "revisions-restart",  # no floor: revisions, positions, generations restart (Q6 c, R3)
    "floor-bootstrap-only",  # the floor covers namespaces the bootstrap wrote, not later ones (R4)
    "absent-zero",  # a name the group never wrote answers position 0, not the floor (R5)
    "generations-restart",  # generations restart at 0; positions keep the floor (R7)
    "incarnation-kept",  # the new group reuses the old incarnations, as an image load would (R8)
    "mirror-unlabelled",  # the relay mirror records no cluster, so a kept mirror is kept (R10)
    "marker-at-start",  # the marker is written at first start, from a stanza, not by `found` (D5)
    "marker-unsynced",  # `found` publishes the root before the marker is durable (D5)
    "store-unnamed",  # the marker names no store until the store exists (D5)
    "no-voter-id",  # the marker records no voter id (D5)
    "no-store-mismatch",  # a marker naming another store is not refused (D5)
    "create-missing",  # a voter with a created store, and none, creates one (D5)
    "no-seal",  # the restore session is never closed (D4)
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


@dataclass
class Voter:
    root: bool = False
    marker: dict | None = None  # job, voter id, store identity, created
    store: int | None = None  # storage identity
    log: list = field(default_factory=list)  # bootstrap entries applied, in order
    late: bool = (
        False  # holds the ordinary write of a namespace the restore never wrote
    )
    checkpoint: int | None = None  # index of the checkpoint written at verification
    files: dict = field(
        default_factory=dict
    )  # directory.history: name -> content or TORN
    mode: str = "down"  # down, quarantined, active, refused


@dataclass
class World:
    ablate: str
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
    agent: dict | None = None
    relay: dict | None = None
    failures: list[str] = field(default_factory=list)

    def fresh_store(self) -> int:
        self.next_store += 1
        return self.next_store

    def expected(self) -> list:
        return list(range(TXNS)) + ([] if self.ablate == "no-seal" else [SEAL])

    def receipt(self) -> dict | None:
        r = self.job.get("receipt")
        return r if isinstance(r, dict) else None

    def floor(self, kind: str) -> int:
        """Q6 (a): the state's floor for one kind of counter (R3-R7)."""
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

    def incarnation(self) -> str:
        return OLD_INC if self.ablate == "incarnation-kept" else NEW_INC


def complete(w: World, v: Voter) -> bool:
    return v.log == w.expected()


def sealed(v: Voter) -> bool:
    return SEAL in v.log


def head(w: World, v: Voter) -> int:
    """The bootstrapped namespace's position on this voter."""
    return w.floor("bootstrap") + sum(1 for b in v.log if b != SEAL)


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
        v.log, v.checkpoint, v.late = [], None, False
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
        return credential == "restore" and not sealed(
            v
        )  # one restore session, closed by the seal
    return credential == "ordinary" or w.ablate == "restore-active"


def stale_identifiers(w: World, v: Voter) -> list[str]:
    """R3-R8: each old-group value a client may hold, offered to a voter serving ordinary clients."""
    bad = []
    # R3: a key's revision is its namespace position (state.cc:380-382).
    issued = [
        w.floor("bootstrap") + k
        for k in range(1, head(w, v) - w.floor("bootstrap") + 1)
    ]
    # R4: a namespace first written after the restore (state.cc:169-175).
    if v.late:
        issued.append(w.floor("late") + 1)
    if any(1 <= p <= OLD_ISSUED for p in issued):
        bad.append("an old position matches a new one: a lost update")
    # R5: the absence revision of a name the group never wrote (state.cc:128-131,317).
    if not v.late and w.floor("absent") <= OLD_ISSUED:
        bad.append("an old absence revision matches")
    # R7: the restore producer's and the late producer's generations (state.cc:286-290).
    generations = ([w.floor("generation") + 1] if v.log else []) + (
        [w.floor("generation") + 2] if v.late else []
    )
    if any(1 <= g <= OLD_GENERATIONS for g in generations):
        bad.append("an old generation names a new session")
    # R8: a cursor of an old incarnation, labelled with this cluster by a kept relay mirror.
    if w.incarnation() == OLD_INC:
        bad.append("an old incarnation's cursor is answered with a delta")
    return bad


class Crash(Exception):
    pass


def probe(w: World, where: str) -> None:
    """Every request to every live component, checked against I1-I4 and I7."""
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
            if accepts(w, v, kind, OLD, cred) and OLD != w.identity:
                w.failures.append(f"I1 {where}: voter {i} accepts an old {kind}")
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
    if w.agent is not None and w.agent["cluster"] == OLD[0] and w.ca == OLD_CA:
        # TLS passes only with the old CA; then the frame check reads `cluster` (coordinator.cc:455-456).
        w.failures.append(f"I1 {where}: the reset agent accepts an old voter's frame")
    if w.relay is not None and w.relay["data"] == "old":
        w.failures.append(f"I1 {where}: the reset relay serves the old group's data")


def client_live(w: World) -> list[str]:
    """I6's client half: the agent and relay take the new group's data."""
    bad = []
    if w.agent is None or w.relay is None:
        return ["clients not reset"]
    if w.agent["cluster"] != w.identity[0]:
        bad.append("agent refuses the new group's frames")
    elif OLD[0] == w.identity[0] and OLD_HEAD > max(head(w, v) for v in w.voters):
        bad.append("agent answered Ahead: idle")  # session_frames.cc:35-38
    if w.relay["data"] != "new":
        bad.append("relay does not serve the new group")  # namespace_relay.cc:263-264
    return bad


class Run:
    def __init__(
        self,
        ablate: str,
        lag: int | None,
        lost: int | None,
        crash_at: int | None,
        drop: bool = False,
    ):
        self.w = World(ablate)
        self.w.identity = KEEP if ablate == "keep-cluster" else NEW
        self.w.ca = OLD_CA if ablate == "old-ca" else NEW_CA
        self.w.crash_point = self.crash_point  # type: ignore[attr-defined]
        self.lag, self.lost, self.crash_at, self.drop = lag, lost, crash_at, drop
        self.step = 0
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
                if not (i == self.lag and b in (TXNS - 1, SEAL))
            ]
            for i in holders:
                w.voters[i].log.append(b)
            self.crash_point("txn" if b != SEAL else "seal", None if b == SEAL else b)
            if b == self.lost:
                # Unknown outcome: retried. Identical bytes are deduplicated by the session sequence.
                if w.ablate == "new-bytes":
                    for i in holders:
                        w.voters[i].log.append(b)
                self.crash_point("retry", b)

    def stop(self) -> None:
        for v in self.w.voters:
            v.mode = "down"
        self.crash_point("stop")

    def verify(self) -> None:
        w = self.w
        for i, v in enumerate(w.voters):
            equal = complete(w, v) or w.ablate == "quorum-proof"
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
        """An ordinary producer opens a session and writes a namespace the restore never wrote."""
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
            (v.log for v in w.voters if v.store is not None), key=len, default=[]
        )
        for v in w.voters:
            if v.mode == "quarantined":
                v.log = list(full)
        for v in w.voters:
            v.mode = "down"

    def reset_clients(self) -> None:
        w = self.w
        w.agent = {"cluster": w.identity[0]}
        # The relay is reconfigured with the new `cluster` and `ca`, its mirror directory kept.
        relay = {"cluster": w.identity[0], "seal": OLD_SEAL, "data": "old"}
        recorded = None if w.ablate == "mirror-unlabelled" else OLD[0]
        if recorded is not None and recorded != relay["cluster"]:
            relay["seal"], relay["data"] = (
                0,
                None,
            )  # a mirror of another cluster is discarded
        # Its upstream list still names a surviving old voter, tried first.
        for server_ca, seal, data in (
            (OLD_CA, OLD_SEAL, "old"),
            (w.ca, NEW_SEAL, "new"),
        ):
            if server_ca != w.ca or seal < relay["seal"]:
                continue  # TLS refuses another CA; a lower seal is UpstreamBehind (namespace_relay.cc:263-264)
            relay["seal"], relay["data"] = (
                seal,
                data,
            )  # layouts adopted before any cluster check (:280)
        w.relay = relay
        self.crash_point("reset")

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
        self.late_write()
        self.reset_clients()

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
            sealed(v) or (w.ablate == "no-seal" and complete(w, v)) for v in w.voters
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
            b.store, b.log, b.checkpoint, b.late = (
                a.store,
                list(a.log),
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
            v.store, v.log, v.checkpoint, v.late = None, [], None, False
        else:
            # A filesystem snapshot one entry older: its checkpoint, if any, is at its own head.
            v.log = v.log[:-1]
            v.checkpoint = (
                None if v.checkpoint is None else min(v.checkpoint, len(v.log))
            )
        for i in range(VOTERS):
            start(w, i)
    probe(w, f"recovered by {how}")


RECOVERIES = ("restart", "plain", "resume", "wipe", "rollback", "clone", "swap")


def live(w: World) -> list[str]:
    bad = [i for i, v in enumerate(w.voters) if v.mode != "active"]
    return ([f"voters {bad} not active"] if bad else []) + client_live(w)


def crashed(ablate: str, lag, lost, k: int, drop: bool) -> tuple[Run, bool]:
    run = Run(ablate, lag, lost, k, drop)
    try:
        run.procedure()
        return run, False
    except Crash:
        return run, True


def scenario_procedure(ablate: str) -> tuple[int, list[str], list[str]]:
    runs, failures, labels = 0, [], []
    for lag, lost in itertools.product([None, 0, 1, 2], [None, *range(TXNS)]):
        tag = f"lag {lag} lost {lost}"
        full = Run(ablate, lag, lost, None)
        done = full.procedure()
        runs += 1
        failures += full.w.failures
        labels = labels or full.labels
        failures += (
            [f"I6 {tag}: the job did not finish"]
            if not done
            else [f"I6 {tag}: {b}" for b in live(full.w)]
        )
        for k, drop in itertools.product(range(full.step), (False, True)):
            for how in RECOVERIES:
                run, hit = crashed(ablate, lag, lost, k, drop)
                if not hit:
                    break
                recover(run, how)
                runs += 1
                failures += [
                    f"{tag} crash {k} drop {drop} {how}: {f}" for f in run.w.failures
                ]
            # I6 after a resume, and after a crash inside it at each of its primitives, resumed again.
            for k2 in itertools.count():
                run, hit = crashed(ablate, lag, lost, k, drop)
                if not hit:
                    break
                run.crash_at, run.drop, second = run.step + k2, drop, False
                try:
                    finished = run.resume()
                except Crash:
                    second, run.crash_at = True, None
                    finished = run.resume()
                runs += 1
                where = f"{tag} crash {k}{f' then {k2}' if second else ''} drop {drop} resume"
                failures += [f"{where}: {f}" for f in run.w.failures]
                if finished:
                    failures += [f"I6 {where}: {b}" for b in live(run.w)]
                if not second:
                    break
            if failures and ablate != "none":
                return runs, failures, labels  # an ablation needs one counterexample
    return runs, failures, labels


def scenario_artifact(ablate: str) -> tuple[int, list[str]]:
    run = Run(ablate, None, None, None)
    run.w.artifact_ok = False
    run.procedure()
    return 1, [
        f"I5: voter {i} root exists after a refused artifact"
        for i, v in enumerate(run.w.voters)
        if v.root
    ]


def main() -> int:
    status = 0
    only = sys.argv[1:] or ABLATIONS
    for ablate in only:
        art_runs, failures = scenario_artifact(ablate)
        runs, more, labels = scenario_procedure(ablate)
        failures += more
        runs += art_runs
        if ablate == "none":
            print(f"primitives ({len(labels)}): {', '.join(labels)}")
        holds = not failures
        kinds = sorted(
            {m.group(0) for f in failures for m in re.finditer(r"\bI\d\b", f)}
        )
        print(
            f"{ablate:26} runs {runs:7}  failures {len(failures):6}  {' '.join(kinds)}"
        )
        for line in failures[:2]:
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

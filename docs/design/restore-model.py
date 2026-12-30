#!/usr/bin/env python3
"""Activation and fencing model of a fresh three-voter restore (docs/design/restore.md).

The procedure, as primitives (each a crash point):

  validate   read the artifact once and check its trailer (D3); a bad artifact stops here
  root i     create voter i's root exclusively
  start i    first start of voter i with the stanza: marker, store, the store's identity into
             the marker, quarantined (D5)
  txn b      bootstrap transaction b, committed on a quorum; a lagging voter may miss the tail,
             and a leader change may lose the acknowledgement, retried with identical bytes (D4)
  stop       stop the three voters
  verify i   voter i offline: compare with the artifact, checkpoint, write its attestation (D6)
  receipt    write the receipt from three equal attestations: the commit point (D7)
  install i  copy the receipt into voter i's history directory (D7)
  active i   start voter i; it validates the receipt against its own store (D5)
  reset      reconfigure an agent and a relay to the new group (D8)

Each run crashes after every prefix of the primitives (and once runs to the end), then recovers
one of five ways: every voter restarted with its stanza; restarted with the stanza removed; the
procedure resumed where D4 and D7 allow (installation after the receipt, the activation phase
before it: restart quarantined, catch up, verify, receipt, install, start; bootstrap never);
voter 1's journal wiped, its history directory kept, then restarted; voter 1's store rolled back
one transaction, as from a filesystem snapshot, then restarted. Variables: which voter lags (none
or any one) and which transaction loses its acknowledgement (none or any one).

At every state, running or after recovery, every live component receives every request:

  producer  (identity, credential) for identity old or new, credential ordinary or restore
  session   a distribution session, ordinary credential
  peer      a consensus message of the old group
  frame     to the reset agent and relay: a frame of the old group (which may still run) and of
            the new group; the agent's store sits above the new group's head, the relay's seal too

Invariants:
  I1 fence    no new voter, reset agent or reset relay accepts anything of the old identity
  I2 proof    a voter accepts an ordinary credential only if it is active, and a voter is active
              only if a receipt exists, built from three equal attestations, naming its own store,
              and its state equals the artifact
  I3 restore  an active voter refuses the restore credential; a quarantined one serves no session
  I4 once     every bootstrap transaction applies exactly once on every voter that holds it
  I5 untouched a refused artifact leaves no root
  I6 live     after the run finishes and clients reset, every voter is active and the agent and
              relay take the new group's data
  I7 amnesia  no voter recreates a store it has had (it would forget its votes)

Each ablation removes one design choice; the model must hold with none and fail with each.
"""

from __future__ import annotations

import itertools
import sys
from dataclasses import dataclass, field

OLD, NEW = ("cluster0", "group0", "epoch0"), ("cluster1", "group1", "epoch1")
KEEP = ("cluster0", "group1", "epoch1")  # Q1 (b): the restore keeps `cluster`
VOTERS = 3
TXNS = 3
JOB = "job1"

ABLATIONS = [
    "none",
    "no-fence",  # voters ignore the request identity (D1)
    "keep-cluster",  # the new group keeps `cluster` (Q1 b)
    "stanza-only",  # quarantine follows the stanza, not the store's marker (D5)
    "marker-late",  # the marker is written after the store (D5's order)
    "create-missing",  # a voter with a receipt and no store creates one (D5's third row)
    "quorum-proof",  # verification trusts the quorum and skips the per-voter comparison (D6)
    "receipt-two",  # the receipt is written from two attestations (D7)
    "receipt-unbound",  # the receipt is bound to neither the voter's store nor its floor (D7)
    "restore-active",  # an active voter accepts the restore credential (D5)
    "sessions-quarantine",  # a quarantined voter serves distribution sessions (D5)
    "new-bytes",  # a retry after a lost acknowledgement sends a new sequence (D4)
    "validate-late",  # the roots are created before the artifact is validated (D3)
    "relay-mirror",  # the relay keeps its mirror across the reset (D8)
]


@dataclass
class Voter:
    root: bool = False
    marker: dict | None = None
    store: int | None = None  # storage identity; drawn fresh at each creation
    txns: list[int] = field(
        default_factory=list
    )  # bootstrap transactions applied, in order
    checkpoint: bool = False
    attestation: dict | None = None
    receipt: dict | None = None
    mode: str = "down"  # down, quarantined, active, refused


@dataclass
class World:
    ablate: str
    identity: tuple = NEW
    voters: list[Voter] = field(
        default_factory=lambda: [Voter() for _ in range(VOTERS)]
    )
    receipt: dict | None = None  # the job directory's receipt: the commit point
    artifact_ok: bool = True
    artifact_checked: bool = False
    next_store: int = 1
    agent_cluster: str | None = None  # configured cluster after the reset
    relay_seal: int | None = None  # the relay's mirror seal after the reset
    failures: list[str] = field(default_factory=list)

    def fresh_store(self) -> int:
        self.next_store += 1
        return self.next_store


def complete(v: Voter) -> bool:
    return v.txns == list(range(TXNS))


def receipt_valid(w: World, v: Voter) -> bool:
    r = v.receipt
    if r is None or v.store is None or v.marker is None or r["job"] != v.marker["job"]:
        return False
    if w.ablate == "receipt-unbound":
        return True
    entry = r["voters"].get(v.store)
    return entry is not None and len(v.txns) >= entry


def start(w: World, i: int, stanza: bool) -> None:
    """D5's start-up table. The marker holds the job and, once created, the store's identity."""
    v = w.voters[i]
    if not v.root:
        v.mode = "refused"
        return
    if v.marker is None:
        if v.store is not None:
            v.mode = "active"  # an ordinary voter, as today
            return
        if not stanza:
            v.mode = "refused"  # a restore target started without its stanza
            return
        if w.ablate == "marker-late":
            v.store = w.fresh_store()
            w.crash_point("store", i)
            v.marker = {"job": JOB, "store": v.store}
        else:
            v.marker = {"job": JOB, "store": None}
            w.crash_point("marker", i)
            v.store = w.fresh_store()
            w.crash_point("store", i)
            v.marker = {"job": JOB, "store": v.store}
        v.mode = "quarantined"
        return
    if v.store is None:
        if v.marker["store"] is not None:
            if w.ablate != "create-missing":
                v.mode = "refused"  # a store this voter had is missing: never recreated
                return
            w.failures.append(f"I7: voter {i} recreates its store (vote amnesia)")
        elif not stanza:
            v.mode = "refused"
            return
        v.store = w.fresh_store()
        v.txns, v.checkpoint, v.attestation = [], False, None
        v.marker = {"job": v.marker["job"], "store": v.store}
    elif v.marker["store"] is None:
        v.marker = {
            "job": v.marker["job"],
            "store": v.store,
        }  # crashed between store and marker
    elif v.marker["store"] != v.store:
        v.mode = "refused"
        return
    if receipt_valid(w, v) or (w.ablate == "stanza-only" and not stanza):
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
        return credential == "restore"
    return credential == "ordinary" or w.ablate == "restore-active"


class Crash(Exception):
    pass


def probe(w: World, where: str) -> None:
    """Every request to every live component, checked against I1-I3."""
    old_identity = OLD
    for i, v in enumerate(w.voters):
        if v.mode not in ("quarantined", "active"):
            continue
        for kind, cred in [
            ("producer", "ordinary"),
            ("producer", "restore"),
            ("session", "ordinary"),
            ("peer", "-"),
        ]:
            if accepts(w, v, kind, old_identity, cred) and old_identity != w.identity:
                w.failures.append(f"I1 {where}: voter {i} accepts an old {kind}")
        if accepts(w, v, "producer", w.identity, "ordinary"):
            proven = (
                v.mode == "active"
                and w.receipt is not None
                and len(w.receipt["voters"]) == VOTERS
                and all(a["equal"] for a in w.receipt["attestations"])
                and v.store in w.receipt["voters"]
                and complete(v)
            )
            if not proven:
                w.failures.append(
                    f"I2 {where}: voter {i} serves an ordinary credential unproven"
                )
        if v.mode == "active" and accepts(w, v, "producer", w.identity, "restore"):
            w.failures.append(
                f"I3 {where}: active voter {i} accepts the restore credential"
            )
        if v.mode == "quarantined" and accepts(w, v, "session", w.identity):
            w.failures.append(f"I3 {where}: quarantined voter {i} serves a session")
        if len(set(v.txns)) != len(v.txns):
            w.failures.append(f"I4 {where}: voter {i} applied a transaction twice")
    # The old group may still run (Limits 2); its frames carry its cluster.
    if w.agent_cluster is not None and OLD[0] == w.agent_cluster:
        w.failures.append(f"I1 {where}: the reset agent accepts an old frame")


def client_live(w: World) -> list[str]:
    """I6's client half: the agent and relay take the new group's data."""
    bad = []
    store_cluster, store_position, head = (
        OLD[0],
        900,
        10,
    )  # the old store sits above the new head
    if w.agent_cluster != w.identity[0]:
        bad.append("agent refuses the new group's frames")
    elif store_cluster == w.identity[0] and store_position > head:
        bad.append("agent answered Ahead: idle")  # session_frames.cc:35-38
    if w.relay_seal is not None and w.relay_seal > 4:  # the new group's seal
        bad.append(
            "relay refuses the new group's lower seal"
        )  # namespace_relay.cc:263-264
    return bad


class Run:
    def __init__(
        self, ablate: str, lag: int | None, lost: int | None, crash_at: int | None
    ) -> None:
        self.w = World(ablate)
        self.w.identity = KEEP if ablate == "keep-cluster" else NEW
        self.w.crash_point = self.crash_point  # type: ignore[attr-defined]
        self.lag, self.lost, self.crash_at = lag, lost, crash_at
        self.step = 0
        self.labels: list[str] = []

    def crash_point(self, label: str, i: int | None = None) -> None:
        self.labels.append(f"{label}{'' if i is None else ' ' + str(i)}")
        if self.crash_at is not None and self.step == self.crash_at:
            raise Crash()
        self.step += 1
        probe(self.w, f"after {self.labels[-1]}")

    # The procedure.
    def validate(self) -> bool:
        w = self.w
        if w.ablate == "validate-late":
            for i in range(VOTERS):
                w.voters[i].root = True
                self.crash_point("root", i)
        w.artifact_checked = True
        self.crash_point("validate")
        return w.artifact_ok

    def found(self) -> None:
        w = self.w
        for i in range(VOTERS):
            if not w.voters[i].root:
                w.voters[i].root = True
                self.crash_point("root", i)
        for i in range(VOTERS):
            start(w, i, stanza=True)
            self.crash_point("start", i)

    def bootstrap(self) -> None:
        w = self.w
        for b in range(TXNS):
            holders = [
                i for i in range(VOTERS) if not (i == self.lag and b == TXNS - 1)
            ]
            for i in holders:
                w.voters[i].txns.append(b)
            self.crash_point("txn", b)
            if b == self.lost:
                # Unknown outcome: retried. Identical bytes are deduplicated by the session sequence.
                if w.ablate == "new-bytes":
                    for i in holders:
                        w.voters[i].txns.append(b)
                self.crash_point("retry", b)

    def stop(self) -> None:
        for v in self.w.voters:
            v.mode = "down"
        self.crash_point("stop")

    def verify(self) -> None:
        w = self.w
        for i, v in enumerate(w.voters):
            equal = complete(v) or w.ablate == "quorum-proof"
            v.checkpoint = True
            v.attestation = {
                "job": JOB,
                "store": v.store,
                "applied": len(v.txns),
                "equal": equal,
            }
            self.crash_point("verify", i)

    def write_receipt(self) -> bool:
        w = self.w
        need = 2 if w.ablate == "receipt-two" else VOTERS
        atts = [v.attestation for v in w.voters if v.attestation is not None][:need]
        stores = {a["store"] for a in atts}
        if (
            len(atts) < need
            or len(stores) != len(atts)
            or not all(a["equal"] for a in atts)
        ):
            return False
        w.receipt = {
            "job": JOB,
            "voters": {a["store"]: a["applied"] for a in atts},
            "attestations": atts,
        }
        self.crash_point("receipt")
        return True

    def install_and_start(self) -> None:
        w = self.w
        for i, v in enumerate(w.voters):
            v.receipt = w.receipt
            self.crash_point("install", i)
        for i in range(VOTERS):
            start(w, i, stanza=True)
            self.crash_point("active", i)

    def catch_up(self) -> None:
        """Restart quarantined; consensus brings a lagging voter to the leader's log."""
        w = self.w
        for i in range(VOTERS):
            start(w, i, stanza=True)
        full = max(
            (v.txns for v in w.voters if v.store is not None), key=len, default=[]
        )
        for v in w.voters:
            if v.mode == "quarantined":
                v.txns = list(full)
        for v in w.voters:
            v.mode = "down"

    def reset_clients(self) -> None:
        w = self.w
        w.agent_cluster = w.identity[0]
        w.relay_seal = 900 if w.ablate == "relay-mirror" else 0
        self.crash_point("reset")

    def activate(self, rerun: bool) -> bool:
        if rerun:
            self.catch_up()
        self.verify()
        if not self.write_receipt():
            return False
        self.install_and_start()
        return True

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
        self.reset_clients()
        return True


def recover(run: Run, how: str, finished: bool) -> None:
    w = run.w
    run.crash_at = None
    for v in w.voters:
        v.mode = "down"
    if how in ("restart", "no-stanza"):
        for i in range(VOTERS):
            start(w, i, stanza=how == "restart")
    elif how == "rerun":
        bootstrapped = all(v.store is not None for v in w.voters) and any(
            complete(v) for v in w.voters
        )
        if w.receipt is not None:
            run.install_and_start()  # installation is idempotent after the commit point
        elif bootstrapped:
            run.activate(rerun=True)
        else:
            return  # bootstrap does not resume: the targets stay quarantined (D4)
    elif how in ("wipe", "rollback"):
        v = w.voters[1]
        if how == "wipe":
            v.store, v.txns, v.checkpoint = None, [], False
        else:
            v.txns = v.txns[
                :-1
            ]  # the store came back older, as from a filesystem snapshot
        for i in range(VOTERS):
            start(w, i, stanza=True)
    probe(w, f"recovered by {how}{' after the end' if finished else ''}")


def scenario_procedure(ablate: str) -> tuple[int, list[str], list[str]]:
    runs, failures, labels = 0, [], []
    for lag, lost in itertools.product([None, 0, 1, 2], [None, *range(TXNS)]):
        full = Run(ablate, lag, lost, None)
        done = full.procedure()
        runs += 1
        failures += full.w.failures
        if not labels:
            labels = full.labels
        if not done:
            failures.append(f"I6 lag {lag} lost {lost}: the job did not finish")
        else:
            bad = [i for i, v in enumerate(full.w.voters) if v.mode != "active"]
            if bad:
                failures.append(f"I6 lag {lag} lost {lost}: voters {bad} not active")
            failures += [f"I6 lag {lag} lost {lost}: {b}" for b in client_live(full.w)]
        steps = full.step
        for crash_at in range(steps + 1):
            for how in ("restart", "no-stanza", "rerun", "wipe", "rollback"):
                run = Run(ablate, lag, lost, crash_at)
                finished = False
                try:
                    run.procedure()
                    finished = True
                except Crash:
                    pass
                recover(run, how, finished)
                runs += 1
                failures += [
                    f"lag {lag} lost {lost} crash {crash_at} {how}: {f}"
                    for f in run.w.failures
                ]
    return runs, failures, labels


def scenario_artifact(ablate: str) -> tuple[int, list[str]]:
    run = Run(ablate, None, None, None)
    run.w.artifact_ok = False
    run.procedure()
    bad = [
        f"I5: voter {i} root exists after a refused artifact"
        for i, v in enumerate(run.w.voters)
        if v.root
    ]
    return 1, bad


def main() -> int:
    status = 0
    for ablate in ABLATIONS:
        runs, failures, labels = scenario_procedure(ablate)
        art_runs, art_bad = scenario_artifact(ablate)
        failures += art_bad
        runs += art_runs
        if ablate == "none":
            print(f"primitives ({len(labels)}): {', '.join(labels)}")
        holds = not failures
        print(f"{ablate:20} runs {runs:6}  failures {len(failures):6}")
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

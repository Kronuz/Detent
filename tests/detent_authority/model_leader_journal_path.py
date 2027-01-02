#!/usr/bin/env python3
"""Crash-point model of the leader's round (docs/design/leader-journal-path.md).

Three voters, two closed-loop client commands, terms. A depth-first walk visits every
interleaving of the leader's storage batches, the followers' appends and the acknowledgements,
and two run-continuing restarts: the leader closes and reopens (resuming its term), or crashes,
loses or keeps its outstanding batch, and restarts, resuming its term when the host's last
closed record matches what it recovered and otherwise electing a new leader in a later term (any
voter the logs allow). At every state it also crashes each nonempty set of voters, restarts them
from what is durable, and checks every election the recovered logs allow:

  I1 every receipted entry is in the live leader's log and in the elected leader's, by value;
  I2 every voter's recovered application (its log through its durable commit) and every live
     voter's delivered prefix are prefixes of that log, by value;
  I3 a read the live leader serves (once its commit holds an entry of its term), resumed or
     not, covers every receipted index;
  I4 one value per index and term, across every log, durable log and request in flight.

The current round (D0) and the proposed one (D1 + D2) must pass; each mutant must be caught.
A failed case prints a FAIL line with its values and the run exits 1.
"""

from __future__ import annotations

import itertools
import sys
from dataclasses import dataclass, replace

ROUNDS = 2  # client commands, each a unique value
RESTARTS = 2  # run-continuing restarts of the leader: close and reopen, or crash and restart
VOTERS = (0, 1, 2)
QUORUM = 2

Entry = tuple[int, str]  # (term, value)
Log = tuple[Entry, ...]
Request = tuple[int, Log, int]  # an AppendRequest: term, the leader's log, its commit


@dataclass(frozen=True)
class Design:
    name: str
    send_at_proposal: bool  # D1: the AppendRequest leaves beside the leader's own batch
    self_counts_pending: bool  # the leader counts entries its batch has not made durable
    acks_while_busy: bool  # acknowledgements count while a leader batch persists
    deliver_at_known_commit: bool  # D2: delivery follows the commit in memory
    read_at_known_commit: bool  # a read's index is the commit in memory, not the durable one
    close_at_durable_commit: bool  # closed_state() needs applied at the durable commit (core.h:398), not the known one
    resumed_sends_late: bool  # a resumed leader sends only what it holds durably, until its first batch lands
    resumed_persists_commit: bool  # a resumed leader persists a commit advance before delivery, until then


CURRENT = Design("D0 current", False, False, False, False, False, True, True, True)
PROPOSED = Design("D1+D2 proposed", True, False, True, True, True, True, False, False)
MUTANTS = (
    replace(PROPOSED, name="M1 ack before the leader's write is durable", self_counts_pending=True),
    replace(PROPOSED, name="M2 D2 with reads at the durable commit", read_at_known_commit=False),
    replace(PROPOSED, name="M3 D2 with a close guard at the known commit", close_at_durable_commit=False),
    replace(PROPOSED, name="M4 a resumed leader's first batch sent before it is durable", resumed_sends_late=False),
    replace(PROPOSED, name="M5 a resumed leader delivering a commit it has not persisted", resumed_persists_commit=False),
)


@dataclass(frozen=True)
class Batch:
    length: int  # the log length it makes durable
    commit: int  # the commit it makes durable
    kind: str  # entry, noop, commit, flush (a leader's); append (a follower's)
    sent: bool = False  # a leader's entries already went out
    ack: int = 0  # a follower's answer: the index its request verified
    term: int = 0  # a follower's answer: the term it answers in


@dataclass(frozen=True)
class Voter:
    term: int = 1
    log: Log = ()  # in memory: durable plus what the pending batch writes
    durable: Log = ()
    commit: int = 0  # known (hard state in memory)
    durable_commit: int = 0
    pending: Batch | None = None
    inbox: tuple[Request, ...] = ()  # a follower's held AppendRequests
    delivered: int = 0  # the application's prefix
    resumed: bool = False  # reopened as leader, no batch durable since


@dataclass(frozen=True)
class State:
    voters: tuple[Voter, ...]
    leader: int = 0
    acks: tuple[tuple[tuple[int, int], ...], ...] = ((), (), ())  # per voter: (term, index) answers in flight
    matched: tuple[int, ...] = (0, 0, 0)  # the leader's view, per voter
    receipts: tuple[tuple[int, Entry], ...] = ()
    proposed: int = 0  # client values proposed, each unique
    restarts: int = 0
    record: tuple[int, Log, int] | None = None  # the host's last closed record: term, log, commit


def put(voters: tuple[Voter, ...], index: int, voter: Voter) -> tuple[Voter, ...]:
    return voters[:index] + (voter,) + voters[index + 1 :]


def others(state: State) -> tuple[int, ...]:
    return tuple(v for v in VOTERS if v != state.leader)


def send(state: State, leader: Voter) -> State:
    voters = state.voters
    for f in others(state):
        follower = voters[f]
        voters = put(voters, f, replace(follower, inbox=follower.inbox + ((leader.term, leader.log, leader.commit),)))
    return replace(state, voters=voters)


def deliver(state: State, leader: Voter, through: int) -> State:
    receipts = dict(state.receipts)
    for index in range(leader.delivered + 1, through + 1):
        receipts.setdefault(index, leader.log[index - 1])  # a second value at a receipted index is I1's
    leader = replace(leader, delivered=max(leader.delivered, through))
    return replace(state, voters=put(state.voters, state.leader, leader), receipts=tuple(sorted(receipts.items())))


def advance(state: State, d: Design) -> State:
    """advance_commit: a quorum of matches at an entry of the term, the leader's own at its durable end."""
    leader = state.voters[state.leader]
    today = not d.deliver_at_known_commit or (leader.resumed and d.resumed_persists_commit)
    if leader.pending and today:
        return state  # today's Core advances only while no batch persists
    own = len(leader.log) if d.self_counts_pending else len(leader.durable)
    candidate = sorted((own, *(state.matched[f] for f in others(state))), reverse=True)[QUORUM - 1]
    if candidate <= leader.commit or leader.log[candidate - 1][0] != leader.term:
        return state
    leader = replace(leader, commit=candidate)
    if not today:
        return deliver(replace(state, voters=put(state.voters, state.leader, leader)), leader, candidate)
    # D0: the commit record persists alone; delivery waits for it.
    leader = replace(leader, pending=Batch(len(leader.durable), candidate, "commit"))
    return replace(state, voters=put(state.voters, state.leader, leader))


def merge(log: Log, entries: Log) -> Log:
    """A follower's log after an append carrying the leader's whole log (Raft's truncation rule)."""
    same = 0
    while same < min(len(log), len(entries)) and log[same] == entries[same]:
        same += 1
    if same == min(len(log), len(entries)):
        return entries if len(entries) >= len(log) else log
    return entries


def closable(leader: Voter, d: Design) -> bool:
    """closed_state(): nothing persisting, applied at the durable commit (a lagging commit is not)."""
    at = leader.durable_commit if d.close_at_durable_commit else leader.commit
    return leader.pending is None and leader.log == leader.durable and leader.delivered == at


def restart(state: State, leader: Voter, how: str, d: Design) -> list[tuple[str, State]]:
    """The leader restarts from `leader` (its recovered state): resumes its term or elects."""
    acks = tuple(() for _ in VOTERS)
    s = replace(state, acks=acks, matched=(0, 0, 0), restarts=state.restarts + 1)
    if state.record == (leader.term, leader.durable, leader.durable_commit):
        resumed = replace(leader, resumed=True)  # its heartbeat goes at once: it sends what it holds, durable
        return [(f"{how}, resumes term {leader.term}", send(replace(s, voters=put(s.voters, s.leader, resumed)), resumed))]
    voters = put(s.voters, s.leader, leader)
    term = max(v.term for v in voters) + 1

    def last(log: Log) -> tuple[int, int]:
        return (log[-1][0] if log else 0, len(log))

    out = []
    for w in VOTERS:
        if voters[w].pending is not None or sum(last(voters[v].log) <= last(voters[w].log) for v in VOTERS) < QUORUM:
            continue
        elected = tuple(replace(v, term=term, resumed=False) for v in voters)
        winner = elected[w]
        noop = replace(winner, log=winner.log + ((term, f"n{term}"),))
        noop = replace(noop, pending=Batch(len(noop.log), noop.commit, "noop", sent=d.send_at_proposal))
        e = replace(s, voters=put(elected, w, noop), leader=w)
        out.append((f"{how}, elects {w} in term {term}", send(e, noop) if d.send_at_proposal else e))
    return out


def events(state: State, d: Design):
    L = state.leader
    leader = state.voters[L]
    committed_all = leader.commit == len(leader.log)
    if state.proposed < ROUNDS and leader.pending is None and committed_all:
        n = state.proposed + 1
        grown = replace(leader, log=leader.log + ((leader.term, f"v{n}"),))
        early = d.send_at_proposal and not (d.resumed_sends_late and leader.resumed)
        # The entry's batch carries the hard state when it differs (take_staged).
        grown = replace(grown, pending=Batch(len(grown.log), grown.commit, "entry", sent=early))
        s = replace(state, voters=put(state.voters, L, grown), proposed=n)
        yield f"propose {n}", send(s, grown) if early else s
    if leader.pending is not None:
        batch = leader.pending
        done = replace(
            leader,
            durable=leader.log[: batch.length],
            durable_commit=max(leader.durable_commit, batch.commit),
            pending=None,
            resumed=False,  # the batch writes what the record does not name: it no longer matches
        )
        s = replace(state, voters=put(state.voters, L, done))
        if batch.kind in ("entry", "noop") and not batch.sent:
            s = send(s, done)
        if batch.kind == "commit":
            s = deliver(s, done, done.durable_commit)
        yield f"leader {batch.kind} durable", advance(s, d)
    if leader.pending is None and leader.commit > leader.durable_commit and d.deliver_at_known_commit:
        flushing = replace(leader, pending=Batch(len(leader.durable), leader.commit, "flush"))
        yield "tick flushes the commit", replace(state, voters=put(state.voters, L, flushing))
    for f in others(state):
        follower = state.voters[f]
        if follower.pending is None and follower.inbox:
            (term, entries, leader_commit), rest = follower.inbox[0], follower.inbox[1:]
            if term < follower.term:
                yield (
                    f"follower {f} drops a stale request",
                    replace(state, voters=put(state.voters, f, replace(follower, inbox=rest))),
                )
            else:
                log = merge(follower.log, entries)
                commit = max(follower.commit, min(leader_commit, len(entries)))
                batch = Batch(len(log), commit, "append", ack=len(entries), term=term)
                took = replace(follower, term=term, log=log, commit=commit, inbox=rest, pending=batch)
                yield f"follower {f} receives", replace(state, voters=put(state.voters, f, took))
        if follower.pending is not None:
            batch = follower.pending
            done = replace(
                follower,
                durable=follower.log[: batch.length],
                durable_commit=batch.commit,
                delivered=batch.commit,
                pending=None,
            )
            acks = list(state.acks)
            acks[f] = acks[f] + ((batch.term, batch.ack),)
            yield f"follower {f} durable", replace(state, voters=put(state.voters, f, done), acks=tuple(acks))
        if state.acks[f] and (d.acks_while_busy or leader.pending is None):
            acks, matched = list(state.acks), list(state.matched)
            term, index = acks[f][0]
            if term == leader.term and index <= len(leader.log):  # Core counts answers to its own flights
                matched[f] = max(matched[f], index)
            acks[f] = acks[f][1:]
            s = replace(state, acks=tuple(acks), matched=tuple(matched))
            yield f"leader takes follower {f}'s ack", advance(s, d)
    if state.restarts < RESTARTS:
        if closable(leader, d) and state.record != (leader.term, leader.durable, leader.durable_commit):
            s = replace(state, record=(leader.term, leader.durable, leader.durable_commit))
            yield from restart(s, replace(leader, commit=leader.durable_commit), "leader closes and reopens", d)
        lost = replace(leader, log=leader.durable, commit=leader.durable_commit, pending=None)
        recovered = [("leader crashes", lost)]
        if leader.pending is not None:  # the batch's bytes landed without its completion
            b = leader.pending
            kept = leader.log[: b.length]
            recovered.append(
                ("leader crashes, batch kept", replace(lost, log=kept, durable=kept, commit=max(leader.durable_commit, b.commit)))
            )
        for how, voter in recovered:
            voter = replace(voter, durable_commit=voter.commit, delivered=voter.commit)
            yield from restart(state, voter, how, d)


def prefix(shorter: Log, longer: Log) -> bool:
    return len(shorter) <= len(longer) and longer[: len(shorter)] == shorter


def up_to_date(log: Log) -> tuple[int, int]:
    return (log[-1][0] if log else 0, len(log))


def crash_failures(state: State, path: tuple[str, ...]) -> list[str]:
    failures = []
    for size in (1, 2, 3):
        for crashed in itertools.combinations(VOTERS, size):
            logs, commits, live = {}, {}, {}
            for i, voter in enumerate(state.voters):
                if i in crashed:
                    logs[i], commits[i] = voter.durable, voter.durable_commit
                else:  # a live voter's batch completes; its application keeps what it delivered
                    b = voter.pending
                    logs[i] = voter.log[: b.length] if b else voter.durable
                    commits[i] = max(voter.durable_commit, b.commit if b else 0)
                    live[i] = voter.log[: voter.delivered]
            for winner in VOTERS:
                if sum(up_to_date(logs[v]) <= up_to_date(logs[winner]) for v in VOTERS) < QUORUM:
                    continue
                final = logs[winner]
                case = f"after [{', '.join(path)}] crash {list(crashed)} elect {winner} log {list(final)}"
                for index, value in state.receipts:
                    if index > len(final) or final[index - 1] != value:
                        failures.append(f"I1 receipt {index}={value} lost {case}")
                for i in VOTERS:
                    if commits[i] > len(logs[i]) or not prefix(logs[i][: commits[i]], final):
                        failures.append(f"I2 voter {i} recovers {list(logs[i][: commits[i]])} {case}")
                    if i in live and not prefix(live[i], final):
                        failures.append(f"I2 voter {i} delivered {list(live[i])} {case}")
    return failures


def state_failures(state: State, d: Design, path: tuple[str, ...]) -> list[str]:
    failures = []
    where = f"after [{', '.join(path)}]"
    leader = state.voters[state.leader]
    for index, value in state.receipts:
        if index > len(leader.log) or leader.log[index - 1] != value:
            failures.append(f"I1 receipt {index}={value} not in leader {state.leader}'s log {list(leader.log)} {where}")
    top = max((index for index, _ in state.receipts), default=0)
    index = leader.commit if d.read_at_known_commit else leader.durable_commit
    # reads_at_commit() (core.h:1293): a leader serves reads once its commit holds an entry of its term.
    if index and leader.log[index - 1][0] == leader.term and index < top:
        failures.append(f"I3 live read at {index} misses receipt {top} {where}")
    values: dict[tuple[int, int], set[str]] = {}
    logs = [log for v in state.voters for log in (v.log, v.durable)] + [r[1] for v in state.voters for r in v.inbox]
    for log in logs:
        for i, (term, value) in enumerate(log, 1):
            values.setdefault((i, term), set()).add(value)
    for (i, term), held in sorted(values.items()):
        if len(held) > 1:
            receipted = dict(state.receipts).get(i)
            failures.append(
                f"I4 index {i} term {term} holds {sorted(held)}"
                + (f", {i}={receipted} receipted" if receipted else "")
                + f" {where}"
            )
    return failures


def explore(d: Design) -> tuple[int, int, int, list[str]]:
    start = State(voters=(Voter(), Voter(), Voter()))
    seen: set[State] = set()
    failures: list[str] = []
    crashes = resumed = 0
    stack: list[tuple[State, tuple[str, ...]]] = [(start, ())]
    while stack:
        state, path = stack.pop()
        if state in seen:
            continue
        seen.add(state)
        if len(seen) % 100000 == 0:
            print(f"  {d.name}: {len(seen)} states, {len(failures)} failures so far")
        crashes += 7
        resumed += state.voters[state.leader].resumed
        failures += crash_failures(state, path)
        failures += state_failures(state, d, path)
        moves = list(events(state, d))
        quiet = [m for m in moves if "crashes" not in m[0] and "closes" not in m[0]]
        if not quiet:
            leader = state.voters[state.leader]
            if leader.commit != len(leader.log) or leader.delivered != leader.commit:
                failures.append(
                    f"liveness: leader {state.leader} stuck at commit {leader.commit} of {len(leader.log)} after [{', '.join(path)}]"
                )
            if state.restarts == 0 and len(state.receipts) != ROUNDS:
                failures.append(f"liveness: receipts {state.receipts} after [{', '.join(path)}]")
        for label, nxt in moves:
            stack.append((nxt, path + (label,)))
    return len(seen), crashes, resumed, failures


def main() -> int:
    ok = True
    for design in (CURRENT, PROPOSED):
        states, crashes, resumed, failures = explore(design)
        conflicts = sum(f.startswith("I4") for f in failures)
        print(
            f"{design.name}: {states} states ({resumed} with a resumed leader), {crashes} crash cases, "
            f"{conflicts} resumed-leader conflicts (I4), {len(failures)} failures"
        )
        for kind in sorted({f.split()[0] for f in failures}):
            first = next(f for f in failures if f.split()[0] == kind)
            print(f"FAIL: {design.name}: {sum(f.split()[0] == kind for f in failures)} {kind} failures; first: {first}")
        ok &= not failures
    for mutant in MUTANTS:
        states, crashes, _, failures = explore(mutant)
        if failures:
            kinds = sorted({f.split()[0] for f in failures})
            print(f"caught {mutant.name}: {len(failures)} failing cases of {crashes} ({', '.join(kinds)}); first: {failures[0]}")
        else:
            print(f"FAIL: {mutant.name} not caught in {states} states")
            ok = False
    print("PASS" if ok else "FAILED")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())

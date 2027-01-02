#!/usr/bin/env python3
"""Crash-point model of the leader's round (docs/design/leader-journal-path.md).

Three voters, one leader term, two closed-loop rounds. A depth-first walk visits every
interleaving of the leader's storage batches, the followers' appends and the acknowledgements;
at every state it crashes each nonempty set of voters, restarts them from what is durable, and
checks every election the survivors' logs allow:

  I1 every receipted entry is in the elected leader's log, by index and value;
  I2 every voter's recovered application (its log through its durable commit) and every live
     voter's delivered prefix are prefixes of that log, by value;
  I3 a read the live leader serves, and one a cleanly closed and resumed leader serves,
     covers every receipted index.

The current round (D0) and the proposed one (D1 + D2) must pass; each mutant must be caught.
A failed case prints a FAIL line with its values and the run exits 1.
"""

from __future__ import annotations

import itertools
import sys
from dataclasses import dataclass, replace

ROUNDS = 2
LEADER, FOLLOWERS = 0, (1, 2)
VOTERS = (0, 1, 2)
QUORUM = 2


@dataclass(frozen=True)
class Design:
    name: str
    send_at_proposal: bool  # D1: the AppendRequest leaves beside the leader's own batch
    self_counts_pending: bool  # the leader counts entries its batch has not made durable
    acks_while_busy: bool  # acknowledgements count while a leader batch persists
    deliver_at_known_commit: bool  # D2: delivery follows the commit in memory
    read_at_known_commit: bool  # a read's index is the commit in memory, not the durable one
    close_flushes_commit: bool  # a clean close makes the commit in memory durable first


CURRENT = Design("D0 current", False, False, False, False, False, True)
PROPOSED = Design("D1+D2 proposed", True, False, True, True, True, True)
MUTANTS = (
    replace(PROPOSED, name="M1 ack before the leader's write is durable", self_counts_pending=True),
    replace(PROPOSED, name="M2 D2 with reads at the durable commit", read_at_known_commit=False),
    replace(PROPOSED, name="M3 D2 with a close that keeps the commit lag", close_flushes_commit=False),
)


@dataclass(frozen=True)
class Voter:
    log: tuple[str, ...] = ()  # in memory: durable plus what the pending batch writes
    durable: tuple[str, ...] = ()
    commit: int = 0  # known (hard state in memory)
    durable_commit: int = 0
    pending: tuple[int, int, str] | None = None  # (log length, commit, kind) being made durable
    inbox: tuple[tuple[tuple[str, ...], int], ...] = ()  # a follower's held AppendRequests
    delivered: int = 0  # the application's prefix


@dataclass(frozen=True)
class State:
    voters: tuple[Voter, Voter, Voter]
    acks: tuple[tuple[int, ...], tuple[int, ...]]  # per follower, matched indexes in flight
    matched: tuple[int, int]
    receipts: tuple[tuple[int, str], ...] = ()
    proposed: int = 0


def put(voters: tuple[Voter, ...], index: int, voter: Voter) -> tuple[Voter, Voter, Voter]:
    out = list(voters)
    out[index] = voter
    return (out[0], out[1], out[2])


def request(leader: Voter) -> tuple[tuple[str, ...], int]:
    return (leader.log, leader.commit)


def send(state: State, leader: Voter) -> State:
    voters = state.voters
    for f in FOLLOWERS:
        follower = voters[f]
        voters = put(voters, f, replace(follower, inbox=follower.inbox + (request(leader),)))
    return replace(state, voters=voters)


def deliver(state: State, leader: Voter, through: int) -> State:
    receipts = dict(state.receipts)
    for index in range(leader.delivered + 1, through + 1):
        receipts[index] = leader.log[index - 1]
    leader = replace(leader, delivered=max(leader.delivered, through))
    return replace(state, voters=put(state.voters, LEADER, leader), receipts=tuple(sorted(receipts.items())))


def advance(state: State, d: Design) -> State:
    """advance_commit: a quorum of matches, the leader's own at its durable end unless mutated."""
    leader = state.voters[LEADER]
    if leader.pending and not d.deliver_at_known_commit:
        return state  # today's Core advances only while no batch persists
    own = len(leader.log) if d.self_counts_pending else len(leader.durable)
    candidate = sorted((own, *state.matched), reverse=True)[QUORUM - 1]
    if candidate <= leader.commit:
        return state
    leader = replace(leader, commit=candidate)
    if d.deliver_at_known_commit:
        state = replace(state, voters=put(state.voters, LEADER, leader))
        return deliver(state, leader, candidate)
    # D0: the commit record persists alone; delivery waits for it.
    leader = replace(leader, pending=(len(leader.durable), candidate, "commit"))
    return replace(state, voters=put(state.voters, LEADER, leader))


def events(state: State, d: Design):
    leader = state.voters[LEADER]
    receipted = dict(state.receipts)
    if (
        state.proposed < ROUNDS
        and leader.pending is None
        and (state.proposed == 0 or state.proposed in receipted)
    ):
        n = state.proposed + 1
        grown = replace(leader, log=leader.log + (f"v{n}",))
        # The entry's batch carries the hard state when it differs (take_staged).
        grown = replace(grown, pending=(len(grown.log), grown.commit, "entry"))
        s = replace(state, voters=put(state.voters, LEADER, grown), proposed=n)
        yield f"propose {n}", send(s, grown) if d.send_at_proposal else s
    if leader.pending is not None:
        length, commit, kind = leader.pending
        done = replace(
            leader, durable=leader.log[:length], durable_commit=max(leader.durable_commit, commit), pending=None
        )
        s = replace(state, voters=put(state.voters, LEADER, done))
        if kind == "entry" and not d.send_at_proposal:
            s = send(s, done)
        if kind == "commit":
            s = deliver(s, done, done.durable_commit)
        yield f"leader {kind} durable", advance(s, d)
    if leader.pending is None and leader.commit > leader.durable_commit and d.deliver_at_known_commit:
        flushing = replace(leader, pending=(len(leader.durable), leader.commit, "flush"))
        yield "tick flushes the commit", replace(state, voters=put(state.voters, LEADER, flushing))
    for slot, f in enumerate(FOLLOWERS):
        follower = state.voters[f]
        if follower.pending is None and follower.inbox:
            (entries, leader_commit), rest = follower.inbox[0], follower.inbox[1:]
            log = entries if len(entries) > len(follower.log) else follower.log
            commit = max(follower.commit, min(leader_commit, len(entries)))
            took = replace(follower, log=log, commit=commit, inbox=rest, pending=(len(log), commit, "append"))
            yield f"follower {f} receives", replace(state, voters=put(state.voters, f, took))
        if follower.pending is not None:
            length, commit, _ = follower.pending
            done = replace(
                follower, durable=follower.log[:length], durable_commit=commit, delivered=commit, pending=None
            )
            acks = list(state.acks)
            acks[slot] = acks[slot] + (length,)
            s = replace(state, voters=put(state.voters, f, done), acks=(acks[0], acks[1]))
            yield f"follower {f} durable", s
        if state.acks[slot] and (d.acks_while_busy or leader.pending is None):
            acks = list(state.acks)
            matched = list(state.matched)
            matched[slot] = max(matched[slot], acks[slot][0])
            acks[slot] = acks[slot][1:]
            s = replace(state, acks=(acks[0], acks[1]), matched=(matched[0], matched[1]))
            yield f"leader takes follower {f}'s ack", advance(s, d)


def prefix(shorter: tuple[str, ...], longer: tuple[str, ...]) -> bool:
    return len(shorter) <= len(longer) and longer[: len(shorter)] == shorter


def crash_failures(state: State, path: tuple[str, ...]) -> list[str]:
    failures = []
    for size in (1, 2, 3):
        for crashed in itertools.combinations(VOTERS, size):
            logs, commits, live = {}, {}, {}
            for i, voter in enumerate(state.voters):
                if i in crashed:
                    logs[i], commits[i] = voter.durable, voter.durable_commit
                else:  # a live voter's batch completes; its application keeps what it delivered
                    length, commit = (voter.pending[0], voter.pending[1]) if voter.pending else (len(voter.durable), 0)
                    logs[i] = voter.log[:length] if voter.pending else voter.durable
                    commits[i] = max(voter.durable_commit, commit)
                    live[i] = voter.log[: voter.delivered]
            for winner in VOTERS:
                votes = [v for v in VOTERS if len(logs[v]) <= len(logs[winner])]
                if len(votes) < QUORUM:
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


def read_failures(state: State, d: Design, path: tuple[str, ...]) -> list[str]:
    failures = []
    leader = state.voters[LEADER]
    top = max((index for index, _ in state.receipts), default=0)
    index = leader.commit if d.read_at_known_commit else leader.durable_commit
    if index < top:
        failures.append(f"I3 live read at {index} misses receipt {top} after [{', '.join(path)}]")
    if leader.pending is None:
        closed = leader.commit if d.close_flushes_commit else leader.durable_commit
        if closed < top:
            failures.append(f"I3 resumed read at {closed} misses receipt {top} after [{', '.join(path)}]")
    return failures


def explore(d: Design) -> tuple[int, int, list[str]]:
    start = State(voters=(Voter(), Voter(), Voter()), acks=((), ()), matched=(0, 0))
    seen: set[State] = set()
    failures: list[str] = []
    crashes = 0
    stack = [(start, ())]
    finals = 0
    while stack:
        state, path = stack.pop()
        if state in seen:
            continue
        seen.add(state)
        crashes += 7
        failures += crash_failures(state, path)
        failures += read_failures(state, d, path)
        moves = list(events(state, d))
        if not moves:
            finals += 1
            if len(state.receipts) != ROUNDS:
                failures.append(f"liveness: stuck with receipts {state.receipts} after [{', '.join(path)}]")
        for label, nxt in moves:
            stack.append((nxt, path + (label,)))
    return len(seen), crashes, failures


def main() -> int:
    ok = True
    for design in (CURRENT, PROPOSED):
        states, crashes, failures = explore(design)
        print(f"{design.name}: {states} states, {crashes} crash cases, {len(failures)} failures")
        for failure in failures[:5]:
            print(f"FAIL: {design.name}: {failure}")
        ok &= not failures
    for mutant in MUTANTS:
        states, crashes, failures = explore(mutant)
        if failures:
            print(f"caught {mutant.name}: {len(failures)} failing cases of {crashes}; first: {failures[0]}")
        else:
            print(f"FAIL: {mutant.name} not caught in {states} states")
            ok = False
    print("PASS" if ok else "FAILED")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())

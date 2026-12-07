"""Models of the voter read lease (docs/design/voter-read-freshness.md, "Lease").

One row per design-review finding, plus the timing model the reviews started from. Each row runs
the rule the reviewed text stated ("old", must violate) and the rule the design states now
("fixed", must hold) against an oracle independent of either rule. The rows check the rules on
small scenarios, not Raft: the consensus simulation (consensus-read-lease A2) is the test.

    python3 -I lease_model.py [ROW ...] [--trials N] [--as-reviewed]

ROW is one of timing, L1, L2, L3, L4, L6, R1, R2, R3 (default: all). Exit 0 when every old rule
violates and every fixed rule holds, 1 otherwise. `--as-reviewed` runs each row's reviewed rule in
the fixed rule's place (the row's fails-without run) and exits 0 only when every one is caught.

  timing  one leader, the voter whose answer sets s_q, a leased follower; clocks within +-1%
  L1      the leader records only appends sent while reads_at_commit() holds (multi-voter)
  L2      the quorum counts the leader only while it is a voter of the membership in force
  L3      a transfer that aborts after a TimeoutNow left ends the term (the leader steps down)
  L4      Gone and LeaderGone keep the guard; answers name the leader's start nonce (reopen)
  L6      the follower drops an entry only when another dominates it
  R1      a lone voter is leased only once reads_at_commit() holds, not from its election
  R2      Void records only while reads_at_commit() holds; an abort returns to Unconfirmed while
          it is still false
  R3      a TimeoutNow leaves only once the leader's clock passes s_g + E - d, s_g the newest s_q
          it granted with
"""

from __future__ import annotations

import argparse
import itertools
import math
import random
import sys
from collections.abc import Callable
from dataclasses import dataclass

E, E_MAX, H, RHO, D = 1000, 2000, 100, 0.01, 2
K = (1 - RHO) / (1 + RHO)
L_L = math.floor((E - D) * K)  # 978 ms of the leader's clock
L_F = L_L - D  # 976 ms of the follower's clock (no k)
INF = math.inf


def quorum(n: int) -> int:
    return n // 2 + 1


@dataclass(frozen=True)
class Clock:
    offset: float
    rate: float

    def read(self, t: float) -> float:
        return self.offset + self.rate * t

    def at(self, reading: float) -> float:
        return (reading - self.offset) / self.rate


def rate(rng: random.Random) -> float:
    pick = rng.random()
    return (
        1 - RHO
        if pick < 0.35
        else 1 + RHO
        if pick < 0.7
        else rng.uniform(1 - RHO, 1 + RHO)
    )


def clock(rng: random.Random) -> Clock:
    return Clock(rng.uniform(0, 1e6), rate(rng))


# ---------------------------------------------------------------------------------------------
# A row is a list of cases; a must-hold case names the reviewed rule it replaces.


@dataclass(frozen=True)
class Case:
    label: str
    kind: str
    run: Callable[[str], int]
    rule: str
    reviewed: str | None = None

    @property
    def must_violate(self) -> bool:
        return self.reviewed is None


def sampled(
    name: str, trials: int, trial: Callable[[random.Random, str], int], scale: int = 100
) -> Callable[[str], int]:
    """Event-sampled trials run trials / scale: each samples a few hundred instants."""

    def run(rule: str) -> int:
        rng = random.Random(f"{name}-{rule}")
        return sum(trial(rng, rule) for _ in range(max(1, trials // scale)))

    return run


def report(row: str, cases: list[Case], as_reviewed: bool) -> bool:
    ok = True
    for case in cases:
        rule = case.reviewed if (as_reviewed and case.reviewed) else case.rule
        bad = case.run(rule)
        if case.must_violate:
            good, verdict = bad > 0, "violates" if bad else "NO VIOLATION"
        elif (
            rule != case.rule
        ):  # the reviewed rule in the fixed one's place: must be caught
            good, verdict = bad > 0, "caught" if bad else "NOT CAUGHT"
        else:
            good, verdict = bad == 0, "holds" if not bad else "VIOLATED"
        ok = ok and good
        label = (
            f"{case.label} [as reviewed: {rule}]" if rule != case.rule else case.label
        )
        print(f"  {row} {label:52s} {case.kind:9s} violations={bad:9d} {verdict}")
    return ok


# ---------------------------------------------------------------------------------------------
# timing: the follower lease is U_F = a + remaining - d. A margin <= 0 is a lease held at or after
# the earliest real time the voter whose answer set s_q may vote.


def lease_l(variant: str) -> int:
    return math.floor(E * K) if variant == "d-dropped" else L_L


def timing_trial(rng: random.Random, variant: str) -> tuple[float, float]:
    """Returns (margin, real staleness)."""
    cl, cv = clock(rng), clock(rng)
    same = rng.random() < 0.5
    cf = cv if same else clock(rng)
    t_s = rng.uniform(0, 100)
    u_l = rng.choice([0.0, rng.uniform(0, 200)])  # the leader's step used an older Tick
    s = math.floor(cl.read(t_s - u_l))
    t_v = t_s + rng.uniform(0, 300)  # V's arrival
    if variant == "stale-tick-voter":
        contact = math.floor(
            cv.read(t_v - rng.uniform(0, 3000))
        )  # stepped at the previous pass's Tick
    else:
        contact = math.floor(
            cv.read(t_v + rng.choice([0.0, rng.uniform(0, 50)]))
        )  # Receive::at
    r = cv.at(contact + E)
    if rng.random() < 0.3:  # V crashes and restarts
        t_r = t_v + rng.uniform(1, 600)
        r = (
            min(r, t_r)
            if variant == "no-start-guard"
            else max(r, cv.at(math.floor(cv.read(t_r)) + E))
        )
    u_ld = s + lease_l(variant)
    margin = r - cl.at(u_ld - 1)  # the leader holds while ceil(read) < U_L
    staleness = cl.at(u_ld - 1) - (t_s - u_l)
    t_a = (t_v + rng.uniform(0, 50)) if same else rng.uniform(t_s - 500, t_s + 400)
    a = math.floor(cf.read(t_a - rng.choice([0.0, rng.uniform(0, 200)])))
    arrive_a, arrive_v = t_a + rng.uniform(0, 300), t_v + rng.uniform(0, 300)
    t_g = max(arrive_a, arrive_v) + rng.choice([0.0, rng.uniform(0, 400)])
    if variant == "stale-tick-leader":
        reading_g = arrive_a - rng.uniform(0, 3000)
    else:
        reading_g = rng.uniform(
            max(arrive_a, arrive_v), t_g
        )  # Receive::at: at or after the arrival
    remaining = u_ld - math.floor(cl.read(reading_g))
    if remaining > 0:
        grant_arrival = (
            t_g + rng.uniform(0, 300) + rng.choice([0.0, rng.uniform(0, 3000)])
        )  # queued behind a stop
        k = K if variant == "k-kept" else 1.0
        d = 0 if variant == "d-dropped" else D
        anchor = (
            math.floor(cf.read(grant_arrival)) if variant == "anchor-at-arrival" else a
        )
        end_f = cf.at(anchor + math.floor(remaining * k) - d - 1)
        if end_f >= grant_arrival:
            margin = min(margin, r - end_f)
            staleness = max(staleness, end_f - (t_s - u_l))
    return margin, staleness


def timing_tight(variant: str) -> float:
    """The case the bound is tight on: the leader slow, the voter fast, the follower slow, no delay."""
    cl, cv, cf = Clock(0.0, 1 - RHO), Clock(0.999, 1 + RHO), Clock(0.0, 1 - RHO)
    r = cv.at(math.floor(cv.read(-3000 if variant == "stale-tick-voter" else 0)) + E)
    u_ld = math.floor(cl.read(0)) + lease_l(variant)
    remaining = u_ld - math.floor(
        cl.read(-3000 if variant == "stale-tick-leader" else 0)
    )
    k = K if variant == "k-kept" else 1.0
    d = 0 if variant == "d-dropped" else D
    anchor = math.floor(cf.read(2500 if variant == "anchor-at-arrival" else 0))
    return min(
        r - cl.at(u_ld - 1), r - cf.at(anchor + math.floor(remaining * k) - d - 1)
    )


def timing_run(trials: int) -> Callable[[str], int]:
    def run(variant: str) -> int:
        rng = random.Random(f"lease-{variant}")
        worst, stale, bad = INF, 0.0, 0
        for _ in range(trials):
            margin, staleness = timing_trial(rng, variant)
            worst, stale, bad = (
                min(worst, margin),
                max(stale, staleness),
                bad + (margin <= 0),
            )
        tight = timing_tight(variant)
        worst, bad = min(worst, tight), bad + (tight <= 0)
        print(
            f"    timing {variant:18s} min_margin_ms={worst:9.3f} tight_margin_ms={tight:8.3f} max_real_staleness_ms={stale:7.1f}"
        )
        return bad

    return run


def row_timing(trials: int) -> list[Case]:
    print(
        f"timing: E={E} rho={RHO} d={D} l_L={L_L} l_F={L_F} real bound (E-d)/(1+rho)={(E - D) / (1 + RHO):.1f}"
    )
    run = timing_run(trials)
    mutants = (
        "anchor-at-arrival",
        "no-start-guard",
        "stale-tick-leader",
        "stale-tick-voter",
    )
    return [
        *(Case(f"mutant {m}", "safety", run, m) for m in mutants),
        Case("design (U_F = a + remaining - d)", "safety", run, "design", "design"),
    ]


# ---------------------------------------------------------------------------------------------
# L1: a new leader N (3 voters, q = 2) whose commit at election may trail index i, which the old
# leader committed and acknowledged. Its NoOp at j > i commits at the first answer. Oracle: a lease
# held over A >= C_q with C_q < i (an answer missing an acknowledged write).


def l1_trial(rng: random.Random, rule: str) -> int:
    i = 100
    c0 = i - rng.randint(1, 5) if rng.random() < 0.6 else i
    j = i + rng.randint(1, 3)
    t_e = rng.uniform(1, 500)
    sends = [t_e + H * n for n in range(25)]
    answers: list[tuple[float, float]] = []  # (arrival, s)
    for _ in ("A", "B"):
        if rng.random() >= 0.3:
            answers += [
                (s + rng.uniform(1, 300), s) for s in sends if rng.random() > 0.2
            ]
    if not answers:
        return 0
    t_c = min(arrival for arrival, _ in answers)  # reads_at_commit() from here
    bad = 0
    for now in (t_c + 10 * n for n in range(200)):
        recorded = [
            s
            for arrival, s in answers
            if arrival <= now and (rule == "old" or s >= t_c)
        ]
        if not recorded:
            continue
        s_q = max(recorded)
        c_q = j if s_q >= t_c else c0  # N's commit index when it sent s_q
        bad += s_q + L_L > now and c_q < i
    return bad


def row_l1(trials: int) -> list[Case]:
    print("L1: the leader records only appends sent while reads_at_commit() holds")
    run = sampled("L1", trials, l1_trial)
    return [
        Case("old (any answered append)", "safety", run, "old"),
        Case("fixed (sent at reads_at_commit)", "safety", run, "fixed", "old"),
    ]


# ---------------------------------------------------------------------------------------------
# L2: exhaustive. The membership in force M_new is adjacent to the previous M_old (one member added
# or removed, the leader's own removal included); G answered recently, so their guard holds. The
# leader never votes while it leads, nor for election_min after. Oracle: a lease held (under M_new,
# or one granted under M_old) while some quorum of M_new or M_old is unguarded.


def l2_enumerate(rule: str) -> int:
    bad = 0
    for n in range(1, 7):
        others = list(range(1, n + 1))
        for leader_in_new in (True, False):
            new = set(others) | ({0} if leader_in_new else set())
            olds = (
                [new | {n + 1}] if leader_in_new else [new | {0}]
            )  # a member removed; the leader removed itself
            if leader_in_new and len(others) > 1:
                olds.append(new - {others[-1]})  # a member added
            for old in olds:
                pool = sorted((old | new) - {0})
                for size in range(len(pool) + 1):
                    for g in itertools.combinations(pool, size):
                        guarded = set(g)
                        held_new = len(guarded & new) + (
                            1 if (0 in new or rule == "old") else 0
                        ) >= quorum(len(new))
                        held_old = len(guarded & old) + (
                            1 if 0 in old else 0
                        ) >= quorum(len(old))
                        electable = any(
                            len(m - guarded - {0}) >= quorum(len(m))
                            for m in (new, old)
                            if m
                        )
                        bad += (
                            held_new or (rule == "fixed" and held_old)
                        ) and electable
    return bad


def row_l2(_: int) -> list[Case]:
    print(
        "L2: the leader counts in s_q only while a voter of the membership in force (exhaustive, n <= 6)"
    )
    return [
        Case("old (leader always counted)", "safety", l2_enumerate, "old"),
        Case("fixed (as advance_commit)", "safety", l2_enumerate, "fixed", "old"),
    ]


# ---------------------------------------------------------------------------------------------
# L3: a transfer starts at 0; the leader is Void (no lease, no grant) and the follower leases it
# granted before end by g_end. A TimeoutNow is sent each heartbeat from `first` until the transfer
# ends and may arrive late; the target wins at its first arrival (the guard bypassed). Unwon by
# election_max, the transfer aborts. Oracles: safety, a term-t lease held when the target wins;
# liveness, the leader leads on after the abort and never holds a lease again.


def l3_trial(rng: random.Random, rule: str) -> int:
    g_end = rng.uniform(0, L_F)
    caught_up = rng.uniform(0, 1.5 * E_MAX)
    first = caught_up if rule == "no-wait" else max(caught_up, g_end)
    sends = [first + H * n for n in range(40) if first + H * n < E_MAX]
    reachable = rng.random() < 0.5
    arrivals = (
        sorted(s + rng.choice([rng.uniform(1, 5), rng.uniform(1, 4000)]) for s in sends)
        if reachable
        else []
    )
    t_w = arrivals[0] if arrivals else INF
    leases = [(0.0, g_end)]
    stuck = False
    if t_w >= E_MAX:  # aborted
        if rule == "naive" or (
            rule in ("fixed", "no-wait") and not sends
        ):  # Void ends, the leader leads on
            leases.append((E_MAX + H + rng.uniform(1, 300), INF))
        elif rule == "old":  # Void to the end of a term nothing ends
            stuck = True
        # fixed and no-wait with a TimeoutNow sent: the leader steps down, no term-t lease after it
    unsafe = any(lo <= t_w < hi for lo, hi in leases)
    return int(unsafe) + int(stuck)


def row_l3(trials: int) -> list[Case]:
    print(
        "L3: an abort after a TimeoutNow left ends the term; no TimeoutNow before granted leases end"
    )
    run = sampled("L3", trials, l3_trial, 1)
    return [
        Case("old (Void to the term's end)", "liveness", run, "old"),
        Case("naive exit (Void ends at abort)", "safety", run, "naive"),
        Case("no wait for granted leases", "safety", run, "no-wait"),
        Case("fixed (abort steps down)", "both", run, "fixed", "old"),
    ]


# ---------------------------------------------------------------------------------------------
# L4 Gone/LeaderGone, exhaustive over n in 3..5: the fenced leader underwrote leases from a quorum
# G's answers; Gone (or LeaderGone) reaches `heard`. Oracle: a member of G that did not hear it still
# holds its lease while a quorum of unguarded voters exists.


def l4_gone(rule: str) -> int:
    bad = 0
    for n in range(3, 6):
        others, q = list(range(1, n)), quorum(n)
        for size in range(q - 1, n):
            for g in itertools.combinations(others, size):
                for hsize in range(len(others) + 1):
                    for heard in itertools.combinations(others, hsize):
                        guarded = set(g) - (set(heard) if rule == "old" else set())
                        holders = set(g) - set(heard)
                        bad += bool(holders) and len(set(others) - guarded) >= q
    return bad


# L4 reopen: the token counter restarts at reopen. V answered the old incarnation's rpc (start 1,
# token r) at t_v and is cut off; the reopened leader (start 2) sends tokens 1..r again, r at s_new,
# and the late answer arrives after it. The leader credits the answer against its records under the
# rule's key. Oracle: a credited lease outlives V's guard.


def l4_reopen_trial(rng: random.Random, rule: str) -> int:
    def key(start: int, token: int) -> tuple[int, ...]:
        return (token,) if rule == "old" else (start, token)

    rate_l, rate_v = rate(rng), rate(rng)
    token = rng.randint(1, 50)
    t_v = rng.uniform(0, 50)
    s_new = t_v + rng.uniform(0, 3500)
    arrival = s_new + rng.uniform(1, 2000)
    records = {key(2, n): s_new - H * (token - n) for n in range(1, token + 1)}
    credited = records.get(key(1, token))
    if credited is None:
        return 0
    return int(credited + L_L / rate_l > max(t_v + E / rate_v, arrival))


def row_l4(trials: int) -> list[Case]:
    print(
        "L4: Gone and LeaderGone keep the guard; answers name the leader's start nonce"
    )
    reopen = sampled("L4r", trials, l4_reopen_trial, 1)
    return [
        Case("old (Gone clears the guard)", "safety", l4_gone, "old"),
        Case("fixed (guard runs out)", "safety", l4_gone, "fixed", "old"),
        Case("old reopen (token alone)", "safety", reopen, "old"),
        Case("fixed reopen (start, token)", "safety", reopen, "fixed", "old"),
    ]


# ---------------------------------------------------------------------------------------------
# L6: a follower under writes (one commit every 10 ms), grants every heartbeat naming a C_q a
# heartbeat and a round trip old, apply lagging by `lag`. Oracle: a lookup that differs from a
# reference keeping every entry.


def lookup(entries: list[tuple[int, float]], applied: int, now: float) -> float:
    return max((u for i, u in entries if i <= applied and u > now), default=0.0)


def l6_trial(rng: random.Random, rule: str) -> int:
    lag = rng.uniform(0, 400)
    grants: list[tuple[float, int, float]] = []  # (arrival, index, U_F)
    for n in range(1, 40):
        g = n * H + rng.uniform(0, 20)
        s_q = g - rng.uniform(50, 200)
        a = g - rng.uniform(1, 50)
        grants.append(
            (g + rng.uniform(1, 50), math.floor(s_q / 10), a + (s_q + L_L - g) - D)
        )
    grants.sort()
    kept: list[tuple[int, float]] = []
    every: list[tuple[int, float]] = []
    bad, nxt = 0, 0
    for now in (5 * n for n in range(2, 900)):
        while nxt < len(grants) and grants[nxt][0] <= now:
            _, index, u_f = grants[nxt]
            nxt += 1
            every.append((index, u_f))
            if rule == "old":  # entries with a lower index and a lower U_F dropped
                kept = [(i, u) for i, u in kept if not (i < index and u < u_f)]
                kept.append((index, u_f))
            elif not any(
                i <= index and u >= u_f for i, u in kept
            ):  # dropped only when dominated
                kept = [(i, u) for i, u in kept if not (index <= i and u_f >= u)]
                kept.append((index, u_f))
        kept = [(i, u) for i, u in kept if u > now]
        applied = math.floor((now - lag) / 10)
        bad += lookup(kept, applied, now) != lookup(every, applied, now)
    return bad


def row_l6(trials: int) -> list[Case]:
    print("L6: drop a follower entry only when another dominates it")
    run = sampled("L6", trials, l6_trial)
    return [
        Case("old (lower index and U_F dropped)", "liveness", run, "old"),
        Case("fixed (dominated only)", "both", run, "fixed", "old"),
    ]


# ---------------------------------------------------------------------------------------------
# R1: a lone voter elected with commit c0 and last index `last`. The old leader acknowledged some
# i <= last (a group shrunk to this voter committed it with its answer alone). With commit equal to
# last the voter defers its NoOp and reads_at_commit() holds at once; with commit below last
# (consensus's crash_commit_below_last) its NoOp at last + 1 commits at its local fsync, t_f. Its
# s_q is its own now and C_q its commit then; it answers at its applied index A when held and
# A >= C_q. Oracles: safety, an answer at A < i; liveness, a deferred lone voter refusing with
# A >= C_q.


def r1_trial(rng: random.Random, rule: str) -> int:
    last = 100
    deferred = rng.random() < 0.4
    c0 = last if deferred else last - rng.randint(1, 5)
    i = rng.randint(c0 - 2, last)  # the newest write the old leader acknowledged
    t_f = INF if deferred else rng.choice([rng.uniform(0.1, 20), rng.uniform(20, 500)])
    apply_delay = rng.uniform(0, 5)

    def commit(t: float) -> int:
        return last + 1 if t >= t_f else c0

    instants = sorted(
        {
            *(2.0 * n for n in range(300)),
            *(t_f + x for x in (0.0, 1.0, 5.0) if t_f < INF),
        }
    )
    bad = 0
    for now in instants:
        held = True if rule == "old" else (deferred or now >= t_f)  # reads_at_commit()
        c_q, applied = commit(now), commit(now - apply_delay)
        if applied < c_q:
            continue  # apply trails: no lookup answers
        if held:
            bad += applied < i
        elif deferred:
            bad += 1  # a deferred lone voter refused
    return bad


def row_r1(trials: int) -> list[Case]:
    print(
        "R1: a lone voter is leased once reads_at_commit() holds (a deferred NoOp: at once)"
    )
    run = sampled("R1", trials, r1_trial)
    return [
        Case("old (leased from its election)", "safety", run, "old"),
        Case("fixed (leased at reads_at_commit)", "both", run, "fixed", "old"),
    ]


# ---------------------------------------------------------------------------------------------
# R2: a new leader N (3 voters, q = 2) with commit c0 below i, which the old leader acknowledged.
# A transfer to B starts at t_x, before N's NoOp commits; B is cut off, so no TimeoutNow leaves (it
# needs B matched) and the transfer aborts at t_x + election_max. A's link heals at h: answers to
# appends sent before h are lost. A's first answer arrives at t_c and commits the NoOp
# (reads_at_commit() from then). Old: Void records every append it sends, an abort goes to Lapsed.
# Fixed: every state records only while reads_at_commit() holds; an abort before it returns to
# Unconfirmed. Oracle: a lease held over A >= C_q with C_q < i. A rule that never leases after the
# abort counts as a violation (it would check nothing).


def r2_trial(rng: random.Random, rule: str) -> tuple[int, int]:
    """Returns (violations, leased instants)."""
    i = 100
    c0, j = i - rng.randint(1, 5), i + rng.randint(1, 3)
    t_x = rng.uniform(0, 300)
    abort = t_x + E_MAX
    h = rng.uniform(0, 2 * E_MAX)
    answers = [
        (s + rng.choice([rng.uniform(1, 5), rng.uniform(1, 300)]), s)
        for s in (H * n for n in range(80))
        if s >= h and rng.random() > 0.1
    ]
    if not answers:
        return 0, 0
    t_c = min(arrival for arrival, _ in answers)
    if t_c <= t_x:
        return 0, 0  # the NoOp committed before the transfer: L1's case

    def recorded(s: float) -> bool:
        return s >= t_c or (rule == "old" and t_x <= s < abort)

    bad = leased = 0
    for now in (abort + 10 * n for n in range(500)):
        if rule == "fixed" and now < t_c:
            continue  # Unconfirmed: no lease
        newest = [s for arrival, s in answers if arrival <= now and recorded(s)]
        if not newest:
            continue
        s_q = max(newest)  # q = 2: N's own now and A's newest recorded answer
        if s_q + L_L > now:
            leased += 1
            bad += (j if s_q >= t_c else c0) < i
    return bad, leased


def row_r2(trials: int) -> list[Case]:
    print(
        "R2: Void records only while reads_at_commit() holds; an abort before it returns to Unconfirmed"
    )

    def run(rule: str) -> int:
        rng = random.Random(f"R2-{rule}")
        results = [r2_trial(rng, rule) for _ in range(max(1, trials // 100))]
        bad, leased = sum(b for b, _ in results), sum(n for _, n in results)
        print(f"    R2 {rule:5s} leased instants after the abort={leased}")
        return bad + (leased == 0)

    return [
        Case("old (Void records every append; abort Lapsed)", "safety", run, "old"),
        Case("fixed (records at reads_at_commit)", "safety", run, "fixed", "old"),
    ]


# ---------------------------------------------------------------------------------------------
# R3: the TimeoutNow's wait, on the leader's clock, clocks within +-1%. The follower's lease is
# U_F = a + remaining - d; the TimeoutNow and the transferred election take no time, and the vote
# bypasses every guard. With some chance a membership change lowers s_q, so a later grant carries
# an older s_q than an earlier one. Oracle (Guarantee 1): no follower lease held at or after the
# transferred election.
#   wait-UL    its clock reaches the newest granted U_L ("waits for the last granted U_F")
#   wait-lF    l_F after the transfer starts ("at most l_F")
#   wait-E-d   its clock reaches s_g + E - d, s_g the newest s_q it granted with (the fix)
#   last-E-d   wait-E-d with the last grant's s_q, not the newest (reported)
#   k+wait-UL  wait-UL with the follower's lease scaled by k (the alternative fix, must hold)


def r3_trial(
    rng: random.Random,
    rule: str,
    cl: Clock | None = None,
    cf: Clock | None = None,
    zero: bool = False,
) -> float:
    """Returns the margin: election real time minus the latest follower lease end; <= 0 violates."""
    cl, cf = cl or clock(rng), cf or clock(rng)
    k = K if rule == "k+wait-UL" else 1.0
    s1 = math.floor(cl.read(0.0))
    t_a = 0.0 if zero else rng.uniform(-300, 200)
    t_g = max(0.0, t_a) + (0.0 if zero else rng.uniform(0, 300))
    grants = [
        (s1, t_a, t_g)
    ]  # (s_q, the follower's answer, the granting step), real times
    if (
        not zero and rng.random() < 0.3
    ):  # a membership change lowers s_q; a later grant carries it
        t_g2 = t_g + rng.uniform(1, 300)
        grants.append(
            (s1 - math.floor(rng.uniform(0, 300)), rng.uniform(t_g, t_g2), t_g2)
        )
    end_f, granted = -INF, []
    for s_q, t_ans, t_step in grants:
        remaining = s_q + L_L - math.floor(cl.read(t_step))
        if remaining <= 0:
            continue
        granted.append(s_q)
        u_f = math.floor(cf.read(t_ans)) + math.floor(remaining * k) - D
        end_f = max(end_f, cf.at(u_f - 1))  # held while ceil(reading) < U_F
    if not granted:
        return INF
    t_x = grants[-1][2] + (
        0.0 if zero else rng.uniform(0, 100)
    )  # the transfer starts after the last grant
    if rule in ("wait-UL", "k+wait-UL"):
        threshold = max(granted) + L_L
    elif rule == "wait-lF":
        threshold = math.floor(cl.read(t_x)) + L_F
    elif rule == "last-E-d":
        threshold = granted[-1] + E - D
    else:
        threshold = max(granted) + E - D
    depart = max(
        t_x, cl.at(threshold)
    )  # a Tick's floored reading reaches the threshold
    return depart - end_f


def r3_run(trials: int) -> Callable[[str], int]:
    def run(rule: str) -> int:
        rng = random.Random(f"R3-{rule}")
        worst, bad = INF, 0
        for _ in range(trials):
            m = r3_trial(rng, rule)
            worst, bad = min(worst, m), bad + (m <= 0)
        tight = r3_trial(
            rng, rule, Clock(0.0, 1 + RHO), Clock(0.5, 1 - RHO), zero=True
        )  # leader fast, follower slow
        worst, bad = min(worst, tight), bad + (tight <= 0)
        print(
            f"    R3 {rule:10s} violations={bad} min_margin_ms={worst:8.3f} tight_margin_ms={tight:8.3f}"
        )
        return bad

    return run


def row_r3(trials: int) -> list[Case]:
    print(
        f"R3: a TimeoutNow once the leader's clock passes s_g + E - d (l_L={L_L} l_F={L_F})"
    )
    run = r3_run(trials)
    run("last-E-d")  # reported: why s_g is the newest s_q granted, not the last
    return [
        Case("old wait-UL (last granted U_F)", "safety", run, "wait-UL"),
        Case("old wait-lF (at most l_F)", "safety", run, "wait-lF"),
        Case(
            "alternative k+wait-UL (k restored)", "safety", run, "k+wait-UL", "wait-UL"
        ),
        Case("fixed wait-E-d (s_g + E - d)", "safety", run, "wait-E-d", "wait-UL"),
    ]


ROWS: dict[str, Callable[[int], list[Case]]] = {
    "timing": row_timing,
    "L1": row_l1,
    "L2": row_l2,
    "L3": row_l3,
    "L4": row_l4,
    "L6": row_l6,
    "R1": row_r1,
    "R2": row_r2,
    "R3": row_r3,
}


def main() -> int:
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("rows", nargs="*", metavar="ROW")
    parser.add_argument("--trials", type=int, default=400_000)
    parser.add_argument(
        "--as-reviewed",
        action="store_true",
        help="run each row's reviewed rule in the fixed rule's place",
    )
    args = parser.parse_args()
    unknown = [r for r in args.rows if r not in ROWS]
    if unknown:
        parser.error(f"unknown rows {unknown}; choose from {list(ROWS)}")
    ok = True
    for name in args.rows or list(ROWS):
        ok = report(name, ROWS[name](args.trials), args.as_reviewed) and ok
    print("PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())

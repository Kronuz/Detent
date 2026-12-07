# voter-read-freshness review: design (Lease, round 2)

Commit: 23ea40b8bb4cdcd48ea48f1cda7028279b4fe50a
Verdict: CHANGES
Date: 2026-12-07

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Scope: the whole "Lease" section of docs/design/voter-read-freshness.md at `Detent:23ea40b8`
(`git diff 444fc1a0 23ea40b8`, then every state and event of the leader, follower and vote-guard
tables), the journal's rulings 22-28 and "Proposed consensus quest", the quest file
consensus-read-lease, D189, D187(2), D144, D185. Consensus read at `consensus:0951180`.

The fixes close L2, L4 and L6, and L3's absorbing Void. Three defects remain, each in a rule the
fix round touched: the lone-voter exception and the Void row reopen L1's hole (R1, R2), and
dropping `k` (round 1's N2, my error) makes "TimeoutNow waits for the last granted `U_F`" end up
to 18 ms too early (R3, probe job). Each has a one-line fix.

## Status of round 1's blocking findings

| ID | Status | Why |
|---|---|---|
| L1 | not closed | "Leader" states the rule right (records only while `reads_at_commit()` holds), but its lone-voter sentence (R1) and the Void row (R2) count appends whose `C` trails the term's first index. |
| L2 | closed | `s_q` counts the leader only while it votes in the membership in force. Consensus changes membership in single steps only (`membership.h:118`), so adjacent quorums intersect; the model's L2 row enumerates that exhaustively (n <= 6, the leader's own removal included). A promoted learner's earlier answers count once it votes; its guard holds because the contact is stamped at every member today (`core.h:1378`), which the design should say (N-d). |
| L3 | closed | Void has an exit: an abort before any TimeoutNow left ends Void, one after steps the leader down. The step-down cannot stall the group (probe `stepdown_liveness.py`, below). The wait before the TimeoutNow is R3, a separate defect. |
| L4 | closed | Gone and LeaderGone keep the guard (`leader_lost` is the only path that lowers the contact today, `core.h:643`; every other assignment raises it: `:609`, `:764`, `:848`, `:871`, `:1378`); leaving leadership stamps it; rpc identity is `(start, token)`. Quiesce is invalid with `lease_drift` (item 1, the quest's Contracts), and a quiesce wake only raises the contact. |
| L5 | open, the owner's | The design now states the semantics exactly ("Guarantee", "Limits" 1) and says the Outcome, A2 and USAGE:203 still promise linearizable voter answers. Accepting it narrows a promise, so it is the owner's call, not a blocking design finding; the quest cannot land until the lead restates A2. |
| L6 | closed | An entry drops only when another dominates it; the model's L6 row compares every lookup with a keep-all reference (both directions). |

## Evidence I relied on

The contributor's model jobs at this commit, `lease_model.py` (sha `f40bc6e802cb6d731df4f499`),
400,000 trials (event-sampled rows 4,000; L2 and L4-Gone exhaustive), read whole:

| Section | Job | Old rule (must violate) | Fixed rule (must hold) |
| --- | --- | --- | --- |
| timing | 261207-100434-1fe3f2 | four mutants caught (anchor at arrival 249,964; no start guard 119,710; stale-Tick leader 267,365; stale-Tick voter 259,307) | design 0 violations, min margin 2.241 ms, max real staleness 986.9 ms; k-kept and d-dropped 0 (reported) |
| L1 | 261207-100436-7602ce | 42,874; lone lazy voter 601,877 | 0; lone lazy voter 0 |
| L2 | 261207-100438-1e6392 | 14 | 0 |
| L3 | 261207-100440-b9aef6 | Void absorbing 272,939; naive exit 131,000; no wait 26,972 | 0 |
| L4 | 261207-100442-ad74e3 | Gone clears the guard 76; token alone 195,603 | 0; 0 |
| L6 | 261207-100444-f28e2e | 1,479,258 | 0 |

All exit 0 (PASS).

I re-read every row against the design's rule. L1 (multi-voter), L2, L4-Gone and L6 test the
stated rule against an independent oracle. Three fixed rows decide by construction and test no
rule: the lone lazy voter (`lease_model.py:235`, `held = True`), L3 fixed (`:318`, `return 0`) and
L4 reopen fixed (`:365-366`, `return 0`). The L3 rows also carry no clocks, so they cannot see R3.
The consensus simulation (A2 of consensus-read-lease) is the test; ruling 28 says so.

## What I checked myself

Scripts under `.scratch/detent/review-voter-read-freshness-design-lease-r2/`:

- `transfer_wait.py`, job 261207-102832-f2b8f5: the TimeoutNow wait with per-node clocks within ±1%,
  the follower's `U_F = a + remaining - d`, a zero-delay TimeoutNow and transferred election.
  Oracle: no follower lease held at or after the later-term election.

  | Rule for the TimeoutNow (leader's clock) | Violations (400,000 + tight case) | Min margin |
  | --- | --- | --- |
  | wait-UL: its clock reaches the last granted `U_L` | 1,797 | -16.855 ms |
  | wait-lF: `l_F` after the transfer starts | 8 | -18.007 ms |
  | k+wait-UL: wait-UL with the follower's `k` restored | 0 | 3.143 ms |
  | wait-E-d: its clock reaches `s_q + E - d` of the last grant | 0 | 3.107 ms |

- `stepdown_liveness.py`, job 261207-103306-cd6598: after a leader leaves leadership (L3's step-down,
  CheckQuorum, D4), the guard of each voter with clocks within ±1%, election delays in
  [E, E_max], a pre-vote winning only with an unguarded quorum.

  | Voters | Longest with no unguarded quorum | Longest to a winning pre-vote |
  | --- | --- | --- |
  | 2 | 1,010.1 ms | 2,020.2 ms |
  | 3 | 1,010.1 ms | 2,004.6 ms |
  | 5 | 1,009.5 ms | 1,907.4 ms |

  Within `election_max + election_min` (3,000 ms) in every trial: no stall.

- Consensus, by reading: `defers_noop` is the lone voter only (`core.h:776`); a lone voter is
  elected with commit below last and not deferred in consensus's own test
  (`test/lazy_noop_test.cc:223-243`, `crash_commit_below_last`: commit 0, last 2, NoOp at 3);
  `TransferLeadership` checks only role and target, not `reads_at_commit()` (`core.h:1077-1085`),
  and a witness leader hands off at its first Tick (`core.h:1579-1581`); a TimeoutNow needs the
  target matched (`core.h:1110-1116`), not its commit; heartbeats go only to peers with no flight
  in the air (`core.h:1609`), so a follower answers at most `Flow::pipeline` + 1 appends per round
  trip (`types.h:127`, default 1, D15 raises it to 4).
- Detent: `Node::start` follows a Tick at 0 from `origin` (`service_runtime.cc:1061-1080`), so the
  start guard runs from a reading after the previous process's last contact: sound. The owner pass
  (`service_runtime.cc:1159-1171`) reads the Tick, admits frames, then services at the Tick: with
  frames at `Receive::at` and the Tick at `max(now, tick.now)`, the Tick's drive runs at the newest
  frame's time, so no heartbeat, CheckQuorum or election is lost (N3 closed).

### Risk 1, the rows against the rules

Covered above. One more on the oracle: the timing section's oracle ("no lease held at or after
the earliest real time the voter may vote") is the design's Guarantee 1, and its staleness
column is Guarantee 2; the transfer path is outside it, which is how R3 got past both rounds.

### Risk 2, interactions

- L3's step-down and the guard after leaving leadership: no stall. With no leader nothing
  refreshes a guard, so every guard opens within `election_min` of real time 0 plus drift; see the
  probe table.
- L4's `(start, token)` across reopen: a reopened leader's records start empty and its answers
  name the new start, so an old incarnation's late answer matches nothing; the follower ring keys
  answers by the full rpc. A reopened leader with `reads_at_commit()` already true enters the
  leader table at no named event (N-e).
- L1 with a lazy leader: only a lone voter defers its NoOp (`core.h:776`), and then commit equals
  last, so `C_q` is the whole log: sound. The design extends the exception to a lone voter whose
  NoOp is not deferred: R1.
- L2 under membership changes: single-step only (no joint configurations in consensus);
  learner promotion is one voter added: sound, with N-d.

### Risk 3, the guard with Gone and LeaderGone kept

No path refuses votes indefinitely: the contact rises only on a current leader's frame, `Start`,
leaving leadership and a quiesce wake, so without a leader every guard opens `election_min` after
the newest of those. Gone's hearers keep their guard but their election timer runs from the Gone
(`core.h:636-643`), at least `election_min` later, so failover after a fence is not slower. Quiesce
is barred by item 1 and the quest's Contracts (a validation, like `Flow`'s, `core.h:129`); that
is enough because a wake only raises the contact.

### Risk 4, N3

Closed (above). A frame's `Receive::at` is read after the frame is decoded, so a later step only
lengthens a guard and makes a leader's `now` at a granting step no earlier than the answer it
echoes, which is all Safety 4 uses.

### Risk 5, semantics as stated

Exact, with two nits (N-f): "stops answering at most `l` after its last anchor" names no defined
`l`; "within `l_F` (976 ms) of its last answer" is the member's clock (up to 986 ms real).
Follower answers bounded-stale by 988 ms of real time; leader answers linearizable (Guarantee 1,
`C_q` at least the term's first index, writes acknowledged after apply); version 1 sessions,
`/v2/read` and result lookups on ReadIndex and linearizable; no ordering across the two routes at
a follower. The acceptability is the owner's (L5).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| L1 | yes | defect | Not closed: see R1 and R2. | | R1 and R2. |
| L2 | no | - | Closed. | model L2 job | |
| L3 | no | - | Closed (the exit); R3 is the wait. | model L3 job; `stepdown_liveness.py` | |
| L4 | no | - | Closed. | model L4 job; `core.h` contact assignments | |
| L5 | no | gap | Open, the owner's: bounded-stale follower answers against the Outcome, A2 and USAGE:203. The design states it exactly. | design "Guarantee", "Limits" 1 | Owner: accept (restate A2, USAGE:203) or keep linearizable follower answers (a round per read, failing D187(2)). |
| L6 | no | - | Closed. | model L6 job | |
| R1 | yes | defect | The lone-voter exception reopens L1. "Leader": "A lone voter counts its own `now` from its election, NoOp deferred or not, so it always holds a lease" (design line 66; the journal's consensus change 2 and the quest file carry it). A lone voter whose NoOp is not deferred has commit below last (consensus's own `crash_commit_below_last`: commit 0, last 2), so its `C_q` sits below the term's first index, against the same paragraph's "`C_q` is at least the term's first index". An entry in (commit, last] can be acknowledged: a group shrinking to {A} commits with A's answer alone, the old leader acknowledges, and A, handed leadership by a TimeoutNow sent once it matched (`core.h:1110-1116`) before it learned the commit, answers Open below that write. | `lease_model.py:235` tests "always held", not `C_q`; `lazy_noop_test.cc:223-243` | A lone voter is leased once `reads_at_commit()` holds: at once with its NoOp deferred (commit equals last), else once its NoOp commits (one local fsync). Test (consensus-read-lease): a lone voter elected with commit below last answers `lease_until` 0 until its NoOp commits (mutant: leased from its election). |
| R2 | yes | defect | The Void row reopens L1. Unconfirmed goes to Void on a transfer's start, which consensus allows before `reads_at_commit()` (`TransferLeadership` checks role and target only, `core.h:1077-1085`; a witness leader hands off at its first Tick, `:1579-1581`). Void "records" every append sent, and "Transfer aborts, no TimeoutNow left" goes to "Lapsed, recomputed", whose `s_q` then counts appends sent before the term's entry committed; Void's "`reads_at_commit()` becomes true" cell says "(done)". | design lines 95, 98 (leader table, Unconfirmed and Void rows) | Void records only while `reads_at_commit()` holds (as "Leader" says), and an abort before any TimeoutNow returns to Unconfirmed when `reads_at_commit()` is false, else Lapsed; Void's `reads_at_commit()` column names that. Test: a new leader asked to transfer before its NoOp commits, target cut off, abort: no lease until an append sent after `reads_at_commit()` is answered (mutant: Void records every append). |
| R3 | yes | defect | "TimeoutNow waits for the last granted `U_F`" ("at most `l_F`", design lines 52, 97, Cases) is unsafe once `k` is dropped (round 1's N2, which was wrong: `k` is what made it safe). The leader sees only its clock; a follower's lease may last until `t(s_q) + l_L / (1 - rho)` = 988 ms real (Safety 4), while the leader's clock reaches the last `U_L` as early as `l_L / (1 + rho)` = 968 ms, and the transferred vote bypasses every guard. | job 261207-102832-f2b8f5: wait-UL 1,797 and wait-lF 8 violations (margins -16.9 and -18.0 ms); k+wait-UL and wait-E-d hold | Either (a) TimeoutNow leaves once the leader's clock passes `s_q + E - d` of its last grant (recommended: about 20 ms more on a rare transfer), or (b) restore `k` on the follower (`l_F` 957 ms on every grant). State it on the leader's clock in item 7, the table and Cases. Test: the simulation with the leader's clock +1%, the follower's -1%, zero-delay TimeoutNow and votes (mutant: TimeoutNow at the last granted `U_L`). |
| N-a | no | gap | Three fixed model rows decide by construction (`lease_model.py:235`, `:318`, `:365-366`) and the L3 rows have no clocks. | | Say in the journal that those rows check nothing; the consensus simulation carries them. |
| N-b | no | nit | A grant rides every append, so under writes the live entries number about `l_F` times the append rate, not `l_F` / heartbeat = 10 (Follower, Cost). Undominated entries form a staircase (index and `U_F` both rising). | design Follower, Cost | Keep entries sorted by index and look up by binary search; restate the count and the cost. |
| N-c | no | nit | The ring of 16 answers must hold every answer sent within one round trip: at most `Flow::pipeline` + 1 (`core.h:1609`, `types.h:127`). | | State ring >= pipeline + 2, or reject a larger pipeline with `lease_drift`. |
| N-d | no | nit | The guard is "at a voter", but the contact must be stamped at every member (learners included): a promoted learner's earlier answers count in `s_q`. True today (`core.h:1378`). | vote-guard table | Say so. |
| N-e | no | nit | Missing events: entering Leading (an election win) in the vote-guard table; entering leadership by reopen with `reads_at_commit()` already true in the leader table. | tables | Add them. |
| N-f | no | nit | "at most `l` after its last anchor": `l` undefined; "within `l_F` (976 ms)" is the member's clock, up to 986 ms real. | "Guarantee"; "D1, D9 and discovery" | Name `l_F` and give the real-time figure. |

Each blocking fix's test is named in its row (R1, R2, R3 in consensus-read-lease's lifecycle and
simulation tests; R3's mutant replaces "TimeoutNow before the granted leases end" in A2's list).

## Not run

- No consensus simulation: R1 and R2 are shown from the design text and consensus's source and
  tests, not by a run of the lease (none exists). R1's acknowledged-write scenario (a group shrunk
  to one voter) is argued from `core.h`; its reachable state (commit below last, not deferred) is
  consensus's passing `crash_commit_below_last`.
- No FreeBSD clock check; no measurement of the lease's cost (A3 is the implementation round's).
- Job 261207-094339-6e912c (round 1's model at 444fc1a0) was still queued when this was written; the timing section at this commit (261207-100434-1fe3f2) reruns it with `k` dropped and supersedes it.
- Session titling: I ran as a subagent of the lead, not a session of my own.

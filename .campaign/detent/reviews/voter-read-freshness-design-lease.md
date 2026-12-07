# voter-read-freshness review: design (Lease delta)

Commit: 444fc1a0e45e0b4187d0b26e0fdc37d3164f77f7
Verdict: CHANGES
Date: 2026-12-07

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Scope: the "Lease" section of docs/design/voter-read-freshness.md (`git diff f48075c7 444fc1a0`),
the journal's proposed consensus-read-lease, D189, D187(2), D144, D185. Consensus read at main
`consensus:0951180` (main has moved past the design's `consensus:00207afb`; every line cited
below is at 0951180, snapshots under the scratch directory).

The shape is right: the lease removes the round, lives where the facts it rests on live
(consensus), anchors each lease on one member's clock only, and keeps today's refusals. The
inequality holds (model below). What blocks is five rules the safety argument or the lifecycle
needs that the text states wrongly or not at all, and one requirement conflict the lead must
record.

## Evidence I relied on

None for the lease: no job at this commit tests it (it is a design). The quest's earlier jobs
(A2, A3, A5) ran the round, which the lease removes.

## What I checked myself

- `lease_model.py` (scripts under `.scratch/detent/review-voter-read-freshness-design-lease/`;
  job 261207-094339-6e912c, 400,000 trials per variant): a timing model of one leader, the
  voter whose answer sets `s_q` and a leased follower, each clock at a constant rate within
  ±1% and an arbitrary offset, floored Core times, the check's reading ceiled, adversarial
  delays, stale Ticks, owner stops up to 3 s, grants queued behind a stop, and restarts. Oracle:
  no lease held at or after the earliest real time the voter may grant a vote. Smoke run (20,000
  trials, same seeds), job result in "Not run" if it differs:

  | Variant | Violations | Min margin | Max real staleness |
  | --- | --- | --- | --- |
  | design | 0 | 2.24 ms (leader, tight case) | 986.9 ms |
  | k dropped (U_F = a + remaining - d) | 0 | 2.24 ms (follower 47 ms) | 986.9 ms |
  | d dropped | 0 | 0.22 ms | 988.9 ms |
  | anchor at the grant's arrival | 12,326 | -3,377 ms | 4,569 ms |
  | leader steps an answer at a stale Tick | 13,198 | -2,916 ms | 3,933 ms |
  | voter steps a frame at a stale Tick | 13,092 | -2,998 ms | 986.9 ms |
  | no start guard | 5,921 | -968 ms | 986.9 ms |

- Consensus main, by reading: the three holes the design names are real (risk 2 below); the
  Driver's `Gone`, `leader_gone` and `reopen` paths; CheckQuorum, D4 self-removal, transfer abort,
  `reads_at_commit`, `handle(Tick)`.
- Detent: the owner pass order (`service_runtime.cc:1159-1171`), `select_answer`'s `Ahead`
  (`session_frames.cc:34-38`), USAGE:203, the quest's Outcome and A2.
- macOS `clock_gettime(3)` on this host: `CLOCK_MONOTONIC` "will continue to increment while
  the system is asleep"; `CLOCK_MONOTONIC_RAW` likewise and "unaffected by frequency or time
  adjustments"; `CLOCK_UPTIME_RAW` stops in sleep.

### Risk 1, safety

The inequality and both anchors are sound with no cross-host comparison: the model's tight case
(leader clock slow, voter fast, zero delays) keeps 2.24 ms, and every adversarial delay, stop
and queued grant only moves an anchor earlier. Restart, stall and queued grants are covered by
items 4 and 5 and the answer anchor; pre-vote and untransferred votes by the guard; a removed
member's lease runs out; quiesce is barred. Not covered: the D4 membership rule (L2), an aborted
transfer (L3), and guard-clearing paths outside quiesce (L4).

### Risk 2, consensus holes

All three are real at `consensus:0951180`:

1. `leader_contact_ = now_` at the step (`core.h:1377-1378`), and Detent reads the Tick, then
   `peers->admit()` steps frames before `node.service({tick})` (`service_runtime.cc:1159-1171`),
   so frames that arrived during an owner stop are stamped with the previous pass's Tick.
2. A `Start` with no reopen leaves `leader_ = 0` (`core.h:760-768`), so `heard_from_leader()` is
   false (`core.h:1278-1279`) and the voter grants pre-votes and votes at once.
3. `VoteRequest{transfer}` skips the guard (`core.h:1231`).

The fixes suffice for the paths they name. Receive::at must also be the leader's step time for
an answer (the model's stale-tick-leader row: an inflated `remaining` outlives the bound by up
to the stop), which item 4 covers as written. Others: L4 and N3. Clocks: Linux `steady_clock`
(`CLOCK_MONOTONIC`) stops in suspend, so `CLOCK_BOOTTIME` is right; macOS N7.

### Risk 3, semantics (for the owner)

- At a follower: an answer reflects every write acknowledged more than about 1 s (at most
  (E - d)/(1 + rho) = 988 ms real) before it, and possibly later ones. Not linearizable; no
  read-your-writes across members: a write acknowledged at the leader can be missing from a
  follower's Open for up to that long.
- Per member, and so per session (a session lives at one member), answers never go backwards:
  applied only grows. Across a rotation, the new member may be up to 988 ms behind: an agent's
  store position above it gets `Ahead` (no frames, no regression) until it catches up; a relay
  refuses an older answer (D1).
- At the leader: from its applied state. With Guarantee 1 (no other leader while it holds) and
  L1's fix, that includes every write it acknowledged, so leader answers are in effect
  linearizable; the design understates this as bounded staleness (N1).
- D144's intent holds: a cut-off member stops answering within `l_F` (957 ms) of its last
  answer to its leader, better than D101's 2 s, and refuses with the errors clients rotate on.
  Its letter ("confirmed current", USAGE:203 "only once its leader confirms it current") does
  not (L5).
- The split is clean: version 1 sessions, `/v2/read` and result lookups keep `node.read` at the
  leader and stay linearizable. A client that mixes them can see a v2 Open older than an earlier
  `/v2/read`; no cross-route monotonicity.

### Risk 4, lifecycle

Every listed transition has an answer; a lapsed lease refuses with today's errors. Defects: the
Unconfirmed exit (L1), an absorbing Void (L3), the follower's inverted drop rule (L6); gaps: a
membership change is not an event in the leader table (N6).

### Risk 5, cost

Yes on paper: no message, round, probe or owner wake per read at either role; per request one
lookup over about 10 entries and one clock read; per append 3 integers. Main's follower path
spends 751 us per Open against D187(2)'s 879 us, and the lease adds no per-read work to it, so
A3's relative gates are reachable. The parked-Next deadline is one value per member (N8).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| L1 | yes | defect | The leader's lease starts from an `s_q` that may predate its own-term commit. "Leader": "Once an entry of the leader's term is committed, its lease is `U_L = s_q + l_L` over state at `A >= C_q`", `C_q` the commit recorded with `s_q`; the Unconfirmed row goes "Held once `s_q + l_L > now`". A new leader's commit at an `s_q` sent before its NoOp commits can sit below entries the old leader committed and acknowledged, so the leader (its old applied passes `A >= C_q`) and every follower (`index = C_q`) answer missing a write acknowledged arbitrarily long before: Guarantee 2 fails with no bound. The Cases row ("a quorum answers an append sent after it") has the right rule; the Leader section and the table do not. Also the lone voter with its NoOp deferred commits no own-term entry until a write, so "a lone voter always holds a lease" is false under the stated rule. | design lines 59, 84, 110; `core.h` `reads_at_commit`, `defers_noop` | Count only appends sent while `reads_at_commit()` holds (so `C_q` is at least the term's first index, or the lazy leader's whole log), in "Leader" and the Unconfirmed row. Test (consensus-read-lease): a new leader whose commit trails an entry the old leader acknowledged grants nothing and answers `lease_until` 0 below it (mutant: anchor from an append sent before the commit); Detent: a lone voter answers Open before any write. |
| L2 | yes | defect | `s_q` counts "the leader's own `now`" whether or not the leader is a voter of the membership in force. Consensus counts the leader only while it is one (D4: `advance_commit` `core.h:1726-1731`, CheckQuorum `core.h:1571-1572`). With M1 = {L, A, B, C} and L removing itself (M2 = {A, B, C}, q = 2), counting L makes A's answer alone a quorum; B and C, unguarded, form an M2 quorum and elect while A's lease holds, and A's `C_q` is confirmed by no M2 quorum, so Guarantee 2 fails too. | design line 59; `core.h:1582-1601` | "the leader's own `now` while it is a voter of the membership in force", as `advance_commit`. Test: a leader removing itself to an odd membership, simulation oracle, mutant: leader always counted. |
| L3 | yes | defect | Void is absorbing. A transfer aborts after `election_max` and the leader keeps leading (`core.h:1575`); Void lasts "to the end of its term" and grants 0, so every member refuses every v2 Open, Next and layouts until the leader changes, which nothing then causes. Detent starts no transfer, but consensus-read-lease is generic (its A1 is these tables) and a witness hand-off or a self-removal starts one. The term-end rule exists because a TimeoutNow can arrive late (resent each heartbeat, `core.h:1577`). | design lines 47, 87, 115 | Give Void an exit. One: TimeoutNow names the leader's newest append rpc and the target ignores it once it has stepped a newer append; Void ends when the transfer has ended and the target answered an append sent after the last TimeoutNow. Another: a leader whose transfer aborts after its TimeoutNow left steps down. Test: target cut off after the TimeoutNow leaves, transfer aborts, reads resume within `l_L` plus a heartbeat; a late TimeoutNow is ignored (mutant: no exit). |
| L4 | yes | gap | Guard-clearing paths outside quiesce. Item 1 bars quiesce because `LeaderGone` clears the guard, but `Gone` goes out on every fence (`Driver::report_fence`, `driver.h:720-734`, not quiesce-gated) and runs `leader_lost`, `leader_contact_ = 0` (`core.h:643`, `:1225-1227`) at each follower that hears it, while followers that have not keep the fenced leader's leases: a quorum of Gone-hearers and cut-off voters elects inside them. `Driver::leader_gone` (`driver.h:276-283`) does the same. `reopen` resumes a leader in its closed term with its token counter restarted (`core.h:347`, `:692`, `:763`), so rpc identity, which the echo and `s` rest on, repeats within one (term, leader). Detent (Worker, no reopen, no Gone) reaches none of these. | `driver.h`, `core.h` at `consensus:0951180` | With `lease_drift` set: `Gone` and `LeaderGone` empty the follower's lease but leave its guard to run out; a reopened leader's rpcs carry its start nonce (as forwarded reads do) or a reopen starts Unconfirmed with the ring cleared at every follower; or state `lease_drift` invalid with each. Test: simulation case, a fenced leader's Gone reaches part of the quorum, oracle (mutant: Gone clears the guard). |
| L5 | yes | gap | Requirement conflict. The quest's Outcome ("however briefly") and A2 ("never answers history or layouts with state the quorum has moved past") and USAGE:203 promise linearizable voter answers; the lease gives follower answers up to about 1 s stale ("Limits" 1). D189 chose leases but does not record that follower answers are no longer linearizable, and A2 cannot pass as written. | quest file; USAGE:203; design line 137 | A Decisions row from the owner accepting risk 3's semantics, and A2 restated by the lead (for example: a cut-off voter refuses within `l_F` of its last answer to its leader and never answers state older than about 1 s); USAGE:203 rewritten in the implementation round. |
| L6 | yes | defect | The follower's drop rule is inverted: "entries with lower index and lower `U_F` dropped" removes, on each new grant, the older entry a follower whose apply trails the new `C_q` can still use. One entry stays live, not "about 10", and a follower under writes refuses until it applies the newest grant's index, the round's M1 the design says it avoids. | design lines 65, 95 | Drop an entry only when another has an index at or below its own and a `U_F` at or above its own (it dominates). Test: a follower with apply held one heartbeat behind under writes answers Open (mutant: the stated rule). |
| N1 | no | gap | Guarantee 2, the client-visible bound, needs only the leader's quorum-answered anchor (ReadIndex's argument at `s_q`) and the clock-rate bound: the model keeps real staleness at 986.9 ms with the start guard or the voter's input clock removed, while those break Guarantee 1. Guarantee 1 (items 5 and 6, L3, L4) buys "no other leader while a lease holds", which the design spends on nothing a client sees. | model rows "no start guard", "voter steps a frame at a stale Tick" | Owner's call: (a) keep Guarantee 1 per D189 and state what it buys, linearizable leader answers (with L1); (b) drop it, shrinking consensus to the grant, the ring and Receive::at at the leader, and the lease length becomes a staleness knob free of election timing; (c) keep as is. Recommend (a). |
| N2 | no | gap | `k` on the follower is not needed for safety: `l_L` already carries the drift, and `U_F = a + remaining - d` ends by `t(s_q) + l_L / (1 - rho)`, the voter's earliest vote. `k` only makes a follower's lease end before its leader's, which nothing needs; so the owed mutant "`k` dropped" survives the stated oracle. | model row "k dropped": 0 violations | Drop `k` (`l_F` about 976 ms) or name what it protects and test that; either way remove it from the oracle's mutant list. |
| N3 | no | gap | Receive::at against Detent's pass order: the Tick is read before `peers->admit()` (`service_runtime.cc:1159-1165`), and `handle(Tick)` returns when `tick.now < now_` (`core.h:778`). A frame stepped at a later `at` makes that pass's Tick a no-op: no heartbeat, CheckQuorum or election while frames keep arriving. | `core.h:778`; `service_runtime.cc:1159-1171` | State that the Core drives a Tick at `max(now, tick)`, or that Detent reads the Tick after `admit()`. Test: with every pass's frames stamped after its Tick, the leader still heartbeats. |
| N4 | no | nit | The staleness bound is real time: (E - d)/(1 + rho) = 988 ms from the step that recorded `s_q`, at both roles (model max 986.9 ms), not `l_F` = 957 ms at a follower; "the writes committed in the last `l`" mixes clock units with real time. | design lines 32-34 | State "about 1 s (988 ms) of real time". |
| N5 | no | nit | Guarantee 1's "all by the current leader" and "Leader" `C_q` speak of entries committed; a client sees acknowledged writes. | design lines 31-34 | Phrase the guarantee in acknowledged writes. |
| N6 | no | nit | "`U_L` never decreases (each voter keeps its newest `s`)": a membership change can lower the recomputed `s_q`. Keeping the maximum is safe (the old `s_q` precedes the new configuration's append, whose commit guards a quorum of it), but the table has no membership-change event. | design line 86 | Add the event: recompute over the membership in force, keep the maximum, with that reason. |
| N7 | no | nit | macOS: `CLOCK_MONOTONIC` counts sleep, but its page does not say it is immune to `settimeofday`; `CLOCK_MONOTONIC_RAW` (mach_continuous_time) counts sleep and is unaffected by adjustments, its crystal rate well inside 1%. | `clock_gettime(3)` on this host | Use `CLOCK_MONOTONIC_RAW` on macOS, or confirm `CLOCK_MONOTONIC` never steps. |
| N8 | no | nit | "The sleep ends by the earliest parked Next's lease end": every parked Next at a member answers at `lease_until(applied)`, one member-wide value. | design line 101 | One deadline per member, not a scan of parked Nexts (10,000 at scale). |
| N9 | no | nit | Round sections still read as current: "Interaction with D1 and D9" ("a confirmed answer is never older than the mirror"), the old "Cost", "Discovery bound" and "Limits" are not in the status line's superseded list. "What is removed" names the v2 path through `read_failure`, which version 1 keeps. | design lines 1, 122, 198-236 | Add them to the status line or update them; say `read_failure` stays for version 1. |
| N10 | no | nit | A leader in Unconfirmed refuses sessions `source_not_leader`, rotating agents off the leader for 100-200 ms after each election; today's `NotReady` maps to `outcome_unknown`. Harmless. | design line 102; old "Refusals" | State it, or keep `outcome_unknown` at an unconfirmed leader. |

Each blocking fix's test: L1, L2, L3, L4 and L6 as named in their rows (L1, L2, L3, L4 in
consensus-read-lease's simulation and lifecycle tests, L1's lone voter and L6 in Detent's); L5
needs a Decisions row, not a test.

## Not run

- The model covers one quorum anchor and one follower with constant clock rates; it does not
  run Raft (elections, membership, transfers). L1 to L4 and L6 are shown from the text and the
  consensus source, not by a run; their tests are the consensus simulation the design owes.
- Job 261207-094339-6e912c (400,000 trials per variant) was queued when this file was written;
  the table above is the 20,000-trial smoke run of the same script and seeds.
- No FreeBSD clock check. No check that Detent acknowledges every write only after the leader
  applies it, which risk 3's leader statement assumes (completions come out of the apply path,
  `node.cc:510-530`).
- No measurement of the lease's cost; A3 is the implementation round's.

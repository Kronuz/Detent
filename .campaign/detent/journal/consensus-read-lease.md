# consensus-read-lease: journal

State: waiting on jobs 261208-005053-1e5712 261208-005055-3b4ce7 261208-005057-b37721 261208-005106-14fb06 261208-005108-bfc8b7 261208-005111-51a486 261208-005114-7dea5e 261208-005116-29c37b 261208-005122-9b560b 261208-005123-6c85f4 261208-005126-dfc062 261208-005140-51291c
Quest: .campaign/detent/quests/consensus-read-lease.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Correctness round 1, second pass at consensus:3b0552b (the lead: suite 261208-000355-1cb72b at
44faa14 failed 202/203, consensus_read_lease's lone and at-zero). Fresh contributor (subagent).
- lone: C1's guard applied at term 0, so a fresh lone voter's Start stamped its guard and it never
  led ("a fresh lone voter leads" FAIL). Fix: the quorum-1 deferral needs `hard_.term` > 0: a
  voter at term 0 answered no leader, so no lease rests on it. lone's second subcase is a
  restarted lone voter (recovered term 1), so under C1 it leads only at Start + E: it now ticks 60
  and 1049 (new check: still a term-1 follower), then campaigns at 1050; the same checks follow,
  the lease end shifted from 60 + l_L to 1050 + l_L (ruling 20). lone-restart unchanged.
- at-zero: the expectation was right, the scenario wrong; the C3 code is right. Value: at 44faa14
  both runs answer 0 heartbeats and next deadline 1750 (probe e5ffb9, the review's scenario). A
  Tick at 1650 is admitted (now_ <= 1500), so the heartbeat is due and heartbeat_deadline_ moves
  to 1750; 0 sends means each peer still has a flight inside its rpc timeout (core.h drive:
  `peer.flights.empty() && heartbeat`). The case cleared the wire at 1500, dropping the answers
  to the last appends; at 618109c frames' Receive::at moved node 1's clock, which happened to
  leave no flight open at 1500. main sends no heartbeat over an open flight either. Fix (test):
  deliver every frame in flight before the PreVote, so the heartbeat it checks is due; the check
  is unchanged (2 heartbeats, 1750, stamped or not). The failure lines now print both runs.
- Untracked test/transport/__pycache__/mutant_commit.cpython-315.pyc, committed by mistake at
  44faa14 (mutants now generated with PYTHONDONTWRITEBYTECODE=1).
- Jobs at 44faa14 read whole: A3 2847c0 failed only lone (4 lines) and at-zero (1 line), every
  other case ok, lone-restart ok. A2 simulation 52f6f8 passed: 0 failures (leases 100 seeds,
  1,117,285 leased node-steps). Probes c83170 (C1) ok and acfbd8 (C2) ok: plain and batched
  pre-votes at 550 refused. Probe e5ffb9 (C3) failed only its first check (the unstamped run
  heartbeats: 0), as above; its C3 check (stamped equals unstamped) held. Mutants a79350
  (deadline-after-frame) killed by abort's "a deadline a frame's time passed is due at once:
  4220"; b0c317 (undominated-dropped) killed by staircase's "and the later-ending entry above it
  stays". 00c2be, 67ed94, ce31bd, c79f26 had not finished at 3b0552b; all are superseded below.
  Cancelling the superseded 44faa14 jobs was refused by the permission classifier: the lead's.

Round 1, first pass at consensus:44faa14:
Correctness round 1 of 2 (review CHANGES at consensus:618109c, C1-C5; msg from the lead) at
consensus:44faa14. Fresh contributor session (subagent of the lead, not its own titled session).
- C1 (core.h drive): with a lease a quorum-1 campaign waits while `heard_from_leader()`: its
  election is due at `leader_contact_ + election_min` (X5 at Start included). Case
  `read_lease_test lone-restart` (the probe's scenario; checks the first later election follows
  1's lease end, 2 then leads and writes); mutant lone-unguarded. Class (campaigns that skip the
  guard): quorum-1 drive (fixed), pre-vote self-grant (its own timer >= election_min from contact),
  TimeoutNow (R3). One fix covers the class.
- C2 (worker.h): `hold()` keeps `held_at_`, the newest `Receive::at` of the held appends;
  `submit_held()` steps the merged Receive at it. `worker_test --lease-held` (also in the default
  run): unbatched and batched pre-votes stamped 550 are refused. Mutant held-unstamped. Class
  (Receive built without `at`): peers.h stamps; snapshot_channel's SnapshotResponse is leader-side
  (no guard or anchor reads its receipt); host_transport is the Driver's, which refuses leases (D1).
- C3 (core.h Receive), the review's option (a): `now_ = max(now_, at)` only with a lease; without
  one only Ticks move the clock, as main. Case `at-zero` (heartbeats 2 and next deadline 1750,
  stamped or not); mutant stamped-without-lease. Class (lease_drift 0 differs from main): the Tick
  rule and next_deadline's filter already key on `held_`; with Receive::at ignored nothing else
  reads it.
- C4 (gap): staircase adds grant (2, 1147) below (4, 1198): checks 2, 3 answer 1147 and 4, 9 still
  1198. At the mutant the later entry is erased (lease_until(4) 1147).
- C5 (gap): abort adds a heartbeat-900 cluster: after a heartbeat at `beat`, TransferLeadership
  waits to `wait` (< beat + 500); a PreVoteRequest stamped `wait + 10` and no Tick leaves
  `next_deadline() == wait`; the Tick then sends the TimeoutNow. At the mutant it answers the
  flights' timeout (beat + 500).
- Docs: read-lease.md Clock (Receive::at only with a lease; Worker held appends), vote guard (lone
  voter's ballot); CHANGELOG line.

Done: design fix round 1 (design review CHANGES at consensus:618109c) at consensus:fb48238, accepted.
- D1 (consensus:74e9ef5): `Driver::open` throws `invalid_argument` for `lease_drift` (its
  Scheduler clock, steady_clock, stops in suspend); `Driver::lease_until` and the Driver's
  `Receive::at` stamping removed; read-lease.md Clock says so. Test `driver_test lease_refused`
  (refusal, no row left, the id opens without leases); mutant driver-serves-leases.
- D2 (consensus:74e9ef5): FreeBSD row names `CLOCK_MONOTONIC`, and why not `CLOCK_UPTIME` nor
  `CLOCK_BOOTTIME` (= `CLOCK_UPTIME` on 13.x). macOS row says not `CLOCK_UPTIME_RAW`.
- N1, N2, N3 doc lines (consensus:74e9ef5): follower ring/entries clear lazily per (term,
  leader), lookups 0 while the leader is dropped; the host ticks before Start; the wire fields
  ride with `lease_drift` 0 too. N4 left to C3 (correctness review). N3's xapiand:cluster notice
  is the lead's (status warning).
- CI run 47965865740 at 618109c (read whole, .scratch/detent/consensus-read-lease/ci-47965865740.log):
  not a transport flake. freebsd's "ssh exited with code 8" is ctest's failure carried over ssh.
  Two real failures: (1) `consensus_read_lease` under ASan and TSan: heap-use-after-free in
  `guards` (read_lease_test.cc:578, a `find` pointer into a temporary step result), fixed at
  consensus:2665013; class: every `find` on a temporary `Actions` (only that one in the file);
  `find(Actions&&)` is deleted so none compiles again. (2) `consensus_driver_leave_past_commit` on
  every platform: caused by consensus:176bf81 (journal pin 518a209) riding this branch; the lead
  parked that pin on lead/journal-pin-518a209 for consensus-journal-pin. Reverted at
  consensus:fb48238 (pin back at a2f10bf, as main).
- Jobs at 618109c after the reboot: none had run (all queued); no void jobs to rerun. A3 and A2
  reran at fb48238 (old ones superseded). The four guards mutants regenerated on fb48238 (their
  case's test changed) and rerun; the other 15 mutants' code (core.h) and cases are unchanged.

## Next

1. Read every job at consensus:3b0552b whole as it finishes (grep FAIL): A3 261208-005053-1e5712,
   A2 simulation 261208-005055-3b4ce7, worker --lease-held 261208-005057-b37721, suite
   261208-005126-dfc062, D1 driver_test lease_refused 261208-005140-51291c, the five mutants and
   two probes below; CI on 3b0552b (pushed).
2. The lead: cancel the superseded 44faa14 jobs still queued (261208-000337-ce31bd,
   261208-000339-c79f26) and the iteration probe 261208-004630-b65733 (superseded by A3 and the
   worker job); my cancel was refused by the permission classifier.
3. The lead: `campaign accept consensus-read-lease correctness --confirm` with the C mapping below.

C mapping (each fix's confirming jobs at consensus:3b0552b; each probe failed at 618109c):
  - C1: probe2.sh 261208-005122-9b560b (failed at 618109c: 261207-183439-58a207; ok at 44faa14:
    261208-000345-c83170); cases lone-restart and lone (fresh voter leads at once, restarted one
    at Start + E) in A3 261208-005053-1e5712; mutant lone-unguarded (consensus:3d1d1bc)
    261208-005106-14fb06.
  - C2: probe.sh 261208-005123-6c85f4 (failed at 618109c: 261207-221050-505815; ok at 44faa14:
    261208-000347-acfbd8); worker_test --lease-held 261208-005057-b37721; mutant held-unstamped
    (consensus:dd83148) 261208-005108-bfc8b7.
  - C3: case at-zero in A3 261208-005053-1e5712 (the review's probe_at0_r2 scenario with the wire
    delivered, not cleared: ruling 21; probe e5ffb9 at 44faa14 is ill-posed, not rerun); mutant
    stamped-without-lease (consensus:ca0ab39) 261208-005111-51a486.
  - C4: mutant undominated-dropped (consensus:072dc8b, staircase) 261208-005114-7dea5e (killed at
    44faa14: 261208-000334-b0c317).
  - C5: mutant deadline-after-frame (consensus:59081a1, abort) 261208-005116-29c37b (killed at
    44faa14: 261208-000332-a79350).
  - Suite at 3b0552b: 261208-005126-dfc062.

## Blocked on

Nothing. msg-912 answered by the lead: CMakeLists.txt joined the file set; read_lease is in the
ctest foreach beside lazy_noop and test/read_lease.sh is deleted (consensus:1838440).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | D192 (PLAN.md): the leader, follower and vote-guard tables accepted at Detent:ca82c984 |
| A2 | simulation 200 x 10000 with 100 lease seeds and liveness 20: 261208-005055-3b4ce7 (passed at 44faa14: 261208-000328-52f6f8); worker_test --lease-held 261208-005057-b37721; driver_test lease_refused 261208-005140-51291c; mutants (fails-without) listed below |
| A3 | `consensus_read_lease_test all`: 261208-005053-1e5712 (failed at 44faa14: 261208-000327-2847c0, lone and at-zero) |
| A4 | consensus `docs/mechanisms/read-lease.md` (bound, anchors, clock per platform, 32 bytes per append and 8 per answer, no message added); `CHANGELOG.md` 2026-12-07 Added |

A2 mutants (test/read_lease_mutants.py), on consensus:618109c unless named:
  - anchor-at-arrival (consensus:3b7025a): 261207-174844-f18b21
  - duplicate-recorded (consensus:054aa6a): 261207-174849-bee1d5
  - keepalive-commit-zero (consensus:2276f0d): 261207-174853-949244
  - deadline-after-frame (consensus:59081a1, on 3b0552b): 261208-005116-29c37b (on 44faa14 killed: 261208-000332-a79350; at 3c090bf it survived: 261207-174858-ea4269, C5)
  - start-guard-dropped (consensus:84fa1de, on fb48238): 261207-221036-275165
  - frame-at-stale-tick (consensus:3a24c24, on fb48238): 261207-221040-e8e80f
  - earlier-tick-dropped (consensus:95b93b0, on fb48238): 261207-221044-2a312f
  - leaving-unguarded (consensus:431601b, on fb48238): 261207-221048-2eec9c
  - timeout-now-unguarded (consensus:c627dd1): 261207-174919-9a06c8
  - timeout-now-at-lease-end (consensus:86eea27): 261207-174923-8c59f1
  - trailing-counted (consensus:e13e759): 261207-174927-1f0611
  - leader-outside-counted (consensus:3ef68df): 261207-174930-467db7
  - abort-keeps-leading (consensus:467ad42): 261207-174933-87a709
  - gone-clears-guard (consensus:ff95856): 261207-174937-4c663c
  - token-alone (consensus:7c8c13d): 261207-174941-c6c753
  - undominated-dropped (consensus:072dc8b, on 3b0552b): 261208-005114-7dea5e (on 44faa14 killed: 261208-000334-b0c317; at 518a4ff it survived: 261207-174944-e1d116, C4)
  - lone-early (consensus:1b87203): 261207-174948-3a6a74
  - void-records-early (consensus:7860ac3): 261207-174951-e0f127
  - void-credits-early (consensus:913bf00): 261207-174955-d87b36
  - lone-unguarded (C1, consensus:3d1d1bc, on 3b0552b; lone-restart): 261208-005106-14fb06
  - held-unstamped (C2, consensus:dd83148, on 3b0552b; `worker_test --lease-held`): 261208-005108-bfc8b7
  - stamped-without-lease (C3, consensus:ca0ab39, on 3b0552b; at-zero): 261208-005111-51a486
  - driver-serves-leases (D1, consensus:e29eb5a, on fb48238; `driver_test lease_refused`): 261207-220909-1454f3; the plain test at 3b0552b: 261208-005140-51291c (at fb48238: 261207-220912-dca2d4)

Suite (campaign verify) at 3b0552b: 261208-005126-dfc062. At 44faa14: 261208-000355-1cb72b (failed 202/203: read_lease lone, at-zero). At fb48238: 261207-220851-1dfa08 (confirms D1, D2 for `campaign accept design`). At 618109c: 261207-175002-2541ba (superseded).

Other jobs: 261208-004630-b65733 (iteration probe at 3b0552b, superseded by A3 and the worker job). 261207-235551-2b502a (probe of the new cases at 44faa14, cancelled: superseded by the evidence). Cancelled as superseded at 618109c: 261207-174837-17695b, 261207-174840-36ddb0, guards mutants 261207-174902-8ad843, 261207-174907-275162, 261207-174911-77f107, 261207-174915-8e736d. 261207-150610-b6242d (cancelled: wrong codec target name); probes 261207-150624-b5f609 (failed: round 1), 261207-154743-54c591 (failed: keepalive, deadlines), 261207-165410-67691e.

## Result

<pending>

## Rulings I made

1. Anchors reuse the leader's flights (`Flight::recorded`) instead of separate records: an answer
   credits the flight it acknowledges, a keepalive included.
2. A leader without a start nonce records and grants nothing (rpc identity needs the nonce); the
   simulation's lease seeds pass a nonce to every Start.
3. A reopen as leader waits `E - d` from its Start before any TimeoutNow: the previous
   incarnation's grants are unknown.
4. A follower caps `remaining` at its own `l_L` (never past this member's bound) and needs
   `remaining > d`.
5. The ring records `a` at the answering step's Core time (`now_` after `max(now, at)`).
6. The earlier-Tick rule and the frame's `Receive::at` stamping in the Driver apply only with
   `lease_drift`, so `lease_drift` 0 keeps the Core and Driver exactly as they were.
7. `wire_version` stays 1: the formats are open until the first release (greenfield).
8. The follower's ring and entries are keyed by (term, leader) and cleared on either change.
9. FreeBSD's lease clock is `CLOCK_MONOTONIC` (counts suspend per `clock_gettime(2)`); not
   `CLOCK_UPTIME`, nor `CLOCK_BOOTTIME`, which is `CLOCK_UPTIME` on 13.x (D2, the lead's pick).
10. Construction rejects `lease_drift` >= 10^6, with quiesce, with pipeline > 14 (ring 16), or with
    `election_min` <= d.
11. A follower's ring records only an rpc's first answer: an answer to an rpc at or below the
    newest it answered of that start (a duplicate or reordered append) joins nothing, so `a`
    precedes every answer the leader may have counted (the design assumes it; duplicates break it).
12. With leases, next_deadline keeps a deadline until a drive passes it (`driven_`): a frame's time
    moves the clock without one. Without leases the filter stays the clock (`now_`), unchanged.
13. D1, the lead's option (a): the Driver refuses `lease_drift`; with it, `Driver::lease_until`
    and the Driver's `Receive::at` stamp are dead and removed, not kept for a later clock.
14. The journal pin commit consensus:176bf81 does not belong to this quest (consensus-journal-pin
    owns the move); reverted on this branch, CMakeLists.txt being in its file set.
15. The design-review nits N1-N3 are doc lines; N1 documents the lazy clear rather than clearing
    in `leader_lost` (no code change, safe per the review).
16. C1's fix sits in `drive()`'s quorum-1 path, not at X5: one place covers every lone-voter
    campaign; its election moves to `leader_contact_ + election_min`, so no Tick spins.
17. C3, the review's option (a): `Receive::at` moves the clock only with a lease.
18. C2's merged Receive steps at the newest `at` of its appends: each answer goes out after it,
    so every ring `a` still precedes the answer the leader counts.
19. The review's N1 (Start before any Tick) stays a doc line (the host ticks before Start); N3
    (follower acknowledgement clause) not taken this round: non-blocking.
20. A lone voter at term 0 campaigns at once with a lease: it answered no leader, so nothing rests
    on its guard (a fresh group leads, as the lone case's first subcase requires). Any prior term
    waits out the start guard (the lead's C1 rule), so lone's restarted subcase (recovered term 1)
    now campaigns at Start + E = 1050 and its lease end check reads 1050 + l_L for 60 + l_L: the
    same check moved with the scenario, plus a new one that it does not campaign at 1049.
21. at-zero (a case new this round) keeps its expectation; its scenario delivers the wire instead
    of clearing it: the cleared answers left a flight open, which holds back any heartbeat on main
    too.

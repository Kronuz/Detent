# consensus-read-lease: journal

State: ready for review
Quest: .campaign/detent/quests/consensus-read-lease.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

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

1. Read every job whole as it finishes (grep FAIL): A3 261207-220845-50dc77, A2
   261207-220846-061bba, suite 261207-220851-1dfa08, D1 261207-220912-dca2d4 and mutant
   261207-220909-1454f3, the 19 mutants; CI on fb48238. Fix any failure, then rerun at the head.
2. The suite job at 618109c (261207-175002-2541ba) was running and is superseded; my cancel was
   refused by the permission classifier: the lead cancels it.

## Blocked on

Nothing. msg-912 answered by the lead: CMakeLists.txt joined the file set; read_lease is in the
ctest foreach beside lazy_noop and test/read_lease.sh is deleted (consensus:1838440).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | D192 (PLAN.md): the leader, follower and vote-guard tables accepted at Detent:ca82c984 |
| A2 | simulation 200 x 10000 with 100 lease seeds and liveness 20: 261207-220846-061bba; mutants (fails-without) listed below |
| A3 | `consensus_read_lease_test all`: 261207-220845-50dc77 |
| A4 | consensus `docs/mechanisms/read-lease.md` (bound, anchors, clock per platform, 32 bytes per append and 8 per answer, no message added); `CHANGELOG.md` 2026-12-07 Added |

A2 mutants (test/read_lease_mutants.py), on consensus:618109c unless named:
  - anchor-at-arrival (consensus:3b7025a): 261207-174844-f18b21
  - duplicate-recorded (consensus:054aa6a): 261207-174849-bee1d5
  - keepalive-commit-zero (consensus:2276f0d): 261207-174853-949244
  - deadline-after-frame (consensus:3c090bf): 261207-174858-ea4269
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
  - undominated-dropped (consensus:518a4ff): 261207-174944-e1d116
  - lone-early (consensus:1b87203): 261207-174948-3a6a74
  - void-records-early (consensus:7860ac3): 261207-174951-e0f127
  - void-credits-early (consensus:913bf00): 261207-174955-d87b36
  - driver-serves-leases (D1, consensus:e29eb5a, on fb48238; `driver_test lease_refused`): 261207-220909-1454f3; the plain test at fb48238: 261207-220912-dca2d4

Suite (campaign verify) at fb48238: 261207-220851-1dfa08 (confirms D1, D2 for `campaign accept design`). At 618109c: 261207-175002-2541ba (superseded).

Other jobs: cancelled as superseded at 618109c: 261207-174837-17695b, 261207-174840-36ddb0, guards mutants 261207-174902-8ad843, 261207-174907-275162, 261207-174911-77f107, 261207-174915-8e736d. 261207-150610-b6242d (cancelled: wrong codec target name); probes 261207-150624-b5f609 (failed: round 1), 261207-154743-54c591 (failed: keepalive, deadlines), 261207-165410-67691e.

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

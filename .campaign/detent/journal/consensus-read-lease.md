# consensus-read-lease: journal

State: waiting on jobs 261207-174837-17695b 261207-174840-36ddb0 261207-174844-f18b21 261207-174849-bee1d5 261207-174853-949244 261207-174858-ea4269 261207-174902-8ad843 261207-174907-275162 261207-174911-77f107 261207-174915-8e736d 261207-174919-9a06c8 261207-174923-8c59f1 261207-174927-1f0611 261207-174930-467db7 261207-174933-87a709 261207-174937-4c663c 261207-174941-c6c753 261207-174944-e1d116 261207-174948-3a6a74 261207-174951-e0f127 261207-174955-d87b36 261207-175002-2541ba
Quest: .campaign/detent/quests/consensus-read-lease.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Probe 261207-154743-54c591 at consensus:1838440: lone and transfer-wait pass. Found and fixed at
consensus:4628fac:
- Snapshot keepalives recorded commit 0, so a lease anchored at one covered state below
  acknowledged writes (seed 3: node 3 leased at 3 after write 4; the heal's liveness failure
  followed from the oracle's). Keepalives record the commit index. Mutant keepalive-commit-zero
  (simulation).
- With leases a frame's time moves the clock without a drive, and next_deadline dropped deadlines
  at or below the clock: the transfer aborted at the next heartbeat (abort's two failures). A
  deadline is done only once a drive passed it (`driven_`, ruling 12). Class: every `later()`
  deadline of next_deadline's leader branch (CheckQuorum, transfer end, TimeoutNow wait,
  retry_after, rpc_timeout, snapshot timers) goes through the one filter. Mutant
  deadline-after-frame (abort).
- unconfirmed read the grants before the first one was sent (test). grants pins ruling 11 (mutant
  duplicate-recorded).
Probe 261207-165410-67691e at consensus:4628fac: codec, simulation 20 x 3000 with 40 lease seeds
(324,173 leased node-steps checked) and liveness 20 pass; abort read its transfer's end from the
case's clock while the Core's trailed by up to a heartbeat (test: a Tick first, consensus:618109c).

## Next

1. Read every job (whole logs): A3, A2 simulation and liveness, each mutant's fails-without, the
   suite 261207-175002-2541ba. Fix any failure, then rerun at the new head.
2. Branch pushed at consensus:618109c (CI runs TSan and the Linux matrix).

## Blocked on

Nothing. msg-912 answered by the lead: CMakeLists.txt joined the file set; read_lease is in the
ctest foreach beside lazy_noop and test/read_lease.sh is deleted (consensus:1838440).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | D192 (PLAN.md): the leader, follower and vote-guard tables accepted at Detent:ca82c984 |
| A2 | simulation 200 x 10000 with 100 lease seeds and liveness 20: 261207-174840-36ddb0; mutants (fails-without) listed below |
| A3 | `consensus_read_lease_test all`: 261207-174837-17695b |
| A4 | consensus `docs/mechanisms/read-lease.md` (bound, anchors, clock per platform, 32 bytes per append and 8 per answer, no message added); `CHANGELOG.md` 2026-12-07 Added |

A2 mutants at consensus:618109c (test/read_lease_mutants.py):
  - anchor-at-arrival (consensus:3b7025a): 261207-174844-f18b21
  - duplicate-recorded (consensus:054aa6a): 261207-174849-bee1d5
  - keepalive-commit-zero (consensus:2276f0d): 261207-174853-949244
  - deadline-after-frame (consensus:3c090bf): 261207-174858-ea4269
  - start-guard-dropped (consensus:463cd48): 261207-174902-8ad843
  - frame-at-stale-tick (consensus:2dd647f): 261207-174907-275162
  - earlier-tick-dropped (consensus:5c5cc21): 261207-174911-77f107
  - leaving-unguarded (consensus:37b8627): 261207-174915-8e736d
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

Suite (campaign verify): 261207-175002-2541ba.

Other jobs: 261207-150610-b6242d (cancelled: wrong codec target name); probes 261207-150624-b5f609 (failed: round 1), 261207-154743-54c591 (failed: keepalive, deadlines), 261207-165410-67691e.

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
9. FreeBSD's lease clock is `CLOCK_BOOTTIME` (an alias of `CLOCK_MONOTONIC`), which its
   `clock_gettime(2)` says counts suspend; not `CLOCK_UPTIME`.
10. Construction rejects `lease_drift` >= 10^6, with quiesce, with pipeline > 14 (ring 16), or with
    `election_min` <= d.
11. A follower's ring records only an rpc's first answer: an answer to an rpc at or below the
    newest it answered of that start (a duplicate or reordered append) joins nothing, so `a`
    precedes every answer the leader may have counted (the design assumes it; duplicates break it).
12. With leases, next_deadline keeps a deadline until a drive passes it (`driven_`): a frame's time
    moves the clock without one. Without leases the filter stays the clock (`now_`), unchanged.

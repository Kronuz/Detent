# consensus-read-lease: journal

State: waiting on jobs 261207-150624-b5f609
Quest: .campaign/detent/quests/consensus-read-lease.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 code written, uncompiled: probe job 261207-150624-b5f609 (build with -Wall -Wextra, then
`test/read_lease.sh build all`, codec test, `simulation_test 20 3000`) finds the compile errors
and first failures. Code at consensus:ef45aaa (branch quest/detent/consensus-read-lease, main
merged at consensus:85a2e58).

## Next

1. Fix what the probe shows; iterate with probes until read_lease_test (all cases), codec,
   simulation (lease seeds included) pass.
2. Mutants: `test/read_lease_mutants.py <code-sha> NAME` for each, then
   `campaign job submit --quest consensus-read-lease --for A2 --fails-without --commit <mutant>
   --build "<cmake>" -- test/read_lease.sh build CASE` (case from `--list`); the A2 list also
   wants the simulation to catch the timing mutants where it can.
3. Evidence: `--for A3` job running `test/read_lease.sh build all`; `--for A2` job running the
   simulation (lease seeds) and liveness; `campaign verify consensus-read-lease`.
4. State "ready for review at <sha>"; push.

## Blocked on

msg-912 (sent to the lead): CMakeLists.txt is outside the file set, so read_lease_test has no
target; `test/read_lease.sh BUILD CASE` builds it with consensus_follower_read_test's commands
meanwhile. The lead adds `read_lease` to the foreach test list (beside `lazy_noop`) or widens the
file set.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | D192 (PLAN.md): the leader, follower and vote-guard tables accepted at Detent:ca82c984 |
| A2 | (pending) |
| A3 | (pending) |
| A4 | consensus `docs/mechanisms/read-lease.md` (bound, anchors, clock per platform, 32 bytes per append and 8 per answer, no message added); `CHANGELOG.md` 2026-12-07 Added |

Other jobs: 261207-150610-b6242d (cancelled: wrong codec target name).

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

# consensus-read-lease: journal

State: ready for review at 618109c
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

1. Read probe 261207-154743-54c591 (log and $JOB_OUT traces); fix until read_lease_test all,
   codec and simulation (lease seeds included) pass.
2. Mutants: `test/read_lease_mutants.py <code-sha> NAME` for each, then
   `campaign job submit --quest consensus-read-lease --for A2 --fails-without --commit <mutant>
   --build "<cmake>" -- build/consensus_read_lease_test CASE` (case from `--list`).
3. Evidence: `--for A3` job running `build/consensus_read_lease_test all`; `--for A2` job running
   the simulation (lease seeds) and liveness; `campaign verify consensus-read-lease`.
4. State "ready for review at <sha>"; push.

## Blocked on

Nothing. msg-912 answered by the lead: CMakeLists.txt joined the file set; read_lease is in the
ctest foreach beside lazy_noop and test/read_lease.sh is deleted (consensus:1838440).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | D192 (PLAN.md): the leader, follower and vote-guard tables accepted at Detent:ca82c984 |
| A2 | (pending) |
| A3 | (pending) |
| A4 | consensus `docs/mechanisms/read-lease.md` (bound, anchors, clock per platform, 32 bytes per append and 8 per answer, no message added); `CHANGELOG.md` 2026-12-07 Added |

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

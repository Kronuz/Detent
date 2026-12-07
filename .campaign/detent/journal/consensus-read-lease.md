# consensus-read-lease: journal

State: waiting on jobs 261207-154743-54c591
Quest: .campaign/detent/quests/consensus-read-lease.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 compiled (probe 261207-150624-b5f609: builds; failures in lone, abort, unconfirmed,
transfer-wait and the lease simulation, seed 3). Fixed at consensus:1838440: the follower's ring
records only an rpc's first answer (ruling 11; the likely cause of seed 3's stale follower lease);
lone checked after its NoOp committed (test); transfer-wait's leader lost its first pre-vote to the
start guards on its fast clock, so 2 led (test: delay 1100); unconfirmed timed the commit at the
next delivery instead of its step (test). abort's two failures are unexplained: the probe
261207-154743-54c591 writes traces (READ_LEASE_TRACE) of abort, unconfirmed and transfer-wait.
read_lease_test is a ctest target (consensus_read_lease, beside lazy_noop); test/read_lease.sh is
gone. The simulation's fail() lines start with FAIL.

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

Other jobs: 261207-150610-b6242d (cancelled: wrong codec target name); probes 261207-150624-b5f609 (failed: round 1), 261207-154743-54c591.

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

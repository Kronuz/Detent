# follower-read-availability: journal

State: waiting on jobs 261226-001838-910c0b 261226-001851-39e656 261226-001904-05c661 261226-001916-4185f3 261226-001927-0eb64a 261226-001939-559b54 261226-001950-220ced 261226-001959-11cb0f 261226-003337-b405c7 261226-003348-a1c07b 261226-003353-3b0be2 261226-003357-9b60fc 261226-003402-4b189d 261226-003411-0d80cb 261226-003415-556cc7 261226-003419-1c7cc8 261226-003423-a12d30
Quest: .campaign/detent/quests/follower-read-availability.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2026-12-25 session 1: reproduced at consensus:9093b49 (local, scratch build
  .scratch/detent/follower-read-availability/build, harness with a local latency print, patch
  harness-latency.patch there, not committed): 300 600 reads 4 of 7 ready (p50 1680 ms), 100 200
  reads 6 of 52, 300 600 checkpoint reads 2 of 138 (Busy 64, NotLeader 72), 100 200 checkpoint
  reads 5 of 159. Ready reads took 1.5-2.9 s; a busy follower never expires its read (2413 ms >
  election_max). Fix v1 (probe on keepalives, ack at the lease step, ack covers earlier probes,
  completion while persisting) under measurement.

- Fix v1 measured locally (same harness): every taken read ready in all four arms: 300 600
  9/9 (p50 72, p95 1389 ms), 100 200 47/47 (p95 509), 300 600 checkpoint 126/126 (p95 1150),
  100 200 checkpoint 165/165 (p95 573). Within l_L 976 ms: 6/9, 47/47, 107/126, 165/165.
- Ablations (each reverts one row of v1; scratch ablate.sh, ablate.out), checkpoint arms
  300 600 / 100 200, ready of taken: ack at the full step 84/161, 98/183; keepalive without
  probe 81/160, 162/181; ready_reads busy-gated 77/154, 177/177 (p95 2334); exact probe 122/170,
  108/158. Each row is needed.
- Fix v2 adds the deadline site (lease_tick expires reads; next_deadline reports it busy).
  Tests: read_lease_test read-answers, read-follower, read-overlap; mutants in read_lease_mutants.py.
- 2026-12-26 session 2: harness consensus:62dd5a6 (a2-harness.patch: delay print, seed:N, the
  95%-within-election_max check, the l_L share); local build, four arms at seed 20261213 all pass,
  numbers as fix v2. Docs consensus:5aeff6f (follower-read.md, read-lease.md). Fix-reverted
  mutant consensus:3d5b37b (5aeff6f's parent 62dd5a6 with core.h at main, ref
  refs/mutants/a2-fix-reverted). Cancelled round-1 a82cef, 8064f0, d0de6b, 5b195b (superseded);
  mutant fails-without jobs kept (code they revert unchanged).

## A1: the cause, per path (docs/mechanisms/read-lease.md "Reads while persisting")

The mechanism: a ReadIndex read needs no storage at any step, yet each step ran only at a full
step, which a persist holds. The one place that already runs while a Core persists is the lease
step (`Core::lease_step`, `Core::lease_tick`), which the Worker calls for every frame and Tick it
cannot step whole; every row moves there. No new slot or state: the only other shape would be a
second storage-free entry point beside the lease step, two places deciding "steps while busy".

| Row | At main | Fix | Test | Mutant |
|---|---|---|---|---|
| Probe send | probe waits for the drive after the persist; keepalives carry none | keepalive carries `needed_probe` | read-answers | keepalive-no-probe |
| Probe ack | `acknowledge_read` only at the full step; completing answers held (credit_answer not done), keepalive answers done unacked | `credit_answer` acks: success of the term, or any answer of this start | read-answers | ack-at-full-step, refusal-unacked, refusal-any-start |
| Busy return | `ready_reads` returns while busy (leader answer, follower completion, Applied) | runs except during install; Applied runs it | read-follower, read-answers | reads-wait-persist, applied-waits-persist |
| Read limit | one answer confirms one read (exact probe, oldest first): 100 reads/s vs ~10 frames/s fill limits.reads -> Busy | ack of p confirms every probe <= p; send the newest | read-overlap | probe-exact |
| Deadline (class sweep) | `expire_reads` only in drive: 2413 ms > election_max at main | lease_tick expires; next_deadline reports it | read-follower | deadline-waits-persist |

Class: "a read's storage-free step waits for a persist". Sites: the five rows above; the Read
event itself (Core and Worker refuse it Busy while persisting) is the sixth, Blocked on 2.

## Next

1. Read round 2's jobs whole (Evidence); paste `campaign brief`'s table. A2: per seed, taken,
   ready, within election_max, within l_L from each job's log into Result.
2. A mutant that survives: fix its case, new mutant commit, new fails-without job.
3. Detent's test_relay_read_lease stopped() 503 (hunt row 79): Detent sets lease_drift
   (service_runtime.cc:952), so its follower reads take this path; whether this fix bears on that
   failure is unproven (CI-runner only, 0 of 30 locally). No Detent run made.

## Blocked on

None. msg-1558 ruled (quest Decisions, Detent:9eb47034): (1) the bound is the read's deadline,
election_max; each arm 3 runs at 3 seeds, the share within l_L reported; (2) append_overlap_test.cc
and follower-read.md joined the file set; (3) the Read refused Busy while persisting is a hunt row
for a follow-up quest, left unchanged here.

## Messages

- msg-1558: answered by the lead's ruling; applied: harness edit committed with the election_max
  check and l_L report, A2 jobs at 3 seeds per arm, Busy admission untouched.

## Evidence

Round 2 at consensus:5aeff6f (queued 2026-12-26 00:33-00:34):
- A1 plain cases (read-answers, read-follower, read-overlap, leader-answers) 261226-003411-0d80cb.
- A1 fails-without at each mutant commit (read_lease_mutants.py 1ec1bb3 NAME, queued round 1,
  still count: core.h unchanged since): keepalive-no-probe 910c0b, ack-at-full-step 39e656,
  refusal-unacked 05c661, refusal-any-start 4185f3 (read-answers); reads-wait-persist 0eb64a,
  applied-waits-persist 559b54, deadline-waits-persist 220ced (read-follower); probe-exact 11cb0f
  (read-overlap). All 261226-0019xx / 0018xx.
- A2 arms, each at seeds 20261213 1 2: 300 600 reads 261226-003337-b405c7, 100 200 reads
  261226-003348-a1c07b, 300 600 checkpoint reads 261226-003353-3b0be2, 100 200 checkpoint reads
  261226-003357-9b60fc; fails-without at consensus:3d5b37b (core.h at main) 261226-003402-4b189d.
- A3 suite 261226-003423-a12d30; crash model R11 (review r5's run_core.sh) pipeline 1
  261226-003415-556cc7, pipeline 4 261226-003419-1c7cc8.
- Local (not evidence), seed 20261213: 300 600 9/9 ready (p95 1389, l_L 6), 100 200 47/47 (l_L
  47), 300 600 checkpoint 126/126 (p95 1150, l_L 107), 100 200 checkpoint 165/165 (l_L 165).

| Criterion | Evidence |
|---|---|
| A1 | pending: 0d80cb; fails without 910c0b 39e656 05c661 4185f3 0eb64a 559b54 220ced 11cb0f |
| A2 | pending: b405c7 a1c07b 3b0be2 9b60fc; fails without 4b189d |
| A3 | pending: a12d30, 556cc7, 1c7cc8 |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

1. A refusal answer confirms a read only when it echoes this Core's start: an answer of another
   start may answer a frame of an earlier incarnation, whose tokens restart, so only its success
   counts (read-lease.md "Reads while persisting", why each is safe).
2. ready_reads still skips during an install (the host's state machine is being replaced), not
   during a persist.
3. The deadline row (expire while persisting) is in the class sweep, though the harness never hit
   it after the fix: at main a ready read took 2413 ms, past election_max.
4. The Read event refused Busy while persisting is left as is (Blocked on 3): it changes the
   Worker's admission contract.

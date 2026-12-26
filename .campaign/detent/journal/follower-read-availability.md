# follower-read-availability: journal

State: waiting on jobs 261226-001827-a82cef 261226-001838-910c0b 261226-001851-39e656 261226-001904-05c661 261226-001916-4185f3 261226-001927-0eb64a 261226-001939-559b54 261226-001950-220ced 261226-001959-11cb0f 261226-002012-8064f0 261226-002038-d0de6b 261226-002046-5b195b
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

1. Read round 1's jobs whole (Evidence; all queued at load ~68 when this session ended); fill the
   table from `campaign brief`. A mutant that survives: fix its case, new mutant commit, new job.
2. Once Blocked on 1-2 are ruled: apply .scratch/detent/follower-read-availability/a2-harness.patch
   (delay print, `seed:N`, a reads check of >= 95% ready within election_max; not yet built), set
   its bound per the ruling, commit; A2 jobs: the four reads arms (300 600 / 100 200, with and
   without checkpoint) at seeds 20261213, 1, 2; fails-without at main (consensus:9093b49 plus the
   patch, as a commit on main's tree) on 300 600 checkpoint reads; then the round.
3. Detent's test_relay_read_lease stopped() 503 (hunt row 79): Detent sets lease_drift (service_runtime.cc:952),
   so its follower reads take this path; whether this fix bears on that failure is unproven
   (it is CI-runner only, 0 of 30 locally). No Detent run made.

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

1. Round 1 at consensus:1ec1bb3: A1 plain cases and a fails-without per mutant (commits from
   test/read_lease_mutants.py 1ec1bb3 NAME), A3 verify. Local mutant pre-check skipped (load 68).
2. Once msg-1558 is ruled: commit the harness edit (delay print, seed word, reads check), the A2
   jobs at 3 seeds per arm, fails-without at main; then the round (ready for review, verify).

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

1. Measure fix v1, ablate each row, write the A1 table in read-lease.md, tests per row.

## Blocked on

1. msg-1558 (lead): A2's harness is test/append_overlap_test.cc, outside the file set. It prints
   taken/ready but no latency and checks nothing about reads, and it is deterministic (fixed
   seed), so "3 runs per arm" are one run three times. Needed edit: a per-read delay print, a
   `seed:N` word, and in the `reads` arm a check that >= 95% of taken reads are ready within the
   bound. Recommend adding the file (and follower-read.md for read-index.md, which does not exist).
2. Lead: which bound is "the lease bound" in A2? Measured with fix v2's rows (local, seed 20261213):
   every taken read is ready before its deadline (election_max 2000 ms) in all four arms; within
   l_L (976 ms): 100 200 47/47 and 165/165, 300 600 6/9 (67%) and 107/126 (85%). The 300-600 tail
   (p95 1150-1389 ms) is the follower's apply of the leader's commit at arrival: durable before
   visible holds the follower's delivery for its commit persist, after the leader's next flight
   carries the commit; no read-path change removes it. Options: (a) the bound is the read's
   deadline, election_max: met; (b) l_L: met at 100-200, not at 300-600 without changing when a
   follower delivers. Recommend (a).
3. Lead (user-visible): a Read submitted while the follower persists is refused Busy (Core
   `handle(Read)`, Worker `waits()`): the harness's followers try every 20 ms and get 9 reads
   taken in 10 s at 300-600 ms (47 at 100-200). A Read needs no storage; accepting it while busy
   (Worker steps it like a lease-step frame) would make the host's retries unnecessary. Options:
   (a) leave it (the quest counts taken reads); (b) a follow-up quest; (c) fold it in here.
   Recommend (b): it changes the Worker's admission contract that Detent's hosts see.

## Evidence

Round 1 at consensus:1ec1bb3 (queued 2026-12-26 00:18-00:20, load ~68):
- A1 plain cases (read-answers, read-follower, read-overlap, leader-answers) 261226-001827-a82cef.
- A1 fails-without at each mutant commit (read_lease_mutants.py 1ec1bb3 NAME): keepalive-no-probe
  910c0b, ack-at-full-step 39e656, refusal-unacked 05c661, refusal-any-start 4185f3 (read-answers);
  reads-wait-persist 0eb64a, applied-waits-persist 559b54, deadline-waits-persist 220ced
  (read-follower); probe-exact 11cb0f (read-overlap). All 261226-0019xx.
- A3 suite 261226-002012-8064f0; crash model R11 (review r5's run_core.sh) pipeline 1
  261226-002038-d0de6b, pipeline 4 261226-002046-5b195b.
- A2: waits on Blocked on 1-2.

| Criterion | Evidence |
|---|---|
| A1 | pending: a82cef; fails without 910c0b 39e656 05c661 4185f3 0eb64a 559b54 220ced 11cb0f |
| A2 | Blocked on 1-2 |
| A3 | pending: 8064f0, d0de6b, 5b195b |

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

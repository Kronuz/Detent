# driver-pipeline: journal

State: ready for review
Quest: .campaign/detent/quests/driver-pipeline.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 6 at consensus:2245d5d, pushed; A3 done, perf doc written (consensus:dcbce07): a mechanism change (staged byte cap), so the review needs
a delta. A3 macOS 8b2a7a at f79d32f (exclusive, unthrottled): 64 KiB depth 16 before 11 /
after 6 / A-A 6, a regression; 4 KiB depth 16 10/59/65 (the win).
- Cause, by one-change A/B (light, diagnosis, interleaved, 64 KiB depth 16, probe counters in
  a scratch copy of the after arm): rpc_timeout 500 ms -> 5 s alone took after from 6/s to
  13-15/s, and its appends from 277 carrying 277 entries to 83 carrying 204. Sixteen staged
  64 KiB proposals left as sixteen one-entry appends (64 KiB = the pacing floor), each a
  follower barrier; the leader takes one answer per barrier (the rest wait in its inbox), the
  last flights outran the 500 ms RPC timeout, were resent, and each timeout reset the frame to
  its floor. No Pressure; staging itself worked (up to 16 per batch).
- Fix (consensus:2245d5d): takes() also caps staged bytes at one append frame
  (Flow::frame_bytes, else the 64 KiB floor), so each batch reaches a peer in one append.
  A/B, light, same window: 64 KiB depth 16 before 11, after 7, static cap 11, per-peer-frame
  cap 11; 4 KiB depth 16 before 11, after 111, static 118, per-peer 77. Took the static cap.
  Sims at 200 seeds: depth 16 still 16 appends in flight, 89 placed together; 4 and 1 pass.
  Test: driver_pipeline_test `frame_cap` (floor and Flow::frame_bytes=16 KiB); 4 failures
  without the cap locally, job 261130-214051-7d0115 --fails-without. DRIVER.md and CHANGELOG
  name the frame bound.
- Jobs at 2245d5d: light evidence 261130-214029-53b4e4..261130-214033-6850e8 (13, incl. TSan
  068503); mutants f1f2b1 (A1), 32f771 (waits), 8e0ab7 (depth_one), 1e5e5a (staged), F2
  flight-cap fec8d7 (16), f8d7e4 (4); A3 exclusive priority 1: 261130-214033-04e450 (macOS),
  261130-214034-669135 (Linux VM; replaces eb610f at f79d32f, cancelled as superseded).
  f79d32f's queued/running jobs were cancelled by the rerun.

Round 5 and earlier:
Round 5: the lead merged consensus main into the branch (consensus:f79d32f, the macOS x86 fix),
closed msg-1 and reran the 13 light evidence jobs at f79d32f. thermal-gate is installed
(agent-campaign:e2de589); pmset read CPU_Speed_Limit 100 at 18:54. A3 queued once at f79d32f,
--force, priority 1: 261130-185455-8b2a7a (macOS, exclusive) and 261130-185456-ef5b30 (Linux VM,
strict). An exit 124 means it ran throttled: rerun it and do not count it.

Round 4 at consensus:6a4af67, pushed (CI running: A4). Correctness review APPROVEd a91992c
(Detent:52e57bbe, reviews/driver-pipeline-correctness.md); the lead requires F1, F2, F5 before
landing (test and harness only; the mechanism is unchanged since a91992c):
- F1 (consensus:00ee0c5): driver_pipeline_test `staged` (the reviewer's probe_cases, hardened
  to exact outcomes): three staged behind a persisting batch at depth 4, then step-down
  (1 placed, 3 NotLeader, none logged or committed), lost quorum (4 placed), close (4 placed),
  batch IO fails (4 fail); every call completes. Mutant (follower() keeps staged): 5 failures
  locally, job 261130-162352-a847df --fails-without. The simulation's check_final also fails
  a proposal refused with `rejected` that commits ("healed" excluded).
- F2 (consensus:00ee0c5): SIM_DRIVER_PIPELINE=N>1 bursts 3N proposals at every 32nd and frames
  one entry per append on odd seeds (frame_bytes 1); depth 1 unchanged. Local, 200 seeds: depth
  16 reaches 16 appends in flight (was 4-5) and 89 proposals placed in one step, 30 s; depth 4
  passes, 20 s. Flight-cap mutant (cap + 1) must be caught: jobs 261130-162356-97f18c (depth
  16) and 261130-162358-a8ff47 (depth 4), each passing only if the oracle names the pipeline.
- F5 (consensus:00ee0c5, 6a4af67): the bench failed in the VM because PosixIO refuses a
  group-writable journal directory and the VM's umask is 002; the bench now sets umask 077.
  `driver-pipeline.sh smoke-linux` (new: one short row per arm) under quiet light at 6a4af67
  built both arms in the VM and ran them: before 134 commits/s, after 383 at depth 4, 16
  proposers, 1 s, throttled host (not a measurement).
- A3: f53d58 (macOS, a91992c) ran while the host was throttled (CPU_Speed_Limit 60-64); its
  numbers are not used. A3 is NOT queued: the lead wants it after campaign-v3's thermal-gate
  install (holds wait for limit 100). At 16:40 pmset read 60 and quiet has no thermal gate yet.

Jobs at 6a4af67 (a91992c's all finished; reruns supersede them): A1 261130-162325-0a66e3,
mutant 261130-162340-b1f7bf; A2 sims 261130-162326-ec80a2..261130-162336-4775a6 (12), TSan
261130-162333-1f2ca6; must-fail 261130-162341-61578d (waits), 261130-162342-83d8f6
(depth_one), 261130-162352-a847df (staged); F2 flight-cap 97f18c, a8ff47.

Round 3 and earlier:
Round 3 at consensus:a91992c, pushed (CI running: A4); round 2 notes below. Session 2 found round 1's jobs:
- A3 strict 27fbc4 (macOS) and 724179 (VM) failed in their build: the before arm compiled
  test/driver_pipeline_test.cc against deb12f7's include/, which lacks Core::proposals_in_flight
  (the script's `ninja | tail -1` hid it; the VM's `set -e` without pipefail then hit `cp`).
  Fixed in consensus:b87f953 (the bench build compiles the bench alone; the script prints the
  ninja log's tail). Proved: `driver-pipeline.sh build-macos` under quiet light at b87f953 built
  both arms (exit 0).
- A2 depth 4: each chunk failed one seed (1583, 2504, 6420, 8330), all "node X has 5 appends in
  flight at pipeline 4", then cascade. Oracle false positive: it stored each append's chain depth
  at send time, so answered flights at the chain's head still counted (trace of 1583: flights
  44, 47, 49, 51 out after 42 answered read as 5). The four seeds pass at deb12f7 (main never
  sends four one-entry flights in one step). Fixed in consensus:4e0d2e8 (depth walks back
  through unanswered flights); the four seeds pass locally at 4e0d2e8.
- CI at d9081ea: consensus_driver_close failed on every platform (reopen_barriers: "f: the
  request is placed: consensus call rejected"). Cause: the Worker gate became Core::takes(),
  which did not ask whether Core would place the proposal, so a candidate persisting its vote
  took one and refused it NotLeader instead of letting it wait. Fixed in consensus:7e9b561
  (busy -> take only if proposal_refusal() is empty). Class: a proposal handed to a busy Core
  that would refuse it; transitions: busy non-leader (candidate/follower), busy transferring
  leader, busy leader with a refused command (TooLarge; uncommitted cap and LogFull go through
  the same proposal_refusal line). Test: driver_pipeline_test `waits` (candidate, follower,
  transfer, TooLarge; 4 failures without the fix locally; job 261130-132006-928f0b
  --fails-without). driver_close then failed one check only: the barrier pin (ruled below).
- Lead ruling (round 3): depth 1 keeps today's behavior exactly; staging only above depth 1.
  consensus:a91992c: takes() refuses any proposal while busy at depth 1; DRIVER.md and
  CHANGELOG say depth 1 stages nothing. driver_close's reopen_barriers keeps 5 (passes
  locally). Test: driver_pipeline_test `depth_one` (lone voter, 1/2/4 proposals at once: Core
  stages none, 2 barriers each). The same case against deb12f7's include/ (scratch build, staged
  probe removed): 9 checks, 0 failures, so the counts are main's. Mutant (staging at depth 1)
  fails it ("Core stages none, not 1") and driver_close (4 barriers): job 261130-132011-9a9524.
- macos-arm64 also failed consensus_transport_admission_nodes_boot at d9081ea (only there);
  watch the a91992c run before calling it pre-existing.

Jobs at a91992c (7e9b561's cancelled by rerun, c3a5bd cancelled: its sed no longer matches):
A1 261130-131936-8b66fc, mutant 261130-131948-0e2771; A2 twelve sims 261130-131936-2c1fe0..
261130-131943-b1a1a6 and TSan 261130-131941-77a776; A3 strict --priority 1 261130-131942-f53d58
(macOS) and 261130-131944-257d1e (VM); fails-without 261130-132006-928f0b (waits: busy refusal)
and 261130-132011-9a9524 (depth_one: staging at depth 1).

## Next

1. Review delta for 2245d5d (the frame cap); fold in findings.

## Blocked on

Nothing. (Round 2's driver_close pin question: ruled by the lead, option B; see Rulings.)

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | rerun at 2245d5d (261130-214029-53b4e4..); fails without: 261130-214041-f1f2b1 |
| A2 | 12 sims and TSan 261130-214032-068503 at 2245d5d (261130-214029-53b4e4..261130-214033-6850e8); flight-cap mutant caught: 261130-214042-fec8d7 (16), 261130-214043-f8d7e4 (4) |
| A3 | docs/perf/driver-pipeline.md (consensus:dcbce07); 261130-214033-04e450 (macOS, exclusive, exit 0), 261130-214034-669135 (Linux VM, exclusive, exit 0), priority 1, at 2245d5d; Linux 4 KiB depth 16 441 -> 3311/s (A/A 2978), 64 KiB 322 -> 509 (A/A 543), depth 1 unchanged; macOS 4 KiB depth 16 10 -> 107 (A/A 60, noisy), 64 KiB 10-11 unchanged; 8b2a7a (f79d32f) showed the 64 KiB regression; eb610f cancelled, superseded; frame-cap fails without: 261130-214051-7d0115 |
| A4 | suite check (ci:macos-arm64) and CI: run 46615953354 at consensus:dcbce07 green on every job, carried across the clean merge 81de52e; fails without: 261130-214041-32f771 (waits), 261130-214042-8e0ab7 (depth_one), 261130-214042-1e5e5a (staged) |

Examined, failed, superseded: round 1 at d9081ea: A1 da5270 passed, mutant 7d8c6c exited 1
(as required); A2 depth 1/16 and TSan f0a5cc passed; depth 4 b483b4, 65f15e, 323153, c6d7dc
failed (oracle, above); A3 27fbc4, 724179 failed in build (above).

## Result

<When ready for review: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- The staged byte cap is one append frame at Flow::frame_bytes or the 64 KiB pacing floor, not
  the per-peer paced frame: equal at 64 KiB (11/s) and the per-peer cap cost 4 KiB depth 16
  a third (77 vs 118, light A/B). One constant shared with the append pacing.

- F2's burst and one-entry frames apply only to SIM_DRIVER_PIPELINE above 1, not the default
  seed cycle, so depth 1 and the suite's default seeds (and their regression seeds) keep their
  trajectories.

- Lead ruling (2026-11-30, on round 2's Blocked on): depth 1 keeps today's behavior exactly
  (xapiand:cluster builds on consensus:rpc-lane at depth 1); staging only above depth 1;
  reopen_barriers keeps 5; the file set is not widened. Supersedes the round 1 ruling "at depth
  1 a proposal stages only during a batch without proposals".

- The A2 flight oracle (test/driver_simulation.cc) is the model that was wrong, not Core: Core
  caps `peer.flights.size()` at the pipeline (core.h replicate); the oracle now counts what Core
  counts. Not reverted to a stored depth.
- The waits fix lives in Core::takes(), the one gate both the Worker and Core's own Propose use,
  not in the Worker: one rule for "may this proposal enter while busy".

- Worker funding (found by worker_test repair fixture: a leader Tick flushing staged proposals with
  no pack left fenced "persistence lacks preowned reservation"): the staged batch owns one Normal
  permit regrown per joining proposal plus one Control commit continuation reserved by its first
  proposal; a Propose never draws the event pack. The Worker answers Busy to a proposal Core's
  `takes()` refuses, so Core never rejects for depth and the caller keeps it.

- GroupOptions already carries the flow (`scheduling.flow`, consensus 2026-11-23); A1's first half
  needs no new field. Depth N is `Flow::pipeline`, one knob for appends and proposals.
- "In flight" = accepted by Core, not yet placed (durable at the leader): the staged proposals
  plus those in the persisting batch. Bounded by N, by `min(window_bytes, retained.batch_bytes)`
  staged bytes (a lone proposal always fits; the "depth adapts to append size" part of the
  Decisions), and by `retained.batch_entries`.
- Staged proposals are outside the log (no index until a batch takes them), so every reader of
  `last_index()` (self-match in advance_commit, votes, sends, data_matched, recover's
  `state()->last`) is unchanged; step-down/fence/retire refuse or drop them.
- The sync rule (core.h "no heartbeat or append while the leader's persist is pending") is kept:
  a Persisted step sends what the batch made durable and does not flush; the next batch starts on
  an acknowledgement that advances the commit (commit index + staged in one batch: the commit
  persist batched across acks), a Propose with nothing persisting, or a Tick (after its sends).
  Depth N changes what waits during a leader sync, not what is sent.
- Default depth stays 1 (contract). At depth 1 a proposal stages only during a batch without
  proposals (the commit persist), so one proposal per batch as before.
- A3's bench is a Driver-level bench in test/driver_pipeline_test.cc (`bench` mode, target
  consensus_driver_pipeline_bench), not bench/flow_bench.cc: T7's bench drives Core directly and
  proposes only when the leader is not persisting, so it never exercises staging, and bench/ is
  outside the file set. Its runner is docs/perf/driver-pipeline.sh (in docs/perf/**).

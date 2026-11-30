# driver-pipeline: journal

State: ready for review
Quest: .campaign/detent/quests/driver-pipeline.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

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

1. On the A3 jobs (f53d58, 257d1e): write docs/perf/driver-pipeline.md (table, commits, A/A
   spread; depth 1 before/after should match, the ruling's check), commit, push.
2. Fold in review findings; requeue only what a code change invalidates.

## Blocked on

Nothing. (Round 2's driver_close pin question: ruled by the lead, option B; see Rulings.)

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261130-131936-8b66fc; fails without: 261130-131948-0e2771 |
| A2 | 261130-131936-2c1fe0, 261130-131936-447ad1, 261130-131937-360c78, 261130-131938-7cc6b8, 261130-131938-59d81e, 261130-131939-f05193, 261130-131939-565fb1, 261130-131940-c6fcae, 261130-131940-380867, 261130-131941-f815f3, 261130-131942-5727fd, 261130-131943-b1a1a6; TSan 261130-131941-77a776 |
| A3 | 261130-131942-f53d58 (macOS), 261130-131944-257d1e (VM), strict, priority 1; docs/perf/driver-pipeline.md once they land |
| A4 | CI at a91992c; fails without: 261130-132006-928f0b (waits), 261130-132011-9a9524 (depth_one) |

Examined, failed, superseded: round 1 at d9081ea: A1 da5270 passed, mutant 7d8c6c exited 1
(as required); A2 depth 1/16 and TSan f0a5cc passed; depth 4 b483b4, 65f15e, 323153, c6d7dc
failed (oracle, above); A3 27fbc4, 724179 failed in build (above).

## Result

<When ready for review: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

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

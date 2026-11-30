# driver-pipeline: journal

State: waiting on jobs 261130-092011-da5270 261130-092013-7d8c6c 261130-092014-b3059c..261130-092035-f0a5cc 261130-092057-27fbc4 261130-092059-724179
Quest: .campaign/detent/quests/driver-pipeline.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 at consensus:d9081ea, pushed (CI runs the suite and ci checks: A4). Jobs queued:
A1 261130-092011-da5270 (driver_pipeline_test) and 261130-092013-7d8c6c (mutant: takes() ignores
the depth; must fail); A2 twelve sim jobs 261130-092014-b3059c..261130-092033-2dd9a3 (depth 1, 4,
16 x seeds 1-10000 in chunks of 2500, SIM_DRIVER_SEEDS=2500, 3000 steps) and TSan
261130-092035-f0a5cc; A3 strict 261130-092057-27fbc4 (macOS) and 261130-092059-724179 (Linux VM).
Local before commit: driver_pipeline_test 489 checks 0 failures; worker_test 96196 checks 0
failures; driver_test, pipeline_test, consensus_test, simulation_test (default) pass. Bench smoke
on the loaded host (load 300+): depth 1 11 commits/s (0.49/batch), depth 16 96 commits/s
(7.38/batch); not evidence.

## Next

1. On the A3 jobs: write docs/perf/driver-pipeline.md (table, commits, A/A spread), commit, rerun
   nothing else unless the code changes; then State "ready for review".

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When ready for review: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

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

# driver-pipeline: journal

State: working
Quest: .campaign/detent/quests/driver-pipeline.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 code in consensus-wt/detent/driver-pipeline (uncommitted until the suite passes locally):
Core stages proposals while a batch persists (core.h: staged_, take_staged, proposal_refusal,
takes, proposals_in_flight); Worker funds the staged batch with one grown permit plus one commit
continuation (worker.h: staged_permit_, staged_continuation_, persist_permit_);
test/driver_pipeline_test.cc (A1 lone/three cases + `bench` mode for A3);
docs/perf/driver-pipeline.sh (A3 runner, macOS and the Linux gate VM); docs/DRIVER.md
"Pipelined proposals"; CHANGELOG; sim counter of proposals placed together.

## Next

1. Suite green locally (worker_test failed on a leader Tick flush with no continuation; fixed
   by the batch's own continuation permit), then commit and queue A1/A2/A3/A4 jobs.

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

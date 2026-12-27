# faultlab-sync-flush-model: journal

State: waiting on jobs 261226-180137-9771ec 261226-180139-a63b57 261226-180142-12a151
Quest: .campaign/detent/quests/faultlab-sync-flush-model.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Code committed (faultlab:4f2664b): filesystem::syncs_need_device_flush, io override, recorder forwards to real_, pin bumped to completion:202429c, model_test case "syncs_need_device_flush equals completion's...", test/query_mutant.sh, CHANGELOG 2026-12-26, crash-model.md paragraph.

## Next

1. `campaign wait` the jobs; fix any failure; fill Evidence and Result.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261226-180137-9771ec (test); fails without: 261226-180139-a63b57 |
| A2 | `CHANGELOG.md`: "syncs_need_device_flush" |
| A3 | 261226-180142-12a151 (suite); CI after push |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

1. recorder.h forwards the query to its real IO (it forwards flush_device; the shadow is the model, the real IO is what the consumer runs).
2. Fails-without is test/query_mutant.sh (filesystem answers the opposite), run on model_test.

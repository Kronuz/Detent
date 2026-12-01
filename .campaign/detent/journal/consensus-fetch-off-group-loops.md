# consensus-fetch-off-group-loops: journal

State: working
Quest: .campaign/detent/quests/consensus-fetch-off-group-loops.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

A1: reproduce rpc_host fetch at main (901b677) on this macOS x86_64 host and name where host 2's
connection loop spends its stalled turn. CI job 142340140930 (run 46584638656): reply built in
9 ms, host 2's link loop's longest turn 8,709 ms, gap 9,084 ms of 1,015, links 4+4 (2 dead, 2
failed), 264 MiB beside, fetch 11,385 ms. Probe: ~/.scratch/detent/consensus-fetch-off-group-loops/runs.sh
(N runs, optional burners and `sample` stacks). Jobs: 261201-064413-899973 (exclusive, 10 plain),
261201-064415-252fc3 (strict, 10 beside 6 burners).

## Next

1. A1 from those runs (stacks with `sample` if it reproduces); then the fix; A2-A6.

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

<Decisions inside the quest's scope, so the reviewer can check them.>

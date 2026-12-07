# authority-daemon-test-trace: journal

State: ready for review (evidence passed; CI next)
Quest: .campaign/detent/quests/authority-daemon-test-trace.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Lead merged the sweep branch fix/authority-daemon-test (Detent:99f25d62); A1 job 261206-215330-529269, A2 job 261206-215332-53efd9, gate checks by verify.

## Next

1. <step>

## Blocked on

<What, and who decides. "Nothing" when nothing.>

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261206-215330-529269 (four daemon tests x20 under ctest -j4, passed) |
| A2 | 261206-215332-53efd9 (injected `false`: "injected_ready.sh: line 42 exited 1: false", then "--- runtime/detent-authority-0.log (last 40 lines)", rc=1) |
| A3 | the `native` check 261206-215342-96e774 and the `pins` check 261206-215342-1f91b2 passed; CI at the head |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

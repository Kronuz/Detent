# authority-restart-wake-timeout: journal

State: working
Quest: .campaign/detent/quests/authority-restart-wake-timeout.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- A1 in progress. The quest's original timeout (2 of 3 ctest -j4 runs, Dec 2) predates authority-restart-wake r1-r5 (landed c664fd54; the test now checks figures, not timing). Today's misses are the lower check: CI logs read whole (scratch: .scratch/detent/authority-restart-wake-timeout/job158.log, job159.log).
  - macos-arm64 run 51250634186 attempt 1, round 3: stop own 0 ms, storage 155, syncs 208 = all 208 before the stop (journal write's lagged sync after baseline), history 408; deficit 53 ms.
  - macos-x86_64 job 159551537743 round 0: storage 143, syncs 198 (union less blocks), blocks 544 ms of the 752 ms stop; deficit 55 ms.
  - Hypothesis: the figure by design leaves out owner lateness past due+2 ms in a slice (runtime StorageWait), the hook counts the whole sync, so a ~50 ms scheduling stall of the owner under CI load fails the lower check. Test: soak under busy loops (strict job) with a diag.

## Next

1. Reproduce under hogs (soak.sh), confirm the deficit is owner lateness; then decide fix.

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
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

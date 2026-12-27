# hunt-host-outlives-journals: journal

State: waiting on jobs 261227-003422-54b359 261227-003425-1d7852 261227-003433-16ee9b
Quest: .campaign/detent/quests/hunt-host-outlives-journals.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Added `~Host() { assert(holds_.empty() && ...) }` (include/journal/host.h), `host_test host_outlives` (forked child, stderr read), mutant `host-skips-outlive-check`, group-lifetime.md rule 2 line, CHANGELOG entry. Local Debug run passes (`.scratch/dbg`). Submitting A1/A4 jobs.

## Next

1. Wait for jobs; ready for review when they pass.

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
| A1 | 261227-003422-54b359 (host_outlives at mutant host-skips-outlive-check, fails-without; the test has the fix at 435e516) |
| A2 | 261227-003433-16ee9b (Release build, host_outlives: NDEBUG, no check); suite 261227-003425-1d7852 |
| A3 | docs/mechanisms/group-lifetime.md rule 2, include/journal/host.h Host comment, CHANGELOG 2026-12-27 |
| A4 | 261227-003425-1d7852 (campaign verify suite) |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

# hunt-rotate-stream-both: journal

State: working (CI diagnostics)
Quest: .campaign/detent/quests/hunt-rotate-stream-both.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2026-12-27: target confirmed on main: all three CI failures show the same signature, "Bulk links host 1 4, host 2 3" with a failed or dead link (job logs 161160487387 asan, 161141769062 tsan, 161109320313 tsan; the run ids in the prompt are runs). Hypothesis H1 (from links.h): host 2's dial L2 is accepted by host 1, while host 2's adopt of host 1's later dial L1 sees L2 still `offered` (its reply unread) and wins the tie-break (1 < 2), clearing `offered`; host 2's offer then refuses host 1's accepting reply (`now.offered != link`, links.h offer) and aborts L2, which host 1 had started and counted: host 1 one link more, and a failed link. Experiment 1: DIAG commit with a link lifecycle trace (consensus quest branch, diag.yml: stream-both 30x alone and 30x loaded, ASan and TSan).

## Next

1. Read the diag run's trace of a failing run; confirm or refute H1.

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
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

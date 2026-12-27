# journal-delete-tail: journal

State: waiting on jobs 261226-224642-441cce 261226-224715-3739a8
Quest: .campaign/detent/quests/journal-delete-tail.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2026-12-26: confirm the tail at main (journal:d24d2f7) with exclusive 261226-224642-441cce (stock bench, full, head/pre/head2 x5 rounds, pre = journal:1c7dab5; scripts in Detent/.scratch/detent/journal-delete-tail/confirm.sh). Queued exp1 at once: strict 261226-224715-3739a8 traces every sync syscall (fsync/F_FULLFSYNC/F_BARRIERFSYNC, file, duration) of each delete via PosixIO::replace_sync_calls (probe.sh, delete_probe.cc overlaid on the bench in a copy). Hypothesis 1: slow deletes make more full syncs than fast ones (e.g. turn-log work in forget), not slower ones.

## Next

1. Read 441cce: tail present at main? If not, report and stop.
2. Read 3739a8: compare the sync lists of slow (>130 ms) and fast deletes.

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

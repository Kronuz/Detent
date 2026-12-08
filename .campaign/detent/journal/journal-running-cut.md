# journal-running-cut: journal

State: working
Quest: .campaign/detent/quests/journal-running-cut.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

T1: reproduce the reviewer's running-cut (k 0, coin end, seeds 3, 4, 5 at strata:a6e6973b) with a
dump of the turn log at the cut: a scratch branch `scratch/running-cut-dump` of journal (not the
quest branch) prints, under `JOURNAL_DUMP=1`, each staged turn, each ordering point and device
flush, and the recovered items when recovery finds damage. Scripts in the worktree's
`.scratch/detent/journal-running-cut/`.

Hypothesis (unconfirmed): in plain mode a turn's barrier is `fsync`, which neither flushes nor
orders on macOS, so two turns written after the last ordering point can persist out of order
(a later turn's sector new, an earlier one's old); recovery's rule 6 (turn-log-damage.md) reads
that as damage and bounds, then loses, the group, though its records through the last device
flush were durable.

## Next

1. Read the dump; write A1 (record-order.md) with the cut point and the missing ordering point.
2. Decide where the fix lives (journal, or completion's plain `sync_data` call); stop if it is
   outside journal's file set or changes a format.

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

# journal-running-cut: journal

State: working
Quest: .campaign/detent/quests/journal-running-cut.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

T1 diagnosed (A1 written, journal:331ca11, record-order.md "L1: a turn and the next, in plain
mode"). Reproduced: 261208-112537-3eec46 (strata:a6e6973b, journal by --ref at the dump branch
`scratch/running-cut-dump` 599f5b7) shows k 0 coin seeds 3, 4, 5 lost, 3 FAIL of 216. The cut keeps
turn 18's sector 4 over turn 16's sector 3 (both after the checkpoint record's ordering point, no
ordering point between them); rule 6 reads turn 16 incomplete before complete turns as damage;
block 1's manifest names group 5 through 17, so group 5 is bounded at 17 and lost, durable
through 15.

Now: journal-side reproduction `journal_turn_log_power_flushed` (journal:df3b706) at the head,
job 261208-113114-a833dc (expected to fail), and the experiment `scratch/running-cut-ordered`
(7a61a21: an ordering point after every turn's barrier, mode-blind) job 261208-113117-dc8a90
(does ordering every turn close the whole class?).

## Next

1. Read both jobs; if ordering every turn closes the class, put the fix choice to the lead (the
   cheap place is completion's plain `sync_data`, outside this file set).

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

# journal-record-order: journal

State: working
Quest: .campaign/detent/quests/journal-record-order.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

A1 table committed (journal:dcedf1f, docs/mechanisms/record-order.md): unsafe rows T1-T10
(table and layout commits, plain), T13 (open after a kill, both modes: N1), L3 (checkpoint
record before its artifacts), L5 (segment release), L6/O2 (artifact reclamation), O1 (owned
manifest). Now: test/record_order_test.cc, one plain+full sweep per unsafe row, then the
fixes F1-F7 the table names, one commit each, each with a mutant commit for --fails-without.

## Next

1. Write record_order_test sweeps; probe them at journal:dcedf1f (expected to fail).
2. Fixes, one commit each; mutants via commit-tree (no branch).
3. Jobs: A2 per row (plain+full) + fails-without per row; A3 strata sweep; A4 suite/TSan/CI via
   campaign verify, strict benches before/after.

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

1. The table counts a removal of what a record supersedes as the record's row (L5, L6, O2,
   T13): the cut there leaves the older record naming a missing file, the quest's class.
2. No design-check stop for the table: the fixes extend the delete's ordered commit (D2) to
   every commit and add ordering points at existing sites; no new state machine.

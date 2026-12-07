# journal-record-order: journal

State: waiting on jobs 261207-145850-a6db3e 261207-145858-09b2a6 261207-150934-8fadc1 261207-150936-770d7c
Quest: .campaign/detent/quests/journal-record-order.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Code round 1 committed: table journal:dcedf1f; test journal:aad3de8 (record_order_test, 16
cases x plain/full); fixes F1 c49ac00 (every table commit ordered, Host::Order gone), F2 5aa67e7
(layout replace ordered), F6 f5d6763 (open begins with an ordering point, N1), F3 08d2242
(TurnBarrier: a publication's turn orders before its write), F4 ccd6fad (ordering point before
every segment release), F5 1061207 (reclaim orders before its first removal), F7 f93bd33 (owned
manifest OrderFiles before rename); docs+bench 5c2b2e5. A4 before commit 22530b0 (main + bench,
ref refs/mutants/journal-record-order/a4-before).
Probes: 261207-145850-a6db3e (head), 261207-145858-09b2a6 (aad3de8, before fixes); A4 before
bench (strict, plain, at 22530b0): 261207-150934-8fadc1, 261207-150936-770d7c. Queue was 38
deep at 15:09; mutant script .scratch/detent/journal-record-order/mutants.sh, case->fix map
cases.txt there.

## Next

1. Read both probes; fix the test or code until the head passes and the before probe fails
   per row.
2. Mutant commits (head minus one fix each, refs/mutants/journal-record-order/F<n>), then
   fails-without jobs per row (plain; open_killed also full).
3. A2 jobs at head (each case, both modes); A3 strata 9748b770 crash seed=1-41 plain and
   close-cut 16 with --ref journal; A4 campaign verify + strict benches before/after; CHANGELOG.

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

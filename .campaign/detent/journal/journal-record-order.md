# journal-record-order: journal

State: ready for review at a257e79 (proof jobs queued behind probe 261207-155422-4dc4e4)
Quest: .campaign/detent/quests/journal-record-order.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Code round 1: table journal:dcedf1f; test journal:aad3de8 (record_order_test, 16 cases x
plain/full); fixes F1 c49ac00 (every table commit ordered, Host::Order gone), F2 5aa67e7
(layout replace ordered), F6 f5d6763 (open begins with an ordering point, N1), F3 08d2242
(a checkpoint publication's turn orders before its write), F4 ccd6fad (ordering point before
every segment release), F5 1061207 (reclaim orders before its first removal), F7 f93bd33 (owned
manifest OrderFiles before rename); docs+bench 5c2b2e5; build fix journal:575f6d5 (F3's enum
took the name of class TurnBarrier: renamed TurnOrder). A4 before commit 22530b0 (main + bench,
ref refs/mutants/journal-record-order/a4-before).
Harness fix journal:a257e79: before-fix probe 261207-145858-09b2a6 (aad3de8, exit 1, 1,763
failures) showed bounds/lose never built their base (searched the whole 3,000-byte batch across
block headers) and layout_new/transition (full, cuts 19-21 / 13-15) refused a new group
recovered created and empty, a legitimate state. Every other plain case failed at cuts past its
operation's first commit; open_killed failed at kill 7 in both modes (N1).
Probe 261207-145850-a6db3e failed to build (the TurnBarrier name clash, 4 errors, all in
turn_driver.h). Head probe 261207-155422-4dc4e4 (a257e79; 17c168 at 575f6d5 cancelled). A4 before (strict, plain, 22530b0):
261207-150934-8fadc1, 261207-150936-770d7c: close median 0.435/0.467 ms, checkpoint
0.758/0.834, reclaim 0.585/0.648, create 0.530/0.566.
Mutants: .scratch/detent/journal-record-order/mutants.sh (F3's by hand: the rename touches its
lines), case->fix map cases.txt there.

## Next

1. Read both probes; fix the test or code until the head passes and the before probe fails
   per row.
2. Mutant commits (head minus one fix each, refs/mutants/journal-record-order/F<n>), then
   fails-without jobs per row (plain; open_killed also full).
3. State ready for review; A2 at head, A3 strata 9748b770 `group_refound_test crash
   seed=1-41 plain` and `close-cut 16` with `--ref journal=/Users/kronuz/code/Kronuz/journal@<head>`
   (`-DFETCHCONTENT_SOURCE_DIR_JOURNAL=$JOB_REF_JOURNAL`); A4 campaign verify + strict after
   benches; CHANGELOG with A4's cost.

## For the reviewer: Host::Order is gone

The quest routes the ordering through `Host::Order` (D2 of journal-delete-power-atomic). F1
removes it instead: the table (A1) marks every table commit unsafe in plain mode (T3-T10), and
the delete's two commits (T11) were already ordered, so every caller would pass
`Order::ordered`. An enum with one value used everywhere is a second path that only invites a
new unordered caller; `commit` now has one shape, ordered. The delete keeps its first device
flush (host.h `delete_group`): it covers the slot's earlier unflushed commits that predate this
quest's ordering, and A4 does not measure it redundant. A4's cost of ordering every commit is the
close row (and create, which commits a create): before/after medians in record-order.md.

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
3. A new group may recover created and empty in layout_new and transition (its create is its
   own record; the batch after it was never acknowledged at any cut that leaves it out).
4. Mutants are head minus one fix's include/ diff (mutants.sh); F3's is one line by hand
   (the checkpoint publication's order `none`), since journal:575f6d5 renamed its lines.

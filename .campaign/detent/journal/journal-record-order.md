# journal-record-order: journal

State: fixing R1-R6 (durability review, fix round 1 of 2): code at journal:51d436c, probe 261207-170922-c11644 (build and whole suite)
Quest: .campaign/detent/quests/journal-record-order.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Fix round 1 (review .campaign/detent/reviews/journal-record-order-durability.md, Detent:17f24613).
Round-0 jobs at a257e79 superseded and cancelled (17 fails-without, 2 A3); its A4 after benches
failed to run (exit 125, slot moved).

Fix commits (journal):
- R4 journal:3a2b81c: every table commit and replace_file end with sync_directory() after the
  post-rename ordering point (the contract's ordering point is not durable). Same commit, R6's
  fault hooks: RecordingIO forwards order_files_and_directory (sync_fails arms the post-rename
  sync), split_orphan faults the 2nd directory call, sync_seam counts orders (2 per commit, 1 dir sync).
- R1 journal:08893ef: TurnLog orders the segment of the newest epoch's last item read before its
  open record (L7).
- R2 journal:3fd7b29: a checkpoint record's turn is ordered, staged or sealed (`turn_order` in
  the driver); enqueue_turn asks only `flushed` for a founding (L8; F3's rule moved here).
- R5 journal:a99092d: owned create reserves nothing; manifest rename is the commit point; a
  directory without `manifest` takes a create over leftovers (lock, data file); journal_test's
  initialization_failures pins both sides.
- R3+tests journal:ca62b69: sweeps count acked steps (held(): full = acked or in-flight state,
  plain = prefix); cases killed_checkpoint, killed_reclaim, sealed, staged, owned_create;
  shared_store split into _sync and _tasks CTest entries (R6 ASan timeout).
- Docs journal:51d436c: rows L7, L8, O1's create, order 4; the delete's ordering points (msg-1).

## Next

1. Read probe 261207-170922-c11644 whole (grep FAIL); fix what fails.
2. Mutants at the head (scratch mutants.sh; F1, F2 and F3/R2 by hand, their lines moved) and A2
   fails-without per row; A2 head job (every case both modes, --for A2).
3. A3 strata 9748b770 seeds 1-41 plain and close-cut 16 with --ref journal=...@head.
4. A4: after benches (strict, plain x2, full x1; before full at 22530b0), Cost section in
   record-order.md and CHANGELOG (draft scratch changelog.md).
5. State "ready for review at <sha>", campaign verify; push the branch.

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

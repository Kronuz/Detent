# journal-record-order: journal

State: waiting on jobs 261207-175802-778efb 261207-181009-777c40 261207-181404-0f06db 261207-181251-321206 261207-181256-760a42 261207-181332-0daa62 261207-181337-e3f3d0 261207-181342-d4e046 261207-181347-1847a1 and the 29 A2 fails-without jobs below (ready for review at journal:8ffd0ea)
Quest: .campaign/detent/quests/journal-record-order.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Fix round 1 (review .campaign/detent/reviews/journal-record-order-durability.md, Detent:17f24613).
Round-0 jobs at a257e79 superseded and cancelled (17 fails-without, 2 A3); its A4 after benches
failed to run (exit 125, slot moved: benches now run --fresh).

Fix commits (journal):
- R4 journal:3a2b81c: every table commit and replace_file end with sync_directory() after the
  post-rename ordering point. Same commit, R6's fault hooks: RecordingIO forwards
  order_files_and_directory (sync_fails arms the post-rename sync), split_orphan faults the 2nd
  directory call, sync_seam counts orders (2 per commit, 1 directory sync).
- R1 journal:08893ef: TurnLog orders the segment of the newest epoch's last item before its open
  record (L7).
- R2 journal:3fd7b29: a checkpoint record's turn is ordered, staged or sealed (`turn_order`);
  enqueue_turn asks only `flushed` for a founding (L8; F3's rule moved here).
- R5 journal:a99092d + journal:8ffd0ea: owned create reserves nothing, the manifest rename commits
  it; a directory without `manifest` takes a create over leftovers (Journal::create_leftover:
  lock, data file, pending manifests; Store admits them).
- R3 and cases journal:ca62b69: sweeps count acked steps (held(): full = acked or in-flight
  state, plain = prefix); cases killed_checkpoint, killed_reclaim, sealed, staged, owned_create;
  journal_shared_store split into _sync and _tasks (R6, ASan timeout).
- Docs journal:51d436c: rows L7, L8, O1's create, order 4; the delete's ordering points (msg-1).

Probe 261207-170922-c11644 (51d436c, whole suite, Release): 173 of 175 pass (sync_seam,
close_in_doubt, split_orphan, shared_store_sync 22 s and _tasks 24 s, every new case); only
owned_create failed: Store::create refused the leftovers ("bootstrap requires an empty
directory"), fixed in journal:8ffd0ea; probe 261207-175802-778efb checks it.

Mutants at 8ffd0ea (refs/mutants/journal-record-order/NAME): F1, F2, F3 by hand
(scratch hand_mutant.py, F*.json: their lines moved); F4-F7, R1, R4 by mutants.sh; R5 reverts
both R5 commits.

## Next

1. Read every job whole (grep FAIL, never tail): probe 261207-175802-778efb; A2 head
   261207-181009-777c40; fails-without below; A3 261207-181251-321206 (crash seed=1-41 plain),
   261207-181256-760a42 (close-cut 16); suite 261207-181404-0f06db; A4 after plain
   261207-181332-0daa62, 261207-181337-e3f3d0, after full 261207-181342-d4e046, before full
   261207-181347-1847a1 (before plain: 261207-150934-8fadc1, 261207-150936-770d7c). CI: pushed at 8ffd0ea.
2. Cost section in record-order.md and the CHANGELOG entry (scratch changelog.md); docs-only commit, push.
3. Paste `campaign brief`'s Evidence table.

A2 fails-without (mutant, case, mode, row, job; each --after the head job): F2 layout_new plain T1 261207-181021-694ac1; F2 layout_repartition plain T2 261207-181026-397842; F1 close plain T3 261207-181032-df39ee; F1 commit_closes plain T4 261207-181038-2d8200; F1 park plain T5 261207-181043-9c4b6e; F1 transition plain T6 261207-181048-df9078; F1 block plain T7 261207-181053-7ccb49; F1 bounds plain T8 261207-181058-afe2ac; F1 lose plain T9-T10 261207-181103-026181; F6 open_killed plain T13 261207-181108-a1a361; F6 open_killed full T13 261207-181113-c20169; F3 checkpoint plain L3 261207-181118-471f73; F3 block plain L3 261207-181122-2dbcb2; F3 sealed plain L8 261207-181127-202df4; F3 staged plain L8 261207-181131-1630c3; F4 segment plain L5 261207-181136-8142b8; F5 reclaim plain L6 261207-181140-5794f9; F5 owned_reclaim plain O2 261207-181143-e8d2bb; F7 owned_append plain O1 261207-181147-cfb2bc; F7 owned_checkpoint plain O1 261207-181150-9f6332; R1 killed_checkpoint plain L7 261207-181153-fe4de5; R1 killed_checkpoint full L7 261207-181156-9524d6; R1 killed_reclaim plain L7 261207-181159-b0f676; R1 killed_reclaim full L7 261207-181202-8ef433; R4 close full T3-R4 261207-181206-45588b; R4 commit_closes full T4-R4 261207-181209-922754; R4 park full T5-R4 261207-181213-a8ac20; R5 owned_create plain O1-R5 261207-181217-242952; R5 owned_create full O1-R5 261207-181222-0c234a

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
5. R3's strict check holds in full mode only: plain mode keeps a prefix after a power loss
   (docs/mechanisms/sync-mode.md, "What survives"), so a plain group created and empty after its
   batch was acknowledged is a state the plain promise allows; in full it fails.
6. R4 by the review's option (a): every commit and replace_file end with sync_directory(), one
   more device flush per commit in full mode (A4 measures it). Options (b) (the contract states
   an ordering point durable in a durable mode) and (c) (narrow the promise) are the owner's.
7. R2: the turn driver raises every checkpoint record's turn to ordered (staged or sealed), no
   API change: strata's sealed index checkpoint is ordered with no strata change; batches pay
   nothing. A caller's files on another device are not ordered by it (`flushed` covers that).
8. R5 without `link`: the owner lock already excludes every other creator, so the scan for
   `manifest` and the rename under it are atomic to them; strata's IO wrappers (counted_io) do
   not forward the optional link. A directory without `manifest` is taken over (its lock, data
   file and pending manifests); journal_test's "creation cannot erase interrupted
   initialization" pin becomes its two sides (a manifest refuses; none takes over).
9. R6's ASan timeout: journal_shared_store split per driver (sync, tasks), no check changed;
   Release 28 s whole at a257e79, 22 s and 24 s split at 51d436c.

## Messages

- msg-1 (lead): answered in journal:51d436c: docs/mechanisms/record-order.md "The delete's
  ordering points, in order" lists the flush, each commit's two ordering points and directory
  sync, and the removals, with the faultfs op each counts as.


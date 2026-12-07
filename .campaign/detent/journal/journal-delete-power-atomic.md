# journal-delete-power-atomic: journal

State: waiting on jobs 4dff18 678cf5 9ee65b 01819e 0cc72b acccb3 2d8cee 910991 4d38ba 0450ed af25a4 3ab5cd 508e62 a357e9 a5e78d 2504e7 0fb335 fbd39b bdd0c8 e9dc87 5a94fe
Quest: .campaign/detent/quests/journal-delete-power-atomic.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 (worktree journal-wt/detent/journal-delete-power-atomic, from journal:13f7578): ordering
points in the delete's own table commits only (`Host::Order`), not in every commit.

- Cause: `Host::commit` syncs `.pending` with `sync_files`, then renames. In plain mode a sync only
  reaches the drive's cache, so a cut can keep the rename without the bytes: a torn shard loses
  every group of the slot (`lost`, entry incarnation 0). The delete's artifact removals can also
  reach the disk before its step-2 rename (whole group, missing artifacts).
- Why the earlier candidates broke strata two-disk (a9da74, 1b6497, logs read whole): both changed
  every commit, so the old group's close commit became an ordering point (or flush) that forces
  the close's checkpoint record at 7 (term 2) durable while strata's index commit at 7 is not yet
  flushed (strata flushes the index device only at its marker). Journal cuts 28-32 are the close
  commit, index cuts 12-16 the marker before its flush. The delete runs after the marker's flush,
  so ordering only the delete's commits never forces the journal ahead of an unflushed index.
- Fix: step 2's commit `Order::around` (order_files_and_directory before the renames, and in place
  of the directory sync after them when artifacts follow), step 4's and the open's finishing
  commit (`mark_lost`, when it holds a deleted entry) `Order::before`.
- Tests: host_delete `crash_plain`, `crash_finish_plain` (new; 10 draws per cut); store_found
  `delete_tear` flips.

Commits: journal:1c7dab5 (plain tests WILL_FAIL, journal_delete_bench in test/), journal:226ccee
(the fix). Local run at the fix: crash_plain 19 cuts x 10 draws per kind, 137 whole, 63 gone, 0
failures; crash_finish_plain 0 failures; full crash/crash_finish/refused 0; delete_tear 0.

Round 1 jobs (journal at 226ccee unless named; strata at strata:55d559d8):
- A1: 261207-033909-4dff18 (crash_plain), -033911-678cf5 (crash_finish_plain), -033913-9ee65b
  (store_found delete_tear), -033928-2d8cee (strata crash plain power equal, one and two disks).
- A2: -033916-01819e (fails-without: crash_plain at 1c7dab5; locally it fails at cut 5 of 17 with
  status 3, lost), -033918-0cc72b (full crash, crash_finish, refused), -033920-acccb3
  (store_found power, power_one), strata -033950-910991 (plain power distinct), -034014-4d38ba
  (plain kill), -034017-0450ed (full power), -034019-af25a4 (full kill).
- A3 (strict, 50 deletes): after 226ccee -034028-508e62, -034032-a357e9, -034036-a5e78d,
  -034040-2504e7; before 1c7dab5 (slot dpa-before, off the quest so they are not superseded)
  -034053-0fb335, -034055-fbd39b, -034058-bdd0c8, -034100-e9dc87.
- A4: suite -034042-3ab5cd; CI on the pushed branch.
- Probe: -033939-5a94fe, strata crash plain power equal with journal at 13f7578 (main), expected
  to fail with the delete's tear.
- Cancelled, misquoted filters (one argument): -033930-943e9a, -033933-f6b0f0, -033935-1b60ec,
  -033937-2d6a3d. Superseded before arms: -034027-99b8ac, -034030-b15d35, -034034-ba4703,
  -034038-6644dd.

## Next

1. Read the jobs whole; fill A3's Cost in host-delete.md and the CHANGELOG, and group-lifetime's
   power table (mutation counts changed: 45 and 54 for plain equal alone) from acccb3's output.
2. Round evidence: A1 tests, A2 fails-without at the test commit, A1b strata `crash plain power
   equal` (and full/kill) pinned at the fix, A3 delete bench strict before/after, A4 verify.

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

1. Xapiand's journal-delete-released (journal:cf2bebb) is an ancestor of journal:13f7578, already
   on journal main: no overlap left, no message sent.
2. Scope: order only the delete's commits (steps 2 and 4) and the open's commit finishing a
   recorded delete, not every `Host::commit` (review N5). Ordering every commit orders the close's
   commit too, which is what broke strata two-disk (a9da74, 1b6497).
3. Order enum on `Host::commit`, per call, not per-slot state like `founding_`: only the delete's
   own commits and `mark_lost`'s finishing commit (when it holds a deleted entry) pass it.
   `around` replaces step 2's directory sync with an ordering point only when artifacts follow;
   step 3's or step 4's directory sync makes the rename durable before the delete returns, so
   full mode pays no extra flush.
4. `journal_delete_bench` lives in test/delete_bench.cc: bench/ is outside the file set.
5. failed_commit now fails the second sync_directory-kind op (faultfs counts an ordering point as
   one), which is the one after the rename, as the case describes.
6. Not measured, for the lead: at journal main a plain cut may still keep the close's checkpoint
   record without strata's unflushed index commit at P_b (faultfs drops or keeps unordered pushes
   by coin; strata sweeps one draw, seed 1). If so, strata's D3 needs an index flush before the
   close; that is strata's, not this quest's. A probe needs strata's crash seed varied.

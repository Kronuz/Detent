# journal-delete-power-atomic: journal

State: ready for review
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

## Next

1. Round evidence: A1 tests, A2 fails-without at the test commit, A1b strata `crash plain power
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

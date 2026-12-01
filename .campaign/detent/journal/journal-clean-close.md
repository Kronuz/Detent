# journal-clean-close: journal

State: waiting on jobs 261201-125828-ae022c
Quest: .campaign/detent/quests/journal-clean-close.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 code committed at journal:a04d2bc (pushed) (journal.h, host.h, store.h; host_test cases; sync_seam
commit_closes; mutants; docs/mechanisms/clean-close.md; CHANGELOG). Job 261201-125828-ae022c (queued; 261201-125414-61eca0 superseded, cancelled): Debug build
plus the targeted ctest (first compile of the change).

## Next

1. Read 261201-125828-ae022c; fix compile/test failures.
2. Push the branch; submit the 9 quest mutants (test/mutants.py, job passes iff killed), ASan and TSan
   builds of the suite, `campaign verify journal-clean-close --for A6`.
3. Fill Evidence; ready for review.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When ready for review: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

1. The closed hard state is opaque bytes (bound 64): the journal cannot read the bundle's hard state, so the
   later-wins merge is the consumer's (consensus); the journal's part is that every recovery path (table,
   restaged log record, new process, kill after reopen) hands the record's closed state back in `Frontier::closed`.
2. The frontier's `base_sequence` is unchanged by a superseding close (consensus's bundle checks its storage
   sequence against it); the record says `sequence > base_sequence` with a closed state, and the table entry's
   base (the host's record sequence) moves to the last record, so the log forgets the superseded batches.
3. `Frontier::closed` travels: a reopen restages it, later checkpoints carry it (harmless under later-wins).
   A close with no closed state still needs a checkpoint covering every batch.
4. Every manifest carries the field (owned journals too: one encoding), magics KRNZJMC1/KRNZJMC2; owned
   manifests grow 4 bytes (completion_test's byte pin 52 -> 56).
5. Loss cannot reach a staged group (bounds are set only at the host's open; a bounded group's recover loses
   it), so `Host::lose` withdraws nothing; the doc's table says so.
6. commit_closes skips a staged group whose log moved past the close (staged, sealed, or sequence beyond the
   record's): a sealer left registered across the window would otherwise have an acknowledged record
   forgotten. Test staged_sealed, mutant commit-ignores-moved-log. `>` (not `!=`) so a delete's forget
   (sequence 0) is not masked: the delete's own withdraw stays testable (mutant delete-keeps-staged).
7. commit_closes is host-wide (one commit for every loop), called with no loop running on a thread owning the
   loops (adopt_loop), per the design's "the pool calls it once after finish()".
8. Pre-existing: 12 mutants in test/mutants.py no longer match their source at main (wake-ignores-claim,
   open-skips-mark, group-blind-names, reopen-from-log, damaged-keeps-absent, close-forgets-first,
   update-keeps-change, close-restores-open, recover-twice-from-table, create-with-block, split-keeps-parent,
   missing-shard-stale); outside this quest, reported to the lead, not fixed.

## Contracts

Provides journal:close (consumed by consensus-lazy-noop-close):
- `Store::close(std::string_view closed = {}, Close mode = Close::now)`; `enum class Close { now, deferred }`
  (host.h). Non-empty `closed` (<= `Journal::maximum_closed` = 64 bytes) supersedes the batches after the
  checkpoint; empty needs sequence == base_sequence.
- `Frontier::closed` (std::string): returned by `Store::recover` on every path and visible to the restore
  callback; base_sequence stays the bundle's, sequence counts the superseded batches. The consumer merges
  later-wins after recover returns (no restore call for a group with no checkpoint).
- `Host::commit_closes() -> std::size_t`, `Host::staged_close(group)`, `Host::close_group(..., Close)`.
- Manifest format KRNZJMC1/KRNZJMC2, field required.

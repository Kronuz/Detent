# consensus-create-from-capture: journal

State: blocked on journal-store-found (journal API)
Quest: .campaign/detent/quests/consensus-create-from-capture.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Nothing: stopped at the design step. No consensus code written; branch at consensus:82cd14e.

## Next

1. Wait for journal-store-found (lead chose option A, now that quest). Once it lands and consensus
   is repinned to it, build `Driver::create_from_capture` over it (plan below), then A1-A5.

## Blocked on

journal-store-found (lead ruled option A, msg from the lead 2026-12-01). A2 (absent or whole) cannot hold over journal's public API at consensus's pin
(journal:cf2bebb), which is outside this quest's file set.

Why. A group's artifacts can be written only through a ready shared Store, and the only way to
ready one for a new group, `Store::create`, stages the group's first record at once: a v1
checkpoint record with no artifacts (journal:cf2bebb `include/journal/journal.h:569-578`;
`prepare_artifact` needs `available()`, journal.h:169, 649; `ArtifactBuilder`'s constructors are
private, artifact.h:296-302). `TurnDriver::stage` wakes `run()` (turn_driver.h:275), which writes
it in the next turn, while the artifacts are still being written by async IO. A cut after that
turn and before the checkpoint record's turn reopens the group `stored` with only that record,
which `Worker::recover` opens as a fresh group at base 0, term 0 (consensus worker.h:175-179):
strata's open (refound.md rule 3/4) then serves an empty group. Partial, and indistinguishable
from a plain `create` cut at the same point.

Options:

- **A (recommended): a journal ask, "found".** A shared Store that takes a new incarnation's
  hold and table entry (`create_group`) and readies for artifacts *without* staging a first
  record; its first publication stages the group's first record, a checkpoint record covering a
  caller-chosen batch sequence (TurnLog already admits "a new group's first record as a checkpoint
  at any sequence", turn-seal.md). One record is the commit point: a cut before its turn leaves an
  open entry with no record, status `none` (the "first turn never durable" path), and the next
  `create_group` removes the orphaned artifacts (host.h `remove_artifacts`); after it, whole. Small
  (journal.h create_shared plus a flag; host.h untouched), and a journal quest with its own crash
  test. Consensus then passes sequence 1 so its bundle keeps `storage_sequence >= 1`, unchanged.
- **B: consensus only, one synchronous section.** `Store::create`, synchronous artifact writes
  (`begin_artifact`/`write_chunk`/`finish_artifact`, blocking file and directory syncs on the
  loop), then `begin_publication`, so the first record and the checkpoint record sit together in
  `pending_`. One turn carries both only if nothing staged ahead of them pushes the pending set past
  `whole_room` (turn_driver.h:506 takes a fitting prefix otherwise), so the founding must wait for
  `turns_.idle()`, which a loaded loop may not reach; it also needs consensus to accept a
  checkpoint at storage sequence 0 (checkpoint.h:39, 84; storage.h Recovery). Not recommended:
  blocking IO on the loop, an unbounded wait, and atomicity resting on the turn driver's internal
  take rule.
- **C: refuse at recovery.** A distinct initialization record marks a founding in progress, and
  recover of a group holding only it fails with a named error. Changes strata's open rule 3 (it
  sees `stored`, not `none`) and so the contract; not recommended.

Plan once A exists (for the next contributor): Worker::create_from_capture readies the found
Store; writes the application artifact from the capture's chunks and the bundle from a
RecoveredState {configuration and founding membership from the options as `create` does, base
(through, capture term), hard {term, no vote, commit through}, no entries, epoch 0}; publishes;
the Driver call completes when the record's turn is durable, the group open and unstarted, as
`create` leaves it. Refusals before anything is written: host status not `none`, term below the
capture's, token requested.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | <no evidence yet> |
| A2 | <no evidence yet> |
| A3 | <no evidence yet> |
| A4 | <no evidence yet> |
| A5 | <no evidence yet> |

## Result

None yet.

## Rulings I made

- Consensus stays pinned at journal:cf2bebb; journal main's newer close work (journal:4034e83,
  0163834: staged closes, closed hard state in the manifest) offers no founding path either.

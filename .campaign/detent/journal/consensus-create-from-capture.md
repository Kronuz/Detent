# consensus-create-from-capture: journal

State: waiting on jobs 261201-230820-12cf51 261201-230824-11497b 261201-230826-40de43 261201-230830-893e56 261201-230837-8397eb
Quest: .campaign/detent/quests/consensus-create-from-capture.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 code done at consensus:4dedd18 (branch quest/detent/consensus-create-from-capture):
consensus:f8c5382 moves the pins, consensus:fd4dd95 adds the call, test, mutant and docs,
consensus:4dedd18 retunes worker_test's scarce pools for the pin.

## Next

1. Wait for the round's jobs and CI at consensus:4dedd18 (pushed); then the durability and
   correctness reviews (the lead launches them).

## Blocked on

Lead, file set: consensus:fd4dd95 adds one entry (`found-by-create`, 7 lines) to
`test/driver_mutants.py`, outside the quest's file set (`test/*.cc`, `test/*.h`). It is the
repository's one place for Driver/Worker mutants, which the CMake mutant hook applies; the A2
fails-without needs it. Options: (a, recommended) add `test/driver_mutants.py` to the file set;
(b) a one-off mutant applied by sed in the job's build command, outside the repo's mutant list.
The earlier block (journal-store-found) landed at journal:dbd0dc4.

## Design (round 1)

- `Worker::create_from_capture(identity, CaptureMetadata, term)`: refusals first (not shared,
  joiner, no boundary, term below the capture's), a validation Core, then `Store::found(identity,
  1)`. The founding runs in `turn()` past the generic census/initialization steps
  (`founding_step`): reserve the replacement, the application chunks (the Driver offers them as
  `checkpoint` does, on the open waiter), the bundle (`encode_checkpoint` of the founded state,
  one chunk), publication at sequence 1; at its turn barrier `founded()` builds the Core and sets
  `published_`. The Driver then admits Tick + Start and completes the open waiter, as `create`.
- `Driver::create_from_capture`: `exists` when the row is opened or `host.status != none`.
- Abandon (cancel or capture throw before publication starts): Worker fences, the Driver sets
  `fence_seen` (no Sink Fenced, no Gone, as the Recover gate); `close_store` skips an unpublished
  founding, so the Store's end releases the entry: status none after close.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | job 261201-230820-12cf51 (`driver_found_test found`) |
| A2 | job 261201-230824-11497b (`driver_found_test cut`); fails-without 261201-230830-893e56 (mutant `found-by-create`) |
| A3 | job 261201-230826-40de43 (`driver_found_test refused` and `abandoned`) |
| A4 | [artifact] consensus:fd4dd95 docs/DRIVER.md "Create from a capture" (call, durable order, crash outcomes, refusals, early ends), contract and D8 table rows; CHANGELOG.md 2026-12-01 Added line |
| A5 | suite job 261201-230837-8397eb; TSan, ASan and the Linux matrix in CI at consensus:4dedd18 (pushed) |

Local iteration at consensus:fd4dd95 (not evidence): `driver_found_test found` 63 checks,
`refused` 32, `abandoned` 44, `cut` 24 operations x 18 = 432 cuts, 422 absent, 10 whole, 0
failures; mutant `found-by-create`: `cut` fails (a cut at operation 8 reopens base 0, term 0),
`found` passes.

## Result

None yet.

## Rulings I made

- Pins: journal dbd0dc4 (Store::found), completion 9ca83cc and faultlab 0d1d33d, journal's own
  pins at dbd0dc4 (FetchContent takes the first declaration, so consensus's must match journal's).
  The pin grows each journal manifest by 4 bytes (closed hard state length), so worker_test
  partial_control_pack's exact pools move from {1343 hard, 1179 control} to {1359, 1191}, the
  least where its four conditions hold (scratch probe over both; consensus:4dedd18). Local suite
  at consensus:fd4dd95 + that fix: 197/197.
  Completion's IO gained `flush_device`: the test IO wrappers in driver_close_test and
  worker_test forward it. Reactor stays at d28e5e0 (it pins no completion or journal).
- Founding storage sequence is 1, so the bundle keeps storage_sequence >= 1 and the first batch
  is 2, as after a created group's founding record.
- The capture's size is unknown ahead (the contract has no cap): the application artifact's cap
  is what the Store's replacement pool funds after its census, capped at the artifact limit; a
  pool below the checkpoint floor fails with `checkpoint_exceeds_pool`.
- A3's "cancelled token" is a token cancelled before the call: nothing on disk. A cancel or a
  capture throw mid-founding (before the publication starts) leaves the group absent once the row
  closes, its orphaned artifacts removed by the id's next found/create/leave
  (`driver_found_test abandoned`); after the publication starts the founding finishes, as D8's
  checkpoint row.
- A joiner configuration (no voters) is refused: a joiner learns its membership from a leader and
  founds nothing.
- create_from_capture on a row this Driver already opened fails `exists` (create would wait for
  it): the capture would otherwise be ignored.
- The A2 mutant is the lead's "uses create": `found-by-create` replaces `Store::found` with
  `Store::create` plus the typed initialization record, so the uncut founding still works and only
  a cut tells.

# consensus-journal-pin: consensus runs on journal-record-order's journal

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
is in `state.json`: `campaign status consensus-journal-pin`.

## Outcome

consensus pins journal at a2f10bf. Moving the pin to journal:518a209 (journal-delete-power-atomic)
fails one test of 202: `consensus_driver_leave_past_commit`, job 261207-144206-8fb79c. Its fault
table names the delete's steps by position (`fl::op::sync_directory, 2` for "the unlinks' directory
sync"), and the delete now orders each split of its commits, so the second directory sync is a
commit's ordering point and the case faults the wrong step. journal-record-order changes the
delete's ordering again. After this quest consensus pins journal at journal-record-order's landing,
and each `past_commit` case faults the step it names.

## Acceptance criteria

- A1 consensus's `CMakeLists.txt` pins journal at journal-record-order's landed commit.
- A2 Each `past_commit` case checks that the step it names is the one its fault hit (by the
  faultfs operation trace or the failing call's path), so a shifted position fails the case by
  value instead of testing another step; a mutant that moves one fault's position is killed
  (--fails-without). The cases' checks themselves stay (D152).
- A3 The suite, TSan and CI pass at the new pin.

## Contracts

Consumes journal's Host delete (`journal:host`). No consensus API or format change.

## Decisions

- Lead: one pin move after journal-record-order instead of two, since that quest changes the same
  delete ordering; the parked pin commit is consensus branch `lead/journal-pin-518a209`. Then
  Detent's pins (journal and consensus) move together.

## May land early

None.

## Tasks

None; one contributor (implementation, economical tier, medium effort).

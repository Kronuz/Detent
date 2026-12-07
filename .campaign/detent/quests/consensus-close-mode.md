# consensus-close-mode: A deferred close reaches the Store with its mode, and a created never-written group closes

Risk: high (durability: the closed record and recovery from it). The lead writes this quest; contributors read it and never edit it. Its machine state (status, branch, checks, reviews) is in `state.json`: `campaign status consensus-close-mode`.

## Outcome

Asked by Xapiand's lead for clean-close (msg-836; Xapiand:16cec668f, docs/mechanisms/clean-close.md (b) "What the landed form leaves"). Two gaps in the landed lazy-NoOp/deferred-close form (consensus:b2c59c5):
1. The deferred close never reaches the Store with a mode: close_store calls store_.close(closed) with the default Close::now (worker.h:786), and Driver::close(id) (driver.h:489) takes none.
2. A group created in this process and never written is released, not closed (driver_close_test.cc:1387-1400, lazy_created_close): its initialization record follows the bare v1 checkpoint, so closes_over_ballot fails on log_sequence_; it never parks, and each new-process open adds a ballot batch.

After this quest Driver::close(id, Close mode) carries the mode to close_store; and a group whose initialization record is the options' own (encode_initialization(configuration_, founding()) == encode_initialization(configuration_), worker.h:807-813) closes over that record; the bootstrap branch accepts a closed record and merges frontier.closed into initial_state() (recovery already rebuilds the record for a bare checkpoint, worker.h:222-226). A founding override keeps the release.

## Acceptance criteria

- A1 Driver::close(id, mode) reaches store_.close with that mode, checked by value for each Close mode; the default stays Close::now.
- A2 A created, read-only group closes into the table and parks; a new process recovers its configuration from the options and its hard state from the record, and elects at T+1 (checked by value).
- A3 Mutants a test kills (`--fails-without`): the bootstrap ignores frontier.closed (re-elects at T); a founding override closes instead of releasing.
- A4 Each new-process open of a closed created group adds no ballot batch (count by value across three reopens).
- A5 [artifact] docs/mechanisms/lazy-noop.md (or the close mechanism note) states the close modes and the created-group close.
- A6 The suite and CI pass.

## Contracts

consensus Driver::close (consumed by Xapiand's strata group::close(mode), which follows on Xapiand's side, and by Detent).

## Decisions

Lead, 2026-12-06: taken for Xapiand (msg-836); sound in outline: closing over the initialization record only when it equals the options' own encoding keeps a founding override's state from being folded into a close it never wrote. Runs before the lazy follow-ups (they share include/consensus/**).

## May land early

Nothing.

## Tasks

One contributor: implementation, strong tier, high effort; one durability review.

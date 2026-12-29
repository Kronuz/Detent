# hunt-turndriver-trim: journal TurnDriver gives back its peak buffers as groups leave

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-turndriver-trim`.

## Outcome

Two hunt rows from journal-turnlog-shrink's reviews, one mechanism (what a loop keeps after its group count falls):
1. TurnDriver keeps `pending_`, `flight_`, `records_` and `order_` at their peak, about 1 MB per loop after a 4,096-record peak; nothing trims them as groups leave (design review F2; include/journal/turn_driver.h).
2. turn_log_test's `evict_trims_pools` allows 160 B per evicted group where one keeps 104 B (72 B `evicted_` node + 32 B Live); the 229,376 B slack at 4,096 groups would hide an untrimmed 196,608 B stage vector. Its bound becomes peak*104 + 4,096 (re-review F6). Tightening a bound is not loosening (D152).

TurnDriver trims the same way TurnLog's pools do (docs/mechanisms/turn-log-pools.md: the halving rule), with no allocation on a steady turn.

## Acceptance criteria

- A1 A test in test/turn_buffers_test.cc grows TurnDriver to a 4,096-record peak, lets the groups leave, and checks by value that the four containers' capacity falls to the trim rule's bound; it passes at the head.
- A2 The same test fails without the trim (a `--fails-without` job at a mutant commit under refs/mutants/hunt-turndriver-trim/).
- A3 evict_trims_pools checks peak*104 + 4,096 B and passes at the head; at a mutant that skips trimming one stage vector it fails (a `--fails-without` job).
- A4 A steady turn at a stable group count still allocates nothing (the existing allocation test, cited by its job).
- A5 [artifact] docs/mechanisms/turn-log-pools.md states TurnDriver's trim rule.
- A6 The suite check passes at the landed code.

## Contracts

None.

## Decisions

Lead: hunt.md rows 101 and 105, 2026-12-27. hunt-turnlog-docs needs this quest and documents the rest of TurnLog's costs after it.

## May land early

None.

## Tasks

None.

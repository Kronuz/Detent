# hunt-turnlog-docs: journal docs state TurnLog's real costs

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-turnlog-docs`.

## Outcome

Two hunt rows from journal-turnlog-shrink's re-review, both docs:
1. TurnLog keeps one descriptor per data segment, not "up to 4": forwarding lag held 26 open against main's 2 at retain 2 (job 261226-164552-cda49d `lag`). The lead's choice: restate the cost in the docs (no cap, no code change).
2. The warm-up exclusion omits regrowth after a halving (2 allocations once per halving), and the docs say TurnLog is one per host where it is one per loop (D2, N1).

Every journal doc sentence about TurnLog's descriptors, allocations and multiplicity says what the code does, with the numbers.

## Acceptance criteria

- A1 [artifact] The journal docs (docs/mechanisms/turn-log-pools.md and any other page that states it) give TurnLog's descriptor count as one per data segment, with the lag example's numbers.
- A2 [artifact] The warm-up exclusion names regrowth after a trim with its measured count (3 allocations on 2 turns per drop to a quarter at journal:24e38a3's quarter trim; the review's "2 per halving" predates it), checked against a job's output.
- A3 [artifact] No journal doc says TurnLog is one per host; each says one per loop.
- A4 The suite check passes at the landed code.

## Contracts

None.

## Decisions

Lead: hunt.md rows 117 and 118, 2026-12-27; restate, not cap (fastest, no behavior change). Needs hunt-turndriver-trim (it changes the same page).

## May land early

None.

## Tasks

None.

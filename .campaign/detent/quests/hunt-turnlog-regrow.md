# hunt-turnlog-regrow: TurnLog's buffer does not regrow on every k to 2k group oscillation

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-turnlog-regrow`.

## Outcome

journal's TurnLog keeps its byte buffer across a k <-> 2k group oscillation (a trim hysteresis, e.g. trim at a quarter, not a half), so a steady oscillation allocates nothing per join turn after warm-up, while a lasting drop still trims.

## Acceptance criteria

- A1 A test drives a k <-> 2k oscillation (1 steady 128 KiB group + 1 transient; 64 + 64) and checks bytes and allocations per join turn by value: at main 133,568 B and 8 allocations, 161,792 B at 64 + 64; after the fix 0 allocations per cycle after warm-up; a `--fails-without` job at main.
- A2 A lasting drop (2k to k held for N turns) still trims to within the documented bound: a test by value, and the existing evict_trims_pools and spare-ring tests pass unchanged.
- A3 A strict A/B job of the turn cost against main with an A/A spread shows no regression beyond the spread.
- A4 [artifact] The trim rule is stated in the docs: `docs/`: "quarter" or the chosen rule's wording, named in the journal.
- A5 The suite passes; CI is a deferred check.

## Contracts

journal's TurnLog: no API or on-disk change.

## Decisions

Lead: exploration batch from hunt.md, 2026-12-27.

## May land early

None.

## Tasks

None; one contributor. (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

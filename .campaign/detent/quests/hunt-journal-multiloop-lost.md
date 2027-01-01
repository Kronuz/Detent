# hunt-journal-multiloop-lost: The journal suite opens a multi-loop host with lost ids

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-journal-multiloop-lost`.

## Outcome

The journal suite has a test that opens a host with several loops where more than one loop loses a
group, and checks by value that every lost group reads lost and refuses writes across two reopens.
Today only the hunt-journal-lost-once reviewer's probe covers it (4 loops, two lose a group: 162
lost ids; job 270101-114742-e527ab, scripts in
`/Users/kronuz/code/Kronuz/Detent/.scratch/detent/review-hunt-journal-lost-once-durability/`).

## Acceptance criteria

- A1 The new test passes at the head and fails as a `--fails-without --commit` job at a mutant
  that skips settle_damage's mark for one loop only (or the `open-skips-mark` mutant, if it fails
  the new test on a loop other than the first), by a value check.
- A2 No other test changes (D152); the suite passes.
- A3 [ci] CI is green at the head.

## Contracts

Test only: no change under include/ or src/.

## Decisions

Lead, 2027-01-01: low risk, the lead reads the diff; no review.

## May land early

None.

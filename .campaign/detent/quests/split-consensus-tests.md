# split-consensus-tests: consensus's three large test suites split along their fixtures and scenarios

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status split-consensus-tests`.

## Outcome

groups_test (3,874 lines), worker_test (3,281) and consensus_test (2,150) are split per cpp-libraries docs/SPLITTING.md along their fixtures and scenarios, each cut a recognizable boundary, by moves only; split-consensus's docs/dev/splits.md records each verdict.

## Acceptance criteria

- A1 [artifact] Each of the three has a verdict with its boundaries: `docs/dev/splits.md`
- A2 The split moves code only: cpp-libraries tools/split_check.py with `--base` at the quest's base passes, warnings listed in the journal: a job
- A3 The suite runs the same test cases before and after (a job listing ctest -N at both commits) and passes, and CI passes

## Contracts

None.

## Decisions

Lead, 2026-12-26: split from split-consensus's round 1 (its Decisions 2).

## May land early

None.

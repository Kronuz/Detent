# hunt-snapshot-catchup: linux-tsan test_authority_snapshot_catchup: /v2/read never succeeds after the catch-up

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-snapshot-catchup`.

## Outcome

The hunt row's failure (main CI 49729882607 attempt 1, linux-tsan, test_multivoter.py:300: `/v2/read` never succeeds after the snapshot catch-up) is explained with file:line and, if the cause is the test's, fixed.

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A1 The cause, reproduced on demand at main or explained with file:line: a `--fails-without` job of the fixed test at the base, or the journal's file:line when no reproduction exists.
- A2 The fixed test passes repeatedly under the condition that reproduced it: a job tagged `--for A2`.
- A3 The suite passes: the suite check.
- A4 [ci] CI is green at the landed commit.

## Contracts

None.

## Decisions

D152: a test's check is never loosened. A cause in production code (src/detent_authority, held by rc5-operator-values) is reported, not fixed here.

## May land early

None.

## Tasks

None.

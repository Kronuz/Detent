# hunt-frames-service-invariant: test_authority_frames_service byte-for-byte failure at :389

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-frames-service-invariant`.

## Outcome

The hunt row's failure (test_authority_frames_service `invariant at 389`: the served frames body differs from `encode_session_frames` of the oracle, once in a full suite under load 160, job 261214-192632-93df7a) is explained with file:line and, if the cause is the test's or the service's, fixed so the body equals the oracle's under load.

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A1 The cause, reproduced on demand at main (a load or interleaving harness) or explained with file:line: a `--fails-without` job of the fixed test at the base, or the journal's file:line when no reproduction exists.
- A2 The fixed test passes repeatedly under the load that reproduced it (strict level, at most 30 minutes): a job tagged `--for A2`.
- A3 The suite passes: the suite check.
- A4 [ci] CI is green at the landed commit.

## Contracts

None.

## Decisions

D152: a test's check is never loosened; a fix that changes the frames body on the wire goes back to the lead first (a format change).

## May land early

Tests and internal code; nothing waits on a review.

## Tasks

None.

# hunt-publish-empty-list: consensus publish: an empty list and a bad name refuse by system_error

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-publish-empty-list`.

## Outcome

consensus transport `publish` (include/consensus/transport/admission_join.h:414-439) refuses an empty file list and a bad file name by `std::system_error` as its contract says, instead of crashing (SIGSEGV on an empty list) or throwing `std::invalid_argument`; no write leaves the directory in either case.

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A1 An empty list refuses with `std::system_error` and writes nothing; a bad name (empty, `.`, `..`, a slash, a NUL) refuses with `std::system_error` and writes nothing: tests in test/transport checking the exception type and the directory's contents, each with a `--fails-without` job at the current code, tagged `--for A1`.
- A2 The class is swept: every entry of the publish/stage path that validates caller input is listed in the journal with its error type, each matching the contract: the journal's table, tests tagged `--for A1`.
- A3 The suite passes: the suite check.
- A4 [ci] CI is green at the landed commit.
- A5 [artifact] CHANGELOG.md records the refusal change.

## Contracts

None.

## Decisions

D152: a test's check is never loosened. consensus-founding (landed consensus:e2f9550) made publish public; Xapiand's membership_root.cc uses it, so the contract's error type is what callers already catch.

## May land early

Tests and internal code; nothing waits on a review.

## Tasks

None.

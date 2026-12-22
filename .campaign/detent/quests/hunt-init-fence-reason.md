# hunt-init-fence-reason: Authority storage initialization keeps a fence's reason

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-init-fence-reason`.

## Outcome

Authority storage initialization keeps a Fenced outcome's reason: the init loop at src/detent_authority/service_runtime.cc:1036-1048 checks the fence before it discards network actions, so a fence already drained still reaches the startup error with its reason, as freebsd-storage-policy made replay and the leader wait do.

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A1 A fence drained during storage initialization fails startup naming its reason: a new test in tests/detent_authority, with a `--fails-without` job at the current order (the discard before the check), tagged `--for A1`.
- A2 The class is swept: every loop in service_runtime.cc that drains actions before a fence check is listed in the journal with file:line, and each such site has a test or is shown not to drop a reason: the journal's table, each test tagged `--for A1`.
- A3 The suite passes: the suite check.
- A4 [ci] CI is green at the landed commit.

## Contracts

None.

## Decisions

D152: a test's check is never loosened. Lead: the fix keeps the outcome's existing reason text; no new operator input or exit.

## May land early

Tests and internal code; nothing waits on a review.

## Tasks

None.

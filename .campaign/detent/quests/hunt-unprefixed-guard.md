# hunt-unprefixed-guard: test_unprefixed_api catches every unprefixed API spelling

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-unprefixed-guard`.

## Outcome

tests/docs/check_unprefixed.py catches every unprefixed API spelling the api-unprefixed review's probe (job 261216-142845-0896fb) showed it misses: paths built from pieces and `version` keys outside its two patterns, 10 of 12 spellings, while still passing on main's docs and sources.

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A1 Each of the 12 spellings from the probe is a committed fixture the check refuses, and main's tree still passes: a job running the check over the fixtures (each refused) and over the tree (passes), tagged `--for A1`.
- A2 The suite passes: the suite check.
- A3 [ci] CI is green at the landed commit.

## Contracts

None.

## Decisions

D152: never loosen a check. If the wider check finds a real unprefixed spelling on main, report it in the journal and to the lead; do not fix product code here.

## May land early

Tests and internal code.

## Tasks

None.

# hunt-authority-state-tests: test_state.cc's two uncalled tests run and check values

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-authority-state-tests`.

## Outcome

tests/detent_authority/test_state.cc's `concurrent_cas` and `registry_and_generation_limits` run as part of the suite and check values, or are removed with the reason in the journal when another test already checks the same values.

## Acceptance criteria

- A1 Each of the two functions is called by a registered test that checks values (not counts), or the journal names the existing test that checks the same values and the function is deleted: the suite job.
- A2 Each kept test fails at a mutant of the behavior it checks: a `--fails-without` job per test.

## Contracts

None.

## Decisions

Lead: exploration batch from hunt.md, 2026-12-26.

## May land early

None.

## Tasks

None; one exploration contributor. (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

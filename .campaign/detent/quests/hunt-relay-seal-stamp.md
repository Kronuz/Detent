# hunt-relay-seal-stamp: test_relay_seal_stamp's seal check holds on a slow runner

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-relay-seal-stamp`.

## Outcome

test_relay_seal_stamp's `authority current` transition holds on a slow runner: either the relay answers with the upstream's seal as the test expects (a product race fixed), or the test's window states what the protocol allows (a test race fixed, with the rule cited). The cause is named first.

## Acceptance criteria

- A1 The cause is named by a job that reproduces the failure ("the answer's seal 18, not the upstream's 16..16" in CI run 52071493785, macos-x86_64) on this machine, under load or with a delay injected, and shows which side is wrong.
- A2 The fix: if the relay is wrong, a test that fails without it (`--fails-without`); if the test is wrong, the corrected check cites the protocol rule (docs or code file:line) and no check is loosened beyond that rule (D152).
- A3 The suite passes, and 20 runs of test_relay_seal_stamp under a light load pass (a job).

## Contracts

None, unless the cause is in the relay's seal protocol; then the journal names the contract and stops for the lead.

## Decisions

Lead: exploration batch from hunt.md, 2026-12-27.

## May land early

None.

## Tasks

None; one contributor. (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

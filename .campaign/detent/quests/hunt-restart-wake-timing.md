# hunt-restart-wake-timing: restart_wake's storage check fails on scheduler noise, never on a sync

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-restart-wake-timing`.

## Outcome

test_authority_restart_wake fails only when the authority's published storage time disagrees with the syncs that caused it, never on scheduler noise. Today it fails on CI with no sync behind the time: Detent:aa89c8eb's linux-tsan leg (run 53043562391, a branch changing only tools/w5) failed "default round 1 published 72 ms of storage in its start for 0 ms of the owner's syncs and the jobs' drive" (the round's start: 3 ms, storage 72 ms, syncs 0 ms, cap 0 ms), and hunt rows 70 and 109 list four more such failures on macOS legs. Either the authority's storage accounting charges time that is not storage (a product fix in service_runtime), or the check compares quantities that noise separates (a test fix that keeps the check's meaning).

## Acceptance criteria

- A1 The cause is shown by measurement: a job reproduces a failing round here (TSan build, burners beside it) or bounds it, and the journal names what the 72 ms is with numbers from that job.
- A2 40 consecutive runs of test_authority_restart_wake in a TSan build beside 24 burners pass: one behavioral job (`--behavioral`), its log listing each run.
- A3 The check still fails on the defect it guards: a fails-without job at a mutant where the start publishes storage time no sync or drive caused, tagged `--for A3`.
- A4 The suite passes, and CI on every leg.

## Contracts

None.

## Decisions

Lead, 2026-12-31: hunt rows 70 and 109. Normal risk: the authority's own timing accounting or a test, no wire or format change. D152 holds: never widen a bound or drop a check; a changed check compares a measured quantity, not a larger constant. If the fix needs a path outside the file set, stop and write it under Blocked on.

## May land early

None.

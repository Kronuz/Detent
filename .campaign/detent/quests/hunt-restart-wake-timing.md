# hunt-restart-wake-timing: restart_wake's storage check fails on scheduler noise, never on a sync

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-restart-wake-timing`.

## Outcome

test_authority_restart_wake's start checks compare the start's storage with the syncs of every placement the start can have, so a late-starting owner thread no longer fails them. Measured cause (journal E1, E2): the checks read syncs over `[started, started + min(elapsed, start_ns)]`, which assumes the start begins with the constructor; under TSan beside 24 burners the owner starts 60-90 ms late and the window misses the start's last syncs (E2: 2 of 40 runs failed, storage 107 ms against 50-56 ms in the window and 106-107 ms over `[started, started + elapsed]`). The Linux failure (72 ms of storage for 0 ms of syncs, a native sync still in flight at the start's snapshot) is a separate cause and a separate hunt row.

## Acceptance criteria

- A1 The cause is shown by measurement: E1 (261231-170407-2260d6) and E2 (261231-180659-d35e7a), each a failing round with the window's slack, tagged by rerun or cited with `--for A1`.
- A2 40 consecutive runs of test_authority_restart_wake in a TSan build beside 24 burners pass: one behavioral job (`--behavioral`), its log listing each run.
- A3 The checks still fail on the defect they guard: a fails-without job at a mutant where the start publishes storage time no sync or drive caused, tagged `--for A3`.
- A4 The suite passes, and CI on every leg.

## Contracts

None.

## Decisions

Lead, 2026-12-31: hunt rows 70 and 109. Lead, 2026-12-31 (round 2): the file set was meant to hold the test from the start (a repeated --files kept only the last, msg-855); the outcome is narrowed to the measured window cause, and the Linux in-flight-sync cause goes to its own hunt row. Normal risk: the authority's own timing accounting or a test, no wire or format change. D152 holds: never widen a bound or drop a check; a changed check compares a measured quantity, not a larger constant. If the fix needs a path outside the file set, stop and write it under Blocked on.

## May land early

None.

# authority-restart-wake-timeout: test_authority_restart_wake times out on main under a parallel suite

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status authority-restart-wake-timeout`.

## Outcome

Found by the wind-down flake hunt: test_authority_restart_wake timed out in 2 of 3 runs of Detent's suite on main (ctest -j4; jobs 261202-110337-b5699c and 261202-110343-ab862e, 222 of 223 others passed). After this quest it passes under a parallel suite on a loaded host, or the product defect behind the hang is fixed.

## Acceptance criteria

- A1 The cause named from the timed-out runs' logs and a reproduction (where the test waits and on what), product or test.
- A2 The fix; the test x50 under ctest -j4 beside the suite passes, and a fails-without job at the parent times out.
- A3 The suite and CI pass.

## Contracts

detent-authority restart wake (authority-restart-wake, Detent:b555c576).

## Decisions

Lead, 2026-12-02: its own quest; starts after the quota reset.

## May land early

Nothing.

## Tasks

One contributor: implementation, economical tier, medium effort; one correctness review (or a waiver with strong evidence).

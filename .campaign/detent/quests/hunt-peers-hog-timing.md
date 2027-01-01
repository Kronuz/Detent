# hunt-peers-hog-timing: peers_test's 5 ms hog commit check holds under machine load

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-peers-hog-timing`.

## Outcome

peers_test.cc:1355's "5 ms hog: commits" check (slowest 2,061 ms under a light hold, job 261222-145727-67ae03) holds under machine load without loosening what it proves (D152): it checks that a 5 ms hog does not stop commits, by progress or by a bound derived from the work done, not by a wall-clock limit a loaded host can exceed.

## Acceptance criteria

- A1 The check states what it proves and keeps catching its mutant: a fails-without job at a mutant where the hog does block commits (the test must fail there), tagged `--for A1`.
- A2 It passes under load: the test run 20 times under a light job while another light job saturates the CPUs (a stress command in the same job), every run green, tagged `--for A2`.
- A3 The consensus suite passes at the landed code, and CI on every leg.

## Contracts

None.

## Decisions

Lead, 2026-12-30: hunt row peers_test.cc:1355; low risk (one test). Never raise a timeout as the fix.

## May land early

None.

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

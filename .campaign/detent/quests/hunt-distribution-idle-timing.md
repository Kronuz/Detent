# hunt-distribution-idle-timing: test_distribution_ownership's idle check holds under ASan load

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-distribution-idle-timing`.

## Outcome

test_distribution_ownership.cc:322-337's idle check (`knobs == idle_keys && delivery_captures == 0` after a fixed 300 ms sleep) failed 1 of 1 on linux-asan-ubsan (CI run 47934315110, startup 8,297 ms). It proves what it means (an idle agent ships nothing) by waiting on a state or event the code exposes, not a fixed sleep a slow host outruns, without loosening it (D152).

## Acceptance criteria

- A1 The check states what it proves and still catches its mutant: a fails-without job at a mutant where an idle agent ships a delivery, tagged `--for A1`.
- A2 It holds under load: the test 20 times under ASan+UBSan in one light job beside a CPU-saturating stress command, every run green, tagged `--for A2`.
- A3 The Detent suite passes, and CI on every leg.

## Contracts

None.

## Decisions

Lead, 2026-12-31: hunt row 19. Low risk (one test). Never raise the sleep as the fix.

## May land early

None.

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

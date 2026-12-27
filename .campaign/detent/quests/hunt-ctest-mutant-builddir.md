# hunt-ctest-mutant-builddir: ctest_mutant.sh builds each mutant in its own directory

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-ctest-mutant-builddir`.

## Outcome

tests/ctest_mutant.sh builds each mutant in its own build directory (as ctest_mutant_check.sh does since rc5's F8), so no run reuses another mutant's stale build.

## Acceptance criteria

- A1 Two runs of ctest_mutant.sh with different mutants back to back each build their own patched code: a job that runs two mutants of one test in sequence and shows each run's verdict follows its own patch; a `--fails-without` job at the base shows the second run reusing the first's build.
- A2 Existing mutant jobs keep their verdicts: one known-killed mutant still fails its test.

## Contracts

None.

## Decisions

Lead: exploration batch from hunt.md, 2026-12-27.

## May land early

None.

## Tasks

None; one exploration contributor. (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

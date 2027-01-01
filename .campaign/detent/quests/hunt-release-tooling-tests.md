# hunt-release-tooling-tests: Release tooling tests fail on what they guard

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-release-tooling-tests`.

## Outcome

`attach_test.sh` fails when `attach.sh` stops refusing an absent tag, stops naming the release's
title, or creates a draft, and a workflow runs it on every change to `.github/actions/build-bottle/`
(hunt row 90, release-blockers-main correctness review N1, N2 at Detent:bf489bfa). `package-e2e.sh`
reads the first run's commands from the formula's caveats, as `first-run-e2e.sh`'s header describes,
instead of copying them by hand, and copies only what it reads (hunt row 88, packaging-first-run
review N1).

## Acceptance criteria

- A1 `attach_test.sh` passes at the head and kills the three mutants that survived job
  261224-083652-a0435f (`no-verify-tag`: drop `--verify-tag`; `no-title`: drop `--title "$tag"`;
  `draft`: add `--draft`; the seds are in
  `.scratch/detent/review-release-blockers-main-correctness/attach_mutants.sh` in the home
  checkout): the suite at the head, and one `--fails-without --commit` job per mutant, each
  failing with a FAIL line that names what the mutant changed.
- A2 A workflow runs `attach_test.sh` when `.github/actions/build-bottle/**` changes, and
  `rpm.yml`'s push paths include `.github/actions/build-bottle/**`: a `none` job greps both at the
  head and passes, and the CI run at the head shows the step passing.
- A3 `package-e2e.sh` takes the first run's commands from `packaging/homebrew/detent.rb`'s
  caveats (no hand-copied heredoc), and copies no directory nothing reads: the RPM workflow's test
  job passes at the head, and a `none` job shows the heredoc gone.
- A4 [ci] CI is green at the head.

## Contracts

None.

## Decisions

Lead, 2026-12-31: hunt rows 88 and 90. Low risk: test and CI tooling; no product code, no
user-visible behavior, nothing published. Never dispatch a workflow with publish=true, never push
a tag, never touch bottles.yml's attach or publish jobs. `first-run-e2e.sh`'s command count (row
88, N2) is in `tests/release/**`, held by operator-input-doors: out of scope here. If a fix needs a
path outside the file set, stop and write it under Blocked on.

## May land early

None.

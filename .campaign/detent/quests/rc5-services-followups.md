# rc5-services-followups: rc5-services review follow-ups: lifecycle checks that prove drain and re-check, one version source, scoped tokens

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status rc5-services-followups`.

## Outcome

The service lifecycle legs prove what they claim, and the packaging workflows have one version
source and least-privilege tokens. The non-blocking findings N1-N3 and N5-N8 of
`.campaign/detent/reviews/rc5-services-correctness.md` (rc5-services, landed Detent:0d9e1b24) are
each fixed with a check that fails without the fix; N4 (product code, `store_residency.cc`) is a
hunt row. Not release-gating.

## Acceptance criteria

- A1 N1-N3 (lifecycle.sh): the SIGTERM step on rc.d and systemd proves a clean drain (the daemon's
  own shutdown line, not only the pid's exit or `Result=success`); directories are re-checked after
  the manager restart and the crash restart; the crash-restart residency check reads only lines the
  new pid wrote. Evidence: Release services green at the head ([ci] run, checked with
  `.scratch/detent/ci-check/ci_run_ok.sh`), plus a job per check running it against a fake daemon
  that violates it (killed by SIGTERM's default action, directory removed after restart, stale
  residency line) and failing.
- A2 N7, N8: check_routes.sh flags a split prefix (`P=/v2` then `"$P/open"`), and smoke-test.sh
  fails when `ldd` is missing; a job each runs the script on a fixture with the case and shows it
  fail.
- A3 N5, N6: bottles.yml takes the version from the tree only (the publish job's tag must equal
  `project(detent VERSION)` or fail), and `contents: write` is granted only to the publishing job,
  never on branch pushes: `[artifact]` the workflow lines, and Bottles and RPM dry runs green at
  the head.
- A4 The suite at the head.

## Contracts

None: release tests and workflows only.

## Decisions

- N4 goes to the hunt list (product code, outside a test-only quest); lead, 2026-12-15.

## May land early

None.

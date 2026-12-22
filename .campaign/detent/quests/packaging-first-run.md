# packaging-first-run: Packaging for the first run: system founding layout, RPM without detent-agent.json, formula service, package e2e

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status packaging-first-run`.

## Outcome

The packages support the first run (C7): the system founding layout (C unchanged, no ReadWritePaths, prepare-runtime creating the state directories), the RPM without detent-agent.json, the formula's service running detent-agent with no --config and caveats giving the three commands, the File Permissions rows, and a package e2e.

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A1 The C7 checks in the design's table: the page's blocks against the installed RPM (rockylinux 8 container, user and system mode) and the bottle on macOS: CI jobs, `[ci]`.
- A2 tests/docs/check_docs.py passes with the new File Permissions rows: the docs check.
- A3 [ci] CI is green at the landed commit, rpm.yml's package e2e and bottles.yml included.

## Contracts

Consumes the founded layout (design Contracts).

## Decisions

Design: docs/design/quickstart-zero-config.md (landed at Detent:62d011b4), Changes table and its checks; rulings D238-D243. The architecture review .campaign/detent/reviews/quickstart-zero-config-architecture.md (Detent:cd66f8f0) explains R1 and R2.

## May land early

Tests and internal code behind them; nothing user-visible before the review.

## Tasks

None planned; one contributor.

# rc5-docs: Release 1 product contract, usage, services, install, upgrading, security and limits pages

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status rc5-docs`.

## Outcome

The documents release 1 ships: the product contract (topology, capacity profile, retry and result
horizon, staleness, restore, audit limits, reader-before-writer upgrade), usage and services pages,
the install page (brew and RPM), the upgrading page quoting D5, the security page (D47 #25, #26),
limits and configuration with measured numbers. Design: D1 row 5 of docs/design/release-candidate.md
(rc5-release-candidate branch, Detent:91ab11c0).

## Acceptance criteria

- A1 [artifact] `docs/PRODUCTION_CONTRACT.md`: the product contract (rc5 A5).
- A2 [artifact] `docs/USAGE.md` and `site/src/content/docs/reference/limits.md`: installation and measured limits (rc5 A7), each number citing its job.
- A3 [artifact] `site/src/content/docs/operations/upgrading.md` quotes D5's contract.
- A4 The docs build and CI pass.

## Contracts

`--version` prints one line, `<binary> <MAJOR.MINOR.PATCH> (<commit>)`, and exits 0 (rc5-install);
rc5-services and rc5-freeze assert it. Route prefixes live in one constant per script.

## Decisions

- Lead (2026-12-13): split from rc5-release-candidate's design D1 (Detent:91ab11c0), with the
  owner's answers D201-D211.

## May land early

None.

## Tasks

# rc5-install: Clean install per profile, pinned dependencies, --version and library version exports

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status rc5-install`.

## Outcome

Clean installation and build profiles (full, agent, sdk) with every dependency pinned and no live
overrides, and the versions (D205, D12): every binary's `--version` prints one line `<binary>
<MAJOR.MINOR.PATCH> (<commit>)` and exits 0; `libdetent_reader` exports `detent_version()` (C ABI)
and the C++ API its version; `project(detent VERSION 1.0.0)` is the one source, the commit from git,
else `.git_archival.txt`. The version task goes first, so namespace-s6-authority-delete waits on a
small change only. Design: D1 row 2 and D12 of docs/design/release-candidate.md (rc5-release-
candidate branch, Detent:91ab11c0).

## Acceptance criteria

- A1 `campaign job submit --for A1 --minutes 60 -- tests/release/install/clean_install.sh {full,agent,sdk} $JOB_OUT` passes here, and `ci:install-linux-x86_64`, `ci:install-linux-arm64`, `ci:install-macos-arm64`, `ci:install-freebsd` and `ci:pin-check` pass at the head.
- A2 Each install leg asserts each installed binary's `--version` and a C consumer of the installed `libdetent_reader` printing `detent_version()`, both equal to `project(VERSION)` and the source commit; a tarball build without `.git` reads the commit from `.git_archival.txt`.
- A3 A mutant that drops the live-override check is killed (--fails-without).
- A4 The agent-only configuration builds from a clean tree (`-DDETENT_BUILD_AUTHORITY=OFF -DDETENT_BUILD_RELAY=OFF -DDETENT_BUILD_MANAGED_AGENT=ON`, then its tests): a job passing here. It fails on main (job 261213-*-f194be, rc5-platforms journal P1); the fix is in CMakeLists.txt and src/CMakeLists.txt, which this quest holds.

## Contracts

`--version` prints one line, `<binary> <MAJOR.MINOR.PATCH> (<commit>)`, and exits 0 (rc5-install);
rc5-services and rc5-freeze assert it. Route prefixes live in one constant per script.

## Decisions

- Lead (2026-12-13): split from rc5-release-candidate's design D1 (Detent:91ab11c0), with the
  owner's answers D201-D211.

## May land early

None.

## Tasks

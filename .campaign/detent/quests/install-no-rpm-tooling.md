# install-no-rpm-tooling: Installs ship no RPM build tooling under share/detent

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status install-no-rpm-tooling`.

## Outcome

`src/CMakeLists.txt:109` installs all of `packaging/` into `share/detent`. rc5-services (landed
Detent:0d9e1b24) added `packaging/rpm/` (build.sh, cpack.cmake, check_pins.py, pins.json,
smoke-test.sh, scriptlets, config samples): RPM build tooling, which every install profile now ships
and the expected lists in `tests/release/install/expected/` lack, so Release install fails on every
branch built from main (frames-service-race af2f2321, voter-read-freshness c9464958). The install
rule excludes `packaging/rpm/`; the RPM build reads it from the source tree, not an install.

## Acceptance criteria

- A1 `clean_install.sh full agent sdk` passes at the head (the install check), and fails at main
  with the twelve `+share/detent/rpm/...` lines (`--fails-without`).
- A2 [ci] Release install green on linux-x86_64, linux-arm64, macOS and FreeBSD at the head.

## Contracts

None: the installed tree loses build tooling it never needed. `rpm.yml` builds from the source tree.

## Decisions

- Exclude rather than list: RPM build tooling is not part of any install profile (lead, 2026-12-16).

## May land early

None.

# rc5-services: Service lifecycle under systemd, launchd and rc.d; Homebrew bottles and the portable RPM

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status rc5-services`.

## Outcome

Service templates run under their managers with the memory-lock limits (D7: `LimitMEMLOCK=infinity`,
launchd `MemoryLock`, rc.d `limits -l unlimited`); the Homebrew formula with bottles in
Kronuz/homebrew-tap as Xapiand's `bottles.yml` and `build-bottle` action, and the portable RPM as
EternalTerminal's (rockylinux:8, static OpenSSL 3, lz4, zstd from pinned sources in
`packaging/rpm/pins.json`) (D206, D11). It changes no CMake file (the RPM build passes
`-DCMAKE_PROJECT_INCLUDE=packaging/rpm/cpack.cmake`) and no file under `docs/`. Design: D1 row 3, D7
and D11 of docs/design/release-candidate.md (rc5-release-candidate branch, Detent:91ab11c0).

## Acceptance criteria

- A1 One leg per daemon and manager: systemd `detent-agent`, `detent-authority`, `detent-relay`; launchd the same three plus `prepare-runtime`; rc.d the same three (hosted VM); `unmanaged.sh` here. Each asserts start, ready, `--status`, the directories, SIGTERM stop and restart; the agent's legs assert residency on within the default cap (D7).
- A2 `bottles.yml` with `publish=false` builds and installs each bottle (arm64 on macos-15 and macos-26, best-effort macos-15-intel) and runs the formula's `test do` (a knob from defaults, `--version`).
- A3 `rpm.yml` builds both RPMs and installs each on the nine images (Rocky 8, 9, Alma 10, Fedora, Amazon Linux 2023, openSUSE Leap 15, Tumbleweed, CBL-Mariner 2, Azure Linux 3) for both architectures, checking `--version`, `ldd`, `systemd-analyze verify` per unit and a knob from defaults; the file's version equals the tag check is in place.
- A4 Each of the quest's scripts names the route prefix in one constant.

## Contracts

`--version` prints one line, `<binary> <MAJOR.MINOR.PATCH> (<commit>)`, and exits 0 (rc5-install);
rc5-services and rc5-freeze assert it. Route prefixes live in one constant per script.

## Decisions

- Lead (2026-12-13): split from rc5-release-candidate's design D1 (Detent:91ab11c0), with the
  owner's answers D201-D211.

## May land early

None.

## Tasks

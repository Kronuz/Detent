# rc5-services review: correctness

Commit: 9a469ef376b2852583efcdbb6da450fc524f8f90
Verdict: APPROVE
Date: 2026-12-15

APPROVE: lands as is, at this commit's code, with no blocking finding. Landing still waits on the
quest's own A1-A3 evidence at the head (Release services, Bottles, RPM runs 49575059824,
49575059898, 49575059903 and unmanaged job 261215-072302-59e292, all queued when this was written);
this verdict does not stand in for them.

## Evidence I relied on

- Round 6 Release services run 49413366269 (Detent:510a88cc), read whole for the agent legs:
  systemd agent (job 152110900916), launchd agent macos-15 (152098400902), rc.d (152094371566).
  Every lifecycle check passes and each fails only at `--version` (rc5-install unmerged then). The
  memory-lock checks pass on all three managers against the live agent pid: `/proc/PID/limits`,
  `launchctl procinfo` and `procstat -l` all show unlimited. Templates are unchanged since, except
  the residency check added in Detent:45118e81.
- The same run's agent logs show the line the new check parses, at every start and restart:
  `detent-agent[2400]: ... residency on: 925 bytes in 4 files wired` (journal) and
  `... residency on: 925 bytes in 4 files wired` (launchd and rc.d log files).
- RPM run 49244703379 (Detent:be5192bc; build.sh, pins.json, smoke-test.sh and rpm.yml are
  unchanged since): Pins PASS. Build x86_64 prints `linux-headers/openssl/lz4/zstd.tarball: OK`
  from `sha256sum -c`, and its auto-Requires name only glibc, libstdc++, libgcc_s, libm, libdl and
  libpthread, so libssl, libcrypto, liblz4 and libzstd are static. All 18 installs pass ldd, the
  three `systemd-analyze verify` checks and the defaults read, and fail only at `--version`. No
  image lacks `ldd`.
- A4: contributor jobs 261215-072310-1e5339 and 261215-072319-814443 (met in status).

## What I checked myself

Scripts are in `.scratch/detent/review-rc5-services-correctness/`; rerun each with
`campaign job submit --quest rc5-services --level none -- bash <script>`.

- `probe-residency.sh`, job 261215-072941-6ba5e9, PASS. It runs lib.sh's `check_residency` on 13
  fixture logs. These pass: `on` with files (journal and file prefixes), exactly at the cap (256 MiB,
  16000 files), and partial-then-on, since the last line wins. These fail: `on` with 0 files,
  partial, off, disabled, 1 byte or 1 file past the cap, no line, and on-then-partial. A silently
  failed residency cannot pass: a refused lock logs partial or off, and a disabled store logs no
  line, which times out.
- `probe-rpm-tag-check.sh`, job 261215-072942-a8e550, PASS. It extracts rpm.yml's "Each file's
  version is the tag's" step verbatim. Tag v1.0.0 with both 1.0.0 files passes. Tag v9.9.9 fails, a
  missing architecture fails, and 0.0.0 files fail. build-bottle's dry-run `VER` parses `1.0.0` from
  CMakeLists.txt.
- `probe-routes.sh`, job 261215-072943-8ce567, PASS. check_routes.sh passes the tree (31 files). It
  fails on a `/v2/open` literal in unmanaged.sh, on a `/v2/read` literal in smoke-test.sh, and on a
  second `ROUTES=`.
- Read whole: lifecycle.sh, lib.sh, unmanaged.sh, release-services.yml, bottles.yml,
  build-bottle/action.yml, rpm.yml, build.sh, cpack.cmake, pins.json, check_pins.py,
  smoke-test.sh, the scriptlets, and the systemd, launchd and rc.d template diffs.
  - The templates carry D7's limits: `LimitMEMLOCK=infinity`; Soft and Hard `MemoryLock` at
    INT64_MAX (Darwin's RLIM_INFINITY); and `detent_agent_limits="-l unlimited"` with
    `${name}_user`. rc.subr runs `limits` and then `su -m`, and `su -m` keeps resources.
  - Stop and restart are real. `--status` must name the manager's own pid, and agent readiness
    needs a value published after each start. A manager stop is checked with `gone` and with
    `running`, and `--status` must then say stopped.
- Publishing with publish=false: bottles' release attach (`inputs.publish == 'true'`) and tap push
  (`env.PUBLISH == 'true'`, the only reader of `HOMEBREW_TAP_TOKEN`) are both gated. So is rpm.yml's
  `gh release upload`. A branch push evaluates PUBLISH to false, and no dry-run step needs a secret.
- Scope: `git diff --name-only main...9a469ef3` names no CMakeLists.txt, no `cmake/` file and
  nothing under `docs/`. The only `.cmake` file is the new `packaging/rpm/cpack.cmake`, passed as
  `-DCMAKE_PROJECT_INCLUDE` by build.sh.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| N1 | no | gap | The rc.d SIGTERM step proves only that the pid exits and daemon -r starts a new one, never that the daemon drained cleanly. The systemd step accepts `Result=success`, which systemd also reports for a death by SIGTERM's default action. Only launchd checks the exit code (`last exit code = 0`). The daemons do drain today: round 6 logs show "managed delivery drained" and "drained" after each SIGTERM. | lifecycle.sh `sigterm()`, rcd and systemd branches; job 152094371566 | Assert the daemon's drain line in its log after each SIGTERM, the same check under every manager. |
| N2 | no | gap | Directories are checked once, after the first start, and not after the manager restart or the crash restart. Only `--status` is rechecked after those. A1 asks for directories only once. | lifecycle.sh `daemon_leg` | Call `check_directories "$daemon"` after "restarted by the manager on its state". |
| N3 | no | nit | On launchd and rc.d, the crash-restart residency check reads the log from a mark taken before SIGKILL. A residency line the killed process wrote after the mark would satisfy the check for the new pid. The agent logs residency only when its state changes, and systemd's `_PID=` filter is not affected. | lifecycle.sh `daemon_leg` (mark before `kill -KILL`), `agent_log()` | Take the mark once the old pid is gone, or match the new process's start line before reading. |
| N4 | no | nit | `check_residency` accepts `residency on: ...; N files skipped (ERR)`. The agent counts skipped files outside `wanted`, so a file that never wired still reads as on. | probe 261215-072941-6ba5e9, case on-with-skipped; store_residency.cc `wire_pass` | Optionally fail on a `skipped` suffix in the legs. |
| N5 | no | nit | Two version sources for a dry run. build-bottle states the tree's `project(detent VERSION)` (R14), but bottles.yml's publish job still injects `version "${TAG#v}"`. These agree only while CMakeLists.txt matches the tag input. It affects only the local tap clone, which nothing pushes. | bottles.yml "Merge the bottle DSL" step; action.yml `VER=` | Use the same CMakeLists.txt parse in the publish job. |
| N6 | no | nit | rpm.yml and bottles.yml grant `contents: write` to the whole workflow, branch pushes included. On those pushes, actions/checkout persists that token into the tree that the rockylinux build container and the Homebrew build mount. Only the publish steps need it. | rpm.yml and bottles.yml `permissions:` | Make the workflows `contents: read`, and give `contents: write` only to rpm.yml's release job and the bottle jobs. |
| N7 | no | nit | check_routes.sh's `/v[0-9]+/[a-z]` misses a split prefix (`P=/v2` and then `"$P/open"`). No script has one today. | probe 261215-072943-8ce567, case split prefix NOT caught | Also flag `/v[0-9]+["'/]` outside ROUTES. |
| N8 | no | nit | smoke-test.sh's ldd check would pass vacuously on an image without `ldd`, because the pipeline's status is grep's. All 18 images have `ldd` today. | smoke-test.sh ldd loop; run 49244703379 | Add `command -v ldd \|\| fail`. |

## Not run

- The head's Release services, Bottles, RPM and CI runs, and the unmanaged job
  261215-072302-59e292. All were queued, and the residency check has not yet run in any real leg;
  the A1-A3 gate rests on them.
- rpm.yml's release job end to end. A dispatch can reach it only once the workflow is on main (R1).
  Its logic is covered by probe 261215-072942-a8e550.
- `launchctl procinfo` and `procstat` parsing outside CI. Round 6's legs show them passing.
- Homebrew `service do` sets no memory-lock limit. D7 names only the launchd, systemd and rc.d
  templates, so I did not pursue it.
- This review ran as a subagent, not as a session titled `detent · reviewer rc5-services
  correctness`.

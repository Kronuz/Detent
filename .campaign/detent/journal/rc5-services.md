# rc5-services: journal

State: waiting on jobs 261215-072302-59e292, GitHub runs 49575059824 49575059898 49575059903 49575061236 at Detent:a2a94ea3
Quest: .campaign/detent/quests/rc5-services.md (the lead's; never edit it)

## Doing

Round 7 (resumed after rc5-install and agent-residency-cap landed): main merged at
Detent:aee44356 (clean). Code at Detent:861e43d4:

- Residency (A1, D7): agent-residency-cap reports residency in the agent's log line
  (`residency on: N bytes in M files wired`), not in `--status`. `check_residency` (lib.sh) reads
  the last residency line of one agent process's log: on, at least one file wired, within the
  default cap (268435456 bytes, 16000 files; store_residency.hh). lifecycle.sh checks it with the
  memory-lock limit after the first start and after the crash restart (systemd: `journalctl
  _PID=`; launchd, rc.d: the log file past a byte mark taken before the start); unmanaged.sh checks
  the restarted agent (its first run is `--initialize-managed`, an empty store). Shell test of the
  parser on on/partial/past-cap/zero-file/missing lines: PASS and four FAILs as expected.
- RPM: project(detent VERSION) is now required (cmake/Version.cmake), so cpack.cmake takes it with
  no 0.0.0 fallback (R8).
- Bottles: a dry run states the tree's project(detent VERSION) (was the tag input's default), so
  `test do` asserts the release the tree names; this change also triggers bottles.yml on the push.

Runs at Detent:510a88cc, read whole (rs.log, ci.log in .scratch/rc5-services/runs):
- Release services 49413366269: systemd x3, launchd agent/authority/relay (macos-15, macos-26),
  rc.d x3 FAIL only at `--version` (unknown argument: rc5-install not merged then); launchd
  prepare-runtime x2 PASS; builds x3 PASS.
- CI 49413367284: the same 9 authority tests fail on all 7 build jobs (test_authority_multivoter,
  _multi_voter_idle, _multi_voter_persist, _dns_voters_names, _dns_voters_unresolvable,
  _daemon_alone, _lost_quorum, _readiness_pressure, _snapshot_catchup), cause "local voter key
  mismatch" (353 lines), plus relay/system tests behind the authority on ASan. Not this quest's
  files (src/detent_authority); it was main's tree at the merge (4a8f4f9e). Main's CI 49535069413
  (978513c7) no longer has it: only test_authority_daemon_stop on macos-arm64 (hunt list flake)
  and linux-tsan.

Earlier rounds (1-6), in short: every lifecycle check of every leg passed by round 5 and failed
only at `--version`; fixes on the way: RuntimeDirectoryPreserve (one unit's stop removed another's
runtime files), rc.d `${name}_user` for memlock and procname, launchd extract to /usr/local, the
FreeBSD liblz4 and `-fexperimental-library`, EL8 kernel UAPI headers for the RPM, bottles' tap
trust and Tier-3 deps, the unmanaged pid file mode (R12). Bottles and the RPM's 18 installs
failed only at `--version`.

Pushed at Detent:a2a94ea3 (code Detent:861e43d4): Release services 49575059824, Bottles 49575059898,
RPM 49575059903, CI 49575061236 (also Release install, platforms, Docs: main's). Jobs at
Detent:22f7ce32: A1 unmanaged 261215-072302-59e292; A4 check 261215-072310-1e5339, negative
control 261215-072319-814443.

## Next

1. Push; read Release services, CI, Bottles and RPM at the head whole.
2. Fill A1-A3 with the green runs; unmanaged job for A1 at the head.
3. rpm.yml's tag check runs only on a tag or a dispatch, which needs the workflow on main (R1): its
   step is cited as the artifact; a dispatch with tag=v1.0.0 (pass) and v9.9.9 (fail) after landing.

## Blocked on

Nothing. HOMEBREW_TAP_TOKEN (the owner's, pending): the bottle publish step needs it and is out of
scope until it exists; A2 runs `publish=false`.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | <no evidence yet> |
| A2 | <no evidence yet> |
| A3 | <no evidence yet> |
| A4 | 261215-072310-1e5339 (check_routes.sh at Detent:22f7ce32: PASS), negative control 261215-072319-814443 (PASS: the check refuses a route literal) |

Examined: unmanaged probe 261213-220834-394bb8 (failed before its first check; fixed round 4);
unmanaged probe 261214-024051-4e106b at Detent:a29f511e (FAIL at the pid mode expectation, R12);
unmanaged probe 261214-070817-35ee1c at Detent:2a177ae1 (every lifecycle check PASS; `--version` FAIL).

## Result

Files (all in the quest's set):

- `tests/release/services/lib.sh`: shared harness (certificates, configurations at the file
  permissions table's owners and modes, publishing, readiness, memory-lock check, `--version`
  contract); the HTTP routes in one constant, `ROUTES` (A4).
- `tests/release/services/unmanaged.sh BINDIR`: the unmanaged leg (here).
- `tests/release/services/lifecycle.sh MANAGER LEG`: one leg per daemon and manager (systemd,
  launchd incl. prepare-runtime, rc.d), root on a throwaway host.
- `.github/workflows/release-services.yml`: builds per platform, runs the legs.
- `packaging/{systemd,launchd,rc.d}`: the agent's memory-lock limits (D7).
- `packaging/homebrew/detent.rb` head-only with `service do`, caveats, `test do`;
  `.github/workflows/bottles.yml`, `.github/actions/build-bottle/action.yml` (Xapiand's).
- `packaging/rpm/{build.sh,cpack.cmake,pins.json,check_pins.py,smoke-test.sh,config/,scriptlets/}`,
  `.github/workflows/rpm.yml` (EternalTerminal's).

## Rulings I made

- R1 Workflows trigger on `push` to `main` and `quest/**` filtered to their own paths, besides
  `workflow_dispatch` (and tags for bottles/rpm): GitHub dispatches only workflows on the default
  branch, so a dispatch cannot reach them before they land. A branch push never publishes; only a
  tag push or a dispatch with `publish=true` does.
- R2 rc.d legs run in one FreeBSD VM job, sequentially (one VM build); each leg starts from no
  configuration and no state.
- R3 Memory-lock limits on the agent's templates only (D7 names the agent; nothing else locks).
- R4 The agent's store is created at installation by a run with `--initialize-managed` (USAGE.md);
  the units, plists and rc.d scripts start it without the flag. Worth a line in rc5-docs' services
  page; no template change.
- R5 The formula and the RPM build the relay (`DETENT_BUILD_RELAY=ON`): every package ships the
  three daemons and their templates.
- R6 RPM static deps match Detent's compressors pin (lz4 1.10.0, zstd 1.5.7) and OpenSSL 3.5.10
  (the 3.x LTS); `check_pins.py` checks each tag still names its pinned commit; `build.sh` checks
  each tarball's SHA-256. OPENSSLDIR is `/etc/pki/tls` (EL's).
- R7 The RPM ships `/etc/detent/detent-agent.json` (valid, public) as `%config(noreplace)` and
  `.sample` files for the authority and relay, whose real files need an identity and secrets.
  Upgrades restart nothing (voters restart together, by the operator).
- R8 The RPM's version is project(detent VERSION) (required since rc5-install); rpm.yml's release
  job refuses any file whose version is not the tag's.
- R9 cpack.cmake guards with `include_guard(GLOBAL)`: CMake includes CMAKE_PROJECT_INCLUDE after
  every `project()`, the dependencies' too; the first is Detent's.
- R10 `--version` is asserted against the contract wherever a leg or package runs a binary, as each
  leg's last step, so the lifecycle's PASS lines precede it until rc5-install lands.
- R11 rc.d scripts run daemon(8) as the account through rc.subr's `${name}_user`, not `daemon -u`,
  so the agent keeps `limits -l unlimited`; all three scripts share the shape.
- R12 The unmanaged leg expects a user agent's pid file at 0600 (ProcessLock's user mode; the
  permissions table names 0644 only for the system agent). Still a value check, not a loosening.
- R13 Residency is asserted from the agent's log line (agent-residency-cap reports it there, not in
  `--status`), per process: journal by pid, or the log file past a mark taken before the start.
- R14 A dry-run bottle states the tree's project(detent VERSION), not the tag input's default.

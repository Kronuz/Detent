# rc5-services: journal

State: working
Quest: .campaign/detent/quests/rc5-services.md (the lead's; never edit it)

## Doing

Round 2 pushed (Detent:1961fb23); release-services, bottles and rpm runs at it are being watched.
Unmanaged probe here: job 261213-220834-394bb8 (queued since 22:08; the host is loaded).

Round 1 runs at Detent:3045c693 (Release services 49235841573, Bottles 49235841930, RPM
49235841563), read whole:

- systemd authority and relay legs: every lifecycle check PASS (start, ready, --status pid,
  directories, SIGTERM clean with Result=success, manager stop, restart, SIGKILL restart); each
  FAILs only at `--version` (rc5-install not landed), as expected.
- systemd agent: the initializing run exited 1: a SIGTERM before the agent announces ready is a
  failed start ("managed local startup failed before readiness"). Fixed in the harness: it waits
  for the "managed local store ready" log line. Observation for the lead (not this quest's files):
  a supervised stop during startup exits 1.
- launchd (8 legs): never ran; `tar -C /` hit macOS's read-only /usr. Fixed (extract to /usr/local).
- rc.d: the VM's prepare failed: FreeBSD's package is `liblz4`. Fixed.
- RPM build (both arches): EL8's 4.18 kernel headers lack IORING_OP_RENAMEAT/UNLINKAT, which
  completion's linux_completion.h names. Fixed: build.sh installs a pinned LTS kernel's UAPI
  headers (linux 6.6.164, pins.json) and compiles with `-isystem` on them.
- Bottles macos-15 and macos-26: build, install and the default-knob read PASS; `test do` FAILs at
  `detent --version` (rc5-install), as expected. Intel cell: Tier 3 refuses implicit source builds
  of dependencies; fixed by naming them.

## Next

1. Read run results: systemd x3, launchd x8 (macos-15, macos-26; incl. prepare-runtime), rc.d x3
   (FreeBSD 14.3 VM), bottles (macos-15, macos-26, macos-15-intel best-effort, publish=false),
   rpm (pins, build x2, nine images x2). Known until rc5-install lands: every `--version` check
   (legs' last step, the formula's `test do`, the RPM smoke) fails; nothing else should.
2. Find the macOS memory-lock reading (`launchctl procinfo` output) and fix `memlock_unlimited`'s
   Darwin branch to the observed line.
3. Probe the rc.d stop: rc.subr matches `procname` against the pidfile's process, which is
   daemon(8) (`-P`); if `service X stop` says "not running", fix the scripts.
4. Watch the shared-runtime check in the systemd agent leg: both detent-agent and detent-authority
   declare `RuntimeDirectory=detent`; if the authority's stop removes the agent's `/run/detent`,
   fix the units (RuntimeDirectoryPreserve, or the authority's own subdirectory).
5. rpm.yml dispatch with `tag=v0.0.0` (passes the version check before rc5-install) and with
   `tag=v1.0.0` (must fail) once dispatchable (the workflow must be on main to dispatch; see R1).
6. Last: after agent-residency-cap lands, the agent legs' residency-within-cap assertion (D7), and
   after rc5-install, a green run of every leg for A1-A3.

## Blocked on

Nothing yet. Final evidence waits on rc5-install (`--version`) and agent-residency-cap (residency).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | <no evidence yet> |
| A2 | <no evidence yet> |
| A3 | <no evidence yet> |
| A4 | <no evidence yet> |

Examined: unmanaged probe 261213-220834-394bb8 (queued).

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
- R8 A tree without `project(VERSION)` packages as 0.0.0 with a CMake warning; rpm.yml's release
  job refuses any file whose version is not the tag's.
- R9 cpack.cmake guards with `include_guard(GLOBAL)`: CMake includes CMAKE_PROJECT_INCLUDE after
  every `project()`, the dependencies' too; the first is Detent's.
- R10 `--version` is asserted against the contract wherever a leg or package runs a binary, as each
  leg's last step, so the lifecycle's PASS lines precede it until rc5-install lands.

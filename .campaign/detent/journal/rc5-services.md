# rc5-services: journal

State: working
Quest: .campaign/detent/quests/rc5-services.md (the lead's; never edit it)

## Doing

Round 6 at Detent:57b6cae2: main merged (Detent:515d5527, clean; brings store residency, no
`--version` yet), `check_routes.sh` for A4 (also a step of Release services' Linux build). Pushed at
Detent:ce7e08e9: Release services 49413366269, CI 49413367284, Docs 49413366337 (main's docs). Jobs: A4 check 261214-144909-525cef, its negative
control 261214-144911-0ecfa8 (a route literal added in a copy must FAIL), unmanaged probe at the
merged head 261214-144900-0e690f. A4's jobs run as probes: `--for` is held until State "ready for
review", which waits on rc5-install (rc5-install is still planned, behind authority-spki-pins).

Round 5 (Detent:2a177ae1) Release services 49323146933, read whole (one leg, launchd authority
macos-15, still queued at the push): systemd agent, authority, relay (29, 17, 25 PASS) and launchd
agent macos-15, macos-26 (30 PASS each) FAIL only at `--version`; launchd prepare-runtime macos-15,
macos-26 PASS; rc.d agent, authority, relay FAIL only at `--version` (the VM's apt 404s on qemu
were retried by vmactions, no effect). launchd authority (macos-26), relay (macos-15, macos-26):
cancelled with no step run, GitHub's macOS capacity (queued 3-4 h); their round 4 runs (macos-15)
passed every check but `--version`, and round 5 changed only unmanaged.sh. CI 49323148239: every
Linux job PASS (gcc, clang, arm64, ASan/UBSan, TSan, bindings, pins, source checks); macos-x86_64
and bindings-macos-15 cancelled the same way, macos-arm64 still queued.

Residency (A1, D7): main now wires the agent store (`residency on|partial|off` log line), but
`--status` shows residency only with agent-residency-cap (its outcome: "Status shows the cap, what
is wired and what the cap refused"). The agent legs assert it once, through `--status`, after
that quest lands: one mechanism, not a log grep now and a status read later.

Unmanaged probe 261214-070817-35ee1c (Detent:2a177ae1): all 25 lifecycle checks PASS (authority,
agent, relay: start, ready, --status, directories, SIGTERM stop and restart each with the others
running); FAIL only at `detent --version` (rc5-install).

Round 4 at Detent:a29f511e (Release services 49267447578, Bottles 49267447585; RPM not
triggered, no RPM path changed: round 3's 49244703379 stands), read whole:

- rc.d agent, authority, relay: every lifecycle check PASS, memlock unlimited (at start and after
  the crash restart), stops end the pid, `keeps` both ways; each FAILs only at `--version`. The
  VM job ended in minutes (no leftover supervisors).
- systemd x3 and launchd agent/authority/relay (macos-15): every check PASS (29, 17, 25; 30, 18,
  26 PASS lines); each FAILs only at `--version`. launchd prepare-runtime (macos-15): PASS.
- macOS 26: Build (macos-26) again "not acquired by Runner of type hosted" (GitHub capacity); its
  four legs fail at the artifact download. Re-run of that job and its legs: attempt 2 of
  49267447578, being watched. Round 2 ran them green but for `--version`.
- Bottles macos-15, macos-26, macos-15-intel: `brew trust --tap` works (no deprecation warning);
  `test do` FAILs only at `detent --version`.
- Unmanaged probe 261214-024051-4e106b (a29f511e): authority and agent start, ready, --status,
  directories PASS; FAIL at `agent-run/agent.pid is 600, expected 644`. The harness was wrong:
  task's ProcessLock opens it `system ? 0644 : 0600`, and the permissions table gives 0644 only to
  the system agent's pid (user runtime directory 0700). Expectation corrected to 600 (R12).

Round 3 runs at Detent:be5192bc (Release services 49244703241, Bottles 49244703337, RPM
49244703379), read whole:

- systemd agent, authority, relay: every lifecycle check PASS, including the `keeps` checks (each
  stop keeps the other daemon's pid file and status); each FAILs only at `--version`.
- launchd (8 legs): skipped: Build (macos-26) never got a runner ("not acquired by Runner of type
  hosted"), and launchd needs both builds. Fixed: `if: !cancelled()`, so each OS's legs run on
  their own build.
- rc.d: agent leg FAIL memlock (`memorylocked 65536 B`): `daemon -u` calls setusercontext
  (LOGIN_SETALL), which resets the limits rc.subr's `limits -l unlimited` set to the account's
  login class. Then the authority and relay legs FAIL "the manager's start failed" ("daemon:
  process already running"): rc.subr's stop never matched (procname was the program while the
  pidfile is daemon(8)'s), so `service X onestop` left every daemon up; the left supervisors held
  the VM's ssh channel and the job ran to its 120-minute cap. Fixed in the three scripts:
  `${name}_user=detent` (rc.subr's su -m keeps resources for a non-root target) instead of
  `daemon -u`; procname defaults to command; `daemon -f`. Class (a privilege drop resetting the
  limit): systemd (LimitMEMLOCK, PASS), launchd (PASS round 2), rc.d (fixed); each leg's
  check_memlock asserts it by value at start and after the crash restart.
- Bottles macos-15, macos-26, macos-15-intel: build, install, the default-knob read PASS; `test do`
  FAILs only at `detent --version`. HOMEBREW_NO_REQUIRE_TAP_TRUST is deprecated: replaced with
  `brew trust --tap`.
- RPM: pins, both builds PASS; all 18 installs PASS 11 checks (install, account, configuration,
  ldd x4, systemd-analyze x3, default knob) and FAIL only at `--version`.
- Unmanaged probe 261213-220834-394bb8 (at Detent:2738ec22): exit 1 with no FAIL line: the ports
  file had no newline, so `read` failed under set -e. Fixed (newline), and lib.sh's ERR trap now
  prints `FAIL harness: FILE:LINE: COMMAND exited N` for any exit outside a check.

Round 2 runs at Detent:1961fb23 (Release services 49238974120, RPM 49238974231, Bottles
49238974187), read whole:

- systemd authority, relay; launchd authority, relay (macos-15, 26): every lifecycle check PASS;
  each FAILs only at `--version`. launchd prepare-runtime (both): PASS, all checks.
- systemd agent: FAIL `/run/detent/agent.pid is missing` after the authority's stop: both units
  declare `RuntimeDirectory=detent` and systemd removes it at a unit's stop. A real template bug,
  shown by the leg written for it. Fixed: `RuntimeDirectoryPreserve=yes` on agent and authority.
  Class (one unit's stop removes another's runtime files), every transition checked by value:
  the authority's stop keeps the agent's and the relay's pid file and status; the agent's stop and
  the relay's stop keep the authority's (`keeps` in lifecycle.sh, agent and relay legs).
- launchd agent: memory lock is set (`launchctl procinfo`: `memlock (soft) => (infinity)`,
  `memlock (hard) => (infinity)`); the harness's Darwin parse was wrong. Fixed.
- rc.d: configure failed: FreeBSD 14.3's libc++ 19 needs `-fexperimental-library` (as macOS 15).
  Fixed in the VM build.
- RPM: both builds PASS (requires only glibc, libgcc_s, libstdc++, libz; file list: four
  binaries, three units, /etc/detent configs, /usr/share/detent); all 18 installs PASS install,
  account, configuration, then FAIL at `--version`, which hid ldd/systemd-analyze/default checks.
  Reordered: `--version` after the others.
- Bottles arm64: as round 1. Intel: `brew deps` refused the untrusted tap; fixed with
  HOMEBREW_NO_REQUIRE_TAP_TRUST.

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
2. (done round 2) macOS memory-lock reading.
3. Probe the rc.d stop: rc.subr matches `procname` against the pidfile's process, which is
   daemon(8) (`-P`); if `service X stop` says "not running", fix the scripts.
4. (done round 2) the shared runtime directory: fixed; confirm the round-3 legs pass `keeps`.
5. rpm.yml dispatch with `tag=v0.0.0` (passes the version check before rc5-install) and with
   `tag=v1.0.0` (must fail) once dispatchable (the workflow must be on main to dispatch; see R1).
6. Last: after agent-residency-cap lands, the agent legs' residency-within-cap assertion (D7), and
   after rc5-install, a green run of every leg for A1-A3.

## Blocked on

Nothing. HOMEBREW_TAP_TOKEN (the owner's, pending): the bottle publish step needs it and is out of
scope until it exists; A2 runs `publish=false`. Final evidence waits on rc5-install (`--version`) and agent-residency-cap (residency).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | <no evidence yet> |
| A2 | <no evidence yet> |
| A3 | <no evidence yet> |
| A4 | 261214-144909-525cef (check_routes.sh at Detent:57b6cae2: PASS, 31 files), negative control 261214-144911-0ecfa8 (pending) |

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
- R8 A tree without `project(VERSION)` packages as 0.0.0 with a CMake warning; rpm.yml's release
  job refuses any file whose version is not the tag's.
- R9 cpack.cmake guards with `include_guard(GLOBAL)`: CMake includes CMAKE_PROJECT_INCLUDE after
  every `project()`, the dependencies' too; the first is Detent's.
- R10 `--version` is asserted against the contract wherever a leg or package runs a binary, as each
  leg's last step, so the lifecycle's PASS lines precede it until rc5-install lands.
- R11 rc.d scripts run daemon(8) as the account through rc.subr's `${name}_user`, not `daemon -u`,
  so the agent keeps `limits -l unlimited`; all three scripts share the shape.
- R12 The unmanaged leg expects a user agent's pid file at 0600 (ProcessLock's user mode; the
  permissions table names 0644 only for the system agent). Still a value check, not a loosening.

# rc5-operator-values review: design

Commit: 54e4bf87026ba9428b27f1d54e7d0979f486a0e7
Verdict: CHANGES
Date: 2026-12-22

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

Round 5 on this lens is the whole-mechanism re-review that D244 (Detent:424df19b) waits for. It
covers f5285d1e..54e4bf87: the boundary (docs/mechanisms/operator-input-freeze.md :12-33), the dump,
the launch record (launch.sh, launch_recorder.c, operator/detent-launch*.txt), managed_run, the census
and the physical roots. The code is Detent:f759e47a; Detent:54e4bf87 changes only the journal.

R1, R2, R3 and R5 hold. The record holds the launch whole. The physical roots also hold from a
symlinked start directory in operator.sh and check_fixtures.sh, beyond the selftest's two scripts.
One gap blocks, and it is R4's:

1. F1: `managed_run` is one function for the managed file, directory, open mode and `--system`, but
   not for the `ManagedSettings` it hands `run_managed`. The dump reads the daemon's detach and
   shutdown timeout through calls of its own, so a mutant inside the shared function survives.

F1 is the dumper's call beside main's, the second derivation D244 names. It carries r4 F3's class as
D244 restates it, so the converge item opens again. The fix is one dump role's two lines, and this
round's two patches are its fails-without tests.

## Evidence I relied on

- Suite 261222-034134-9a4b40 at Detent:f759e47a: 258 of 258 passed. Among them are
  test_release_operator, _config_effective, _dumper_hermetic and _config_selftest, which runs the
  golden check and the launch cases from a symlinked start directory (config_selftest.sh:75-88).
- Differential 261222-034329-1794db runs correctness r3's differential.sh, main's binaries at
  54d1f583 against the head's. Its results: "A: 207 of 207 vectors identical; 13 exit 0, 194 exit
  nonzero, 16 started the stand-in" and "B: 39 of 39 identical". No vector runs the daemon, so
  run_agent after managed_run is checked by reading. It refuses `--system` with `--daemonize`, then
  "no source configured", then parses the timeout, in main's order.
- I read the round's 21 mutants whole, 261222-034147-9e1f2c to 261222-034318-949615. Each one dies
  on a value or record line:
  - scratch_root_logical (9e1f2c): "the launch cases from the symlinked start directory ... the
    record ... differs".
  - dumper_starts (2e4dbb): "the dumper imports _execvp _fork".
  - get_validation_refused (0eeef7): row get/--reader-validation does not load.
  - The 13 launch mutants (af7f03 to a7f1a6) fail with "the record of detent get's agent start
    differs", each on its own line:
    - start_unsets_managed_config: `-env DETENT_MANAGED_CONFIG=<root>/m.json`.
    - start_unsets_locations: the HOME and XDG_* lines.
    - start_drops_generation_dir: the `--generation-dir` argv.
    - get_never_starts: `+started no`.
    - get_starts_under_system: `+started yes` with `--system`.
    - get_starts_on_missing: the line in store-missing.
  - managed_system_default (62ed41) and managed_run_ignores_system (bc4548): `row managed/--system:
    artifact_mode: 420 became 384`.
  - managed_run_ignores_initialize (e9ee5c): `open_mode: 0 became 1`.
  - managed_run_other_directory (51f7ab): `directory: @ROOT@/state/detent/agent became
    @ROOT@/state/detent`.
  - managed_settings_drops_timeout (949615): `row agent/--shutdown-timeout-ms:
    process.shutdown_timeout_ms: 30000 became 35000`. It sits in managed_settings, the part the agent
    role calls itself (F1).
- CI at Detent:ca088ad2 (runs 51025379245, 51025378417 and 51025378486): every job that ran passed.
  The release tests above passed on linux-x86_64-gcc, linux-arm64-gcc and macos-x86_64.
  - Seven jobs were cancelled before any step ran: ci/macos-arm64, five launchd legs and
    install-macos-arm64. `campaign status` reads them as "CI at 54e4bf87026b: failed".
  - ci/freebsd-x86_64 was skipped.
  - Docs run 51025378626 passed.
- I reran architecture r2's consumers.sh on the head. It finds 23, 17 and 12 lines, the census's
  counts (doc :135).

## What I checked myself

The probes are in `.scratch/detent/review-rc5-operator-values-design/r5/` in the home checkout:

- make_patches.py writes each patch from git (`make_patches.py CHECKOUT COMMIT OUT`).
- mutants.sh runs tests/release/compat/mutant.sh for each `PATCH=TEST[,TEST]` and prints one PROBE
  line per run.
- symlinked.sh builds the four binaries and runs operator.sh and check_fixtures.sh from
  `LINK -> REAL`.

Every probe ran at 54e4bf87.

| Probe (job) | Mutation or run | Tests | Result |
|---|---|---|---|
| managed_run_default_settings (261222-045201-e95196) | managed_run hands `ManagedSettings{settings.daemonize}` (main.cc:255): the default timeout, whatever `--shutdown-timeout-ms` or the key says | _config_effective, _operator | survived both: `MUTANT SURVIVED ... test_release_config_effective passes`, `... test_release_operator passes` |
| managed_settings_ignores_daemonize (e95196) | `daemon.detach = false` (main.cc:234) | _config_effective | survived |
| run_managed_loader_drops_system (e95196) | run_managed's own loader call passes `false` for `--system` (managed_host.cc:210) | _config_effective | survived (a consumer line: N1) |
| authority_max_clients_implicit (e95196) | `max_clients_explicit = false` (authority main.cc:129) | _config_effective | survived (F2) |
| relay_max_clients_implicit (e95196) | the same at relay main.cc:100 | _config_effective | survived (F2) |
| managed_settings_drops_timeout, the control (e95196) | the round's own mutant | _config_effective | killed on its value lines: `row agent/--shutdown-timeout-ms (...): process.shutdown_timeout_ms: 30000 became 35000`, `row agent/key:shutdown_timeout_ms (...): 25000 became 35000` |
| operator.sh from a symlinked start directory (261222-045208-992f88) | `PWD=.../sym/link`, physical `.../sym/real` | operator.sh | passed: 22 PASS lines and no FAIL, among them `launch: 7 cases match`, `launch: 3 cases match`, `get: 10 cases match` |
| check_fixtures.sh from the same link (992f88) | | check_fixtures.sh | passed: `check_fixtures: the recovered state equals the fixtures'` |
| The control: scratch_root_logical, operator.sh from the link (992f88) | tests/release/compat/mutants/scratch_root_logical.patch | operator.sh | failed as it must: `FAIL launch: the record of detent get's agent start differs`. sibling-every-flag now answers `stderr detent: detent_open: untrusted` and `started no` |

Each named risk:

1. **D244's boundary.**
   - The dump: every product call in config_dump.cc takes the host, the row's arguments or a field of
     the parse. The exceptions are the four rows of the doc's table (:127-130). The managed role's
     `- --managed FILE` is the row's input, not a fifth.
   - Two calls are the dumper's own, and both are F1:
     - The agent role prints the timeout from `managed_settings(p, args)` (config_dump.cc:430), a call
       main makes only inside managed_run (main.cc:255).
     - It prints `process.daemonize` from load's field (:423), while run_daemon reads managed_settings'
       detach (main.cc:331).
     - Under none:agent, main refuses "no source configured" before it builds any ManagedSettings,
       yet the golden freezes `process.shutdown_timeout_ms=35000` (config-effective.txt:604).
   - The record: launch.sh runs the shipped detent, copied under the root, through `/usr/bin/env -i`
     with a fixed base (launch.sh:49, :59). It records the exit, stdout, stderr, `started yes|no`,
     every argv element and the whole sorted environment, and compares them exactly (:121). The
     condition's terms and the read's status each have a case: no-start-system, no-start-no-managed,
     store-value, store-missing and store-other-namespace. One way the start fails has no case (N2).
2. **R4.**
   - The differential answers R4 for every vector: 207 and 39 identical.
   - managed_run is the one function for the file, directory, open mode and `--system`: its three
     mutants die on managed rows' values.
   - It is not one for ManagedSettings (F1). Architecture r2 3.2 named ManagedSettings among the
     function's results and the timeout line's source, "the function's `ManagedSettings` (R4)"
     (reviews/rc5-operator-values-architecture.md:194-195, :225).
3. **R1.**
   - Every harness root in tests/release comes from `scratch_root` (scratch.sh, `pwd -P`): the
     twelve former mktemp sites and launch.sh:29. No `$PWD/.scratch` remains in tests/release.
   - A symlinked start directory runs the golden check and the launch cases (the selftest in 9a4b40).
     It also runs operator.sh and check_fixtures.sh (992f88). With the logical root, operator.sh fails
     on the record (992f88's control).
   - The logical `pwd` sites that remain resolve a script's own directory or a BINDIR, CORPUS or
     FIXTURES argument, never a root (N5). Outside tests/release, main's tests keep logical roots
     (N6).
4. **What freezes at the tag.**
   - Unless they are fixed now, F1's two derivations freeze with the golden. The agent role's own
     managed_settings call stays the only source of the timeout line, and none:agent's 35000 becomes
     a value every later dumper must print.
   - R2 holds: the dumper's launch is gone. No `process.launch`, RELEASE_DUMP_ARGV0 or
     RELEASE_DUMP_STARTED remains outside the mutants and one doc sentence, and the golden dropped its
     36 launch lines.
   - The record's exact compare (N3) and `open_mode` as an enum ordinal (N4) are kept knowingly.
   - The dumper's command line (`managed - --managed FILE [ARGS...]`, config_dump.cc:11-13) is the
     operator's own form, which a later release keeps by keeping `--managed`.
   - I found no other second derivation.
5. **The doc against f759e47a.**
   - These hold: the Boundary's two holders, D3's account of the code (doc :37-48), the derivations
     table, the census counts and the door census's launch rows (:170-171).
   - These do not:
     - Row :144 says managed_run holds run_agent's ManagedSettings through agent/--shutdown-timeout-ms
       and agent/key:shutdown_timeout_ms. Those rows hold the agent role's own call, and nothing holds
       detach (F1).
     - Lines :17-19 claim everything parse returns, but max_clients_explicit is not dumped (F2).
     - Row :143 omits run_managed's own loader call (N1).
     - Lines :158-160 say the door census was rerun at the head (N7).
     - Round 4's N1 is still open (N8).

Round 4's findings and correctness r3 F1, closed by this round:

- Design r4 F1 (start checked in four rows): the record holds the whole argv and environment in seven
  cases. start_unsets_locations (d90ebb), start_unsets_managed_config (f19a26),
  start_drops_generation_dir (1cb019) and start_scrubs_environment (a591e8) die on record lines. r4 N5
  closes with it.
- Design r4 F2 (whether get starts): get_never_starts (4accfb), get_starts_under_system (2e4721),
  get_starts_without_managed (12ffba), get_starts_with_value (19f10f) and get_starts_on_missing
  (a7f1a6).
- Design r4 F3 (`--system` never reached the loader): managed_system_default (62ed41) and
  managed_run_ignores_system (bc4548).
- Correctness r3 F1 (a symlinked start directory): scratch_root_logical (9e1f2c) and 992f88.
- Design r4 N2-N4 are unchanged nits:
  - config_dump.sh:72 passes CONFIG twice.
  - config_dump.py has no OPENSSL_CONF pin.
  - ACCOUNT is still set at config_dump.sh:30.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | gap | this branch | R4's one function is two for `ManagedSettings`. run_agent hands run_managed `managed_run(...).settings` (main.cc:255). Its detach goes to run_daemon (:331), its shutdown timeout to run_managed (:337, managed_host.cc:264-265). No dump line reads that member. The managed role prints the loader's options and nothing of `run.settings` (config_dump.cc:356-397). The agent role prints the timeout through its own `managed_settings(p, args)` (:430) and `process.daemonize` from load's field (:423). Nothing reads managed_settings' detach (main.cc:234). So a release whose managed_run hands the default timeout, or whose managed_settings drops `--daemonize`, passes D9 on PREV's own rows agent/--daemonize, agent/--shutdown-timeout-ms and agent/key:shutdown_timeout_ms (inputs.txt:265, :274, :332). Their file has a managed source (config-effective.txt:331), so main runs that ManagedSettings. Three texts put it in the freeze: the doc's rule (:30-32, what a `process` function returns), D3's list of managed_run's results (:41-42), and architecture r2 3.2's "the function's `ManagedSettings`". | 261222-045201-e95196: managed_run_default_settings survives _config_effective and _operator, and managed_settings_ignores_daemonize survives _config_effective. The control, managed_settings_drops_timeout, dies on its value lines | The agent role prints run_agent's ManagedSettings from `managed_run(p, args).settings`, detach and the shutdown timeout, and drops its own managed_settings call. Under none:agent it prints main's refusal (managed_run throws "no source configured") instead of 35000. agent/--daemonize then keys the detach line too. D3 (:45-46) and census row :144 follow. Fails-without: managed_run_default_settings and managed_settings_ignores_daemonize (r5/patches/), each killed on a value line by test_release_config_effective | the dumper's call is main's call (D244's second derivations; r4 F3's "every derived value is dumped" as D244 restates it) | round 3 for detach (run_daemon read load's `daemonize` at f5285d1e); the timeout was always the dumper's own (`shutdown_timeout(p, args).value_or(...)` at f5285d1e) |
| F2 | no | gap | main | process::parse returns `max_clients_explicit` (authority main.cc:57, set at :129; relay main.cc:47, :100), and no role prints it. It decides fit_clients' answer (descriptors.hh:37): an explicit `--max-clients` that RLIMIT_NOFILE cannot hold is refused, while the default shrinks with a warning. The Boundary says the dump holds what parse returns (doc :17-19), and census row :150 puts only the RLIMIT half outside. Main's dumper never printed it. | e95196: authority_max_clients_implicit and relay_max_clients_implicit survive _config_effective | Print `process.max_clients_explicit` in both roles, keyed by the `--max-clients` rows (inputs.txt:26, :153). That is two lines, cheapest beside F1's fix. Or name it outside beside fit_clients (doc :24-28, :150). Otherwise a hunt candidate | the dump holds the parse (D244) | |
| N1 | no | nit | this branch | Census row :143 says managed_run holds run_agent's run_managed call. But run_managed's own loader call (managed_host.cc:210) uses `system` again, and nothing holds it. Like :145's provisioning, it is a consumer line under the doc's rule (:30-32). | e95196: run_managed_loader_drops_system survives _config_effective | Add the row ("nothing found: operator-input-doors") | | |
| N2 | no | gap | this branch | The record holds one way the start fails: a nonzero exit (launch_recorder.c returns 3). It does not hold the other, an agent that cannot be executed. That case prints main.cc:217-219's `detent: cannot execute detent-agent: ...` and exits 127 before "startup failed". Every one of launch.sh's ten cases that starts finds a recorder. | launch.sh's cases; main.cc:217-219 | Add a case with neither a sibling nor a PATH entry, or name it outside | | |
| N3 | no | nit | this branch | The record compares exactly (launch.sh:121), so a later release cannot add an argument, a variable or a stderr line to PREV's ten cases. Get's startup messages freeze byte for byte, as detent-get.txt's already do. That follows D244's "the whole environment"; noted so the tag is cut knowing it. | launch.sh:121; cross_version.sh:219-231 | None | | |
| N4 | no | nit | this branch | `open_mode` prints StoreOpenMode's ordinal (disk_store.hh:19: FreshEmpty 0, ExistingManaged 1), so the enum's order freezes with the golden, as color's and color_tier's do. | config_dump.cc:364; config-effective.txt:247, :922 | Print the name, or keep it | | |
| N5 | no | nit | main | The logical `pwd` sites left in tests/release resolve a script's own directory or a BINDIR, CORPUS or FIXTURES argument; none is a root. Examples: config_dump.sh:15, :21-22, :25; launch.sh:15, :19; operator.sh:12; check_fixtures.sh:11, :14; corpus_env.sh:6, :11; fixture_lib.sh:5, :14; cross_version.sh:14-15; config_selftest.sh:12, :40. A checkout reached through a symlink (FreeBSD's default /home) would hand those logical paths to the loaders. Not run. | git grep at f759e47a | Use `pwd -P` there too if a symlinked checkout should pass | | |
| N6 | no | nit | main | Outside tests/release, main's tests still make roots from a logical `$PWD`: tests/detent_agent/test_secrets_mode.sh:8, tests/detent_authority/test_daemon.sh:6, test_daemon_ready.sh:7, test_daemon_sigterm.sh:8 and test_daemon_stop.sh:12, tests/detent_delivery/test_managed_process.sh:14, tests/detent_local/test_delta_plan_scaling_warm.sh:18, :22, and tests/support/test_bound_port.sh:6. | git grep at main and f759e47a | Hunt row: scratch_root for every suite root | | |
| N7 | no | nit | this branch | The door census says imports.sh and doors.sh were "both rerun at the round's head" (doc :158-160). Its proof row cites 261221-214725-258809 and 261221-214731-55da8c at 11a4b0a2 (:192). From 11a4b0a2 to f759e47a, src changes only config.hh, main.cc and managed_host.hh (managed_run's move); reading them, I found no new door. | `git diff --stat 11a4b0a2 f759e47a -- src include` | Rerun both at the landing head (D242), or say "at 11a4b0a2" | | |
| N8 | no | nit | this branch | Round 4's N1 is still open. The door census says each own read has a row (doc :160), but it does not name relay configuration.cc:165 (`absolute`) or generation_file_access.hh:103 (`current_path`). It does not name dl (`dlopen` and `dlsym` in the disk_store, service_runtime and mirror_service objects), and its platform line (:178-179) omits `localtime_r` and `isatty`. | git grep at f759e47a; 258809 | Name each as value domain, platform or host | | |
| N9 | no | nit | this branch | The dumper's hermetic check matches `fork`, `vfork`, `execv*` and `posix_spawn*` (config_selftest.sh:24). It does not match `execl*`, `system` or `popen`, any of which would start a process. | config_selftest.sh:22-26 | Widen the pattern | | |

F1 carries r4 F3's class as D244 restates it ("four rounds found second derivations (the dumper's call
beside `main`'s ...), and the round deletes them"), so the converge item opens at once. It needs no
new mechanism. The fix is the agent role's two lines and their rows, inside the R4 the ruling already
ordered, and this round's two patches are the fails-without tests. F2 is main's. It costs the same two
lines if the lead folds it in before the tag freezes the golden.

## Not run

- managed_settings_ignores_daemonize against test_release_operator. operator.sh:97 starts the real
  agent with `--initialize-managed --daemonize` and waits on it. Under the mutant the run should block
  there until the test's 600-second timeout, which mutant.sh reports as no verdict. A hang is not a
  value line either way.
- The real agent under `--managed` with `--shutdown-timeout-ms`. F1's consequence comes from reading
  main.cc:255, :337 and managed_host.cc:264-265.
- A checkout reached through a symlink (N5).
- FreeBSD: the launch record and the symlinked runs. ci/freebsd-x86_64 was skipped; the launch cases
  ran on Linux and macOS x86_64 in CI, and on macOS arm64 here.
- CI's macos-arm64, the launchd legs and install-macos-arm64 at Detent:ca088ad2: all cancelled before
  any step ran.
- The value domains remain the owner's call (doc :32-33). I did not probe them.
- My session: I ran as a subagent of the lead, not in a session titled `detent · reviewer
  rc5-operator-values design`.

# rc5-operator-values review: design

Commit: f5285d1e3fc4a865f25ccffb70d488241ed43bf4
Verdict: CHANGES
Date: 2026-12-21

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

Round 4 is the whole-mechanism re-review that D242 waits for (architecture review Detent:de35bb27,
sections 2-4). It reads docs/mechanisms/operator-input-freeze.md (D3-D7, the launch's environment,
the door census) and the code that implements it, f487a5e3..f5285d1e. The head's code is
Detent:325e842e (Detent:b9dde87c, Detent:46dd1f41 and main's merge); Detent:f5285d1e changes one
doc line from Detent:c2ac9f80.

The host seam (D4), the carry (D7), D6's revert and the launch plan's program and arguments hold.
Three gaps block. Each is something the design itself names as frozen, and none needs a new
mechanism:

1. F1: start() is checked only where an `exec:` row runs it, and those rows hand down only
   `--config`, PATH and DETENT_GENERATION_DIR.
2. F2: whether get starts the agent at all is neither dumped nor tested.
3. F3: r3 N11 is still open. The doc says it rides with D4-D7, but nothing dumps the managed
   loader under `--system`.

## Evidence I relied on

- Suite 261221-230654-425b34 at Detent:87cffd62, whose code tree is the head's: 258 of 258 passed.
  These include test_release_config_effective, _config_selftest (the D7 carry cases),
  _dumper_hermetic (the dumper's `nm -u` and its RELEASE_DUMP_ROOT refusal), _config_strict,
  _operator and _cli_flags.
- The door census at Detent:11a4b0a2, whose src is the head's (only tests/detent_agent/ and
  test_frames_next_slot.py differ): imports.sh 261221-214725-258809 and doors.sh
  261221-214731-55da8c.
- account_probe 261221-230700-06544a: the golden with and without the system account.
- carry_default 261221-230704-1daa13. Each case checks its exit code and a named line
  (`grep -qxF`):
  - c0: the PASS line (621 values, 350 inputs, 0 new).
  - c1: `carry: corpus file minimal/detent-relay.json gained key mirror.interval_ms`.
  - c2 and c3: `minimal/detent-relay.json: mirror.interval_ms: 250 became 500`, and c3 also shows
    the carry line.
- behavior 261221-230527-cb5ab3 at Detent:fb5e9e99 (the head's code): part A identical over 48
  argument vectors (24 accepted), part B identical over 25 environments.
- The 30 mutant jobs at Detent:b9dde87c. Since then main.cc, config_dump.*, inputs.txt and the
  release tests have not changed. How the four launch mutants were killed:
  - get_launch_no_path: get/launch-path's `cannot execute detent-agent`.
  - launch_drops_generation_dir: get/--generation-dir's `process.launch.argv` line.
  - launch_sibling_ignored: the exec rows.
  - start_scrubs_environment: on three rows the stand-in itself failed, and on one get/launch-path
    printed `cannot execute` (N5).
- CI run 50978038704 at Detent:1cdc65d7 (the head's code) passed every job except
  `ci / macos-arm64`, which was cancelled before any step ran. Docs passed at the head (run
  50981542014). The lead reruns macos-arm64 before landing.

## What I checked myself

Probes are in `.scratch/detent/review-rc5-operator-values-design-r4/` in the home checkout.
make_patches.py writes each mutant from git at f5285d1e (`make_patches.py CHECKOUT COMMIT OUT`), and
probe.sh runs tests/release/compat/mutant.sh for each named test.

| Probe (job) | Mutation | Tests | Result |
|---|---|---|---|
| start_unsets_locations (261221-235945-c2ae46) | start()'s child unsets XDG_CONFIG_HOME, HOME, XDG_STATE_HOME, XDG_RUNTIME_DIR | _config_effective | survived: `MUTANT SURVIVED ... test_release_config_effective passes` |
| start_unsets_managed_config (261221-235947-e8c7c5) | start()'s child unsets DETENT_MANAGED_CONFIG | _config_effective | survived: `MUTANT SURVIVED ... test_release_config_effective passes` |
| start_drops_generation_dir (261221-235948-99ad77) | start() does not hand the plan's `--generation-dir VALUE` to the agent | _config_effective | survived: `MUTANT SURVIVED ... test_release_config_effective passes` |
| start_unsets_detent, the control (261221-235946-31d097) | start()'s child unsets DETENT_GENERATION_DIR | _config_effective | killed on its value line: `row get/launch-env (...): process.launch.env.DETENT_GENERATION_DIR: dropped (was @ROOT@/env-state)` |
| get_never_starts (261221-235949-cfc5ac) | cmd_get's condition (main.cc:378) is never true | _config_effective, _operator, _config_strict, _cli_flags | survived all four: `MUTANT SURVIVED ...` for each |
| managed_system_default (261221-235742-082701) | artifact_mode's default is 0600 under `--system` too (delivery configuration.cc:196) | _config_effective | survived: `MUTANT SURVIVED ... test_release_config_effective passes` |

Each named risk:

1. **D4.** `Host::live` is called by the programs' main() functions (agent main.cc:466, which
   `detent` also compiles; authority main.cc:475; relay main.cc:218) and by two test targets
   (test_reader_capacity and detent-authority-stop-hooked).
   - host.cc compiles once, into detent_cli_host. Every target that compiles a main.cc links it
     (src/CMakeLists.txt:91, 107, 118 and 129; tests/detent_authority/CMakeLists.txt:129).
   - The dumper compiles only main.cc's process namespace and does not link detent_cli_host.
     258809 lists its imports: cwd, env `getenv`, host `isatty`, launch `execvp`,
     openssl-defaults, resolver, tmp, tz and uid. None is `getpw*`, `getgr*`, `setenv`, `putenv`,
     `unsetenv` or `environ`.
   - Each import it does have is there for a reason. `getenv` is how the loaders read the rows'
     variables, `execvp` serves the exec rows, and `geteuid` is config_trust_internal.hh:155's
     owner check.
   - Answered.
2. **D5.** The program and arguments are dumped for every get dump, and absolute() is held by
   get/launch-sibling-relative. The four mutants hold, but two of them survive in another form:
   - start_scrubs_environment as a selective unset.
   - launch_drops_generation_dir as the same drop inside start().
   - The launch condition is not dumped at all.
   These are F1 and F2. I found no such twin for get_launch_no_path or launch_sibling_ignored. A
   fixed PATH or a cwd-relative program would change the values of get/launch-path or the sibling
   rows. That comes from reading, not from a run.
3. **D7.** Answered: carry_default checks values, not only exit codes (above).
4. **Door census.**
   - Own `getenv` sites number 10 at main, 11 at f487a5e3 and 10 at the head, and the head's set
     is main's. The extra one at f487a5e3 is config.cc's TMP-family loop, so eleven-to-ten is
     exactly D6's revert. doors.sh's one UNEXPECTED is that count (B-own-env, against the
     architect's eleven).
   - The table misses readers in two families that the census lists: N1.
5. **Production behavior beyond D6.** None found.
   - The agent reads its four mode flags before the loads. That is equivalent, since no value flag
     accepts a value that starts with `-`, and behavior A shows 48 identical vectors.
   - `Host::live` returns main's values: `/`, `geteuid()`, the getpwnam_r loop moved as is, and
     argv[0].
   - launch_plan plus start match main's launch_agent (main.cc:250-282 at main) in program, argv,
     fork, execvp, wait and messages. I checked this by reading.
   - Three changes are test-only: the RELEASE_DUMP_ROOT refusal (config_dump.cc:126-128), `@UID@`
     rendering as 60123 (config_dump.sh:65), and get/--reader-validation keyed by
     `process.launch.argv`. get's handling of `--reader-validation` is main's (main.cc:111-112;
     :244-245 at main).

behavior.sh's parts C-E printed values and gave no verdict:

- Part C listed env-like strings and `nm -u` per binary, and part D listed each parser's observed
  lists. imports.sh, doors.sh and coverage's observe lines now give those a verdict, so no check is
  lost.
- Part E ran the real `detent get` by bare name through PATH and recorded whether a stand-in
  started. It had no verdict either, but it was the only run of the real binary's launch path.
  Nothing replaced it, and that is F2.

The launch, D5's mechanism, state by state:

| State, event | Code (agent main.cc) | Held by |
|---|---|---|
| A read finds a generation: no start | :376 | operator.sh's get cases |
| Unavailable, a managed source, not `--system`: get starts the agent | :378 | nothing (F2) |
| Unavailable, under `--system` or with no managed source: no start | :378 | nothing. The dump prints a plan for none:get and get/--system (F2) |
| The plan: program and arguments | launch_plan :189 | `process.launch.program` and `process.launch.argv`, every get dump |
| execvp: PATH, the sibling, absolute() | start :216 | get/launch-path, -sibling, -sibling-relative |
| execvp: the arguments handed over | start :208-211 | `started_argv` in four exec rows, which forward only `--config` (F1) |
| execvp: the environment handed over | start, inherited | `env.DETENT_*` and `env.PATH` lines. The exec rows set only DETENT_GENERATION_DIR and PATH (F1) |
| The agent cannot be executed, or exits nonzero | start :217-226 | a mutant's `does not load` only; no golden line |
| The startup error is printed unless `--default` | :385-387 | nothing (F2's check covers it) |
| Waiting for the first generation (180 s) | :381-384 | a constant, not an input: outside |

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | gap | this branch | D5 checks start(plan) only where an `exec:` row runs it, and those rows hand down only what their bases have. The four rows (inputs.txt:377-380) forward no flag but the base's `--config` and set no variable but PATH and DETENT_GENERATION_DIR. The dumper keeps only the `env.DETENT_*` and `env.PATH` lines (config_dump.cc:474). So a start() that drops what get hands its agent passes every row. Where it matters: get/env:XDG_CONFIG_HOME finds its file only through that variable (config-effective.txt:1067, :1070) and launches `detent-agent --daemonize --quiet` with no `--config` (none:get's argv, :620; the row prints no launch line). The agent then has a source only through the inherited variable: compare row/agent/env:XDG_CONFIG_HOME (:985) with none:agent's `process.managed=none` (:597), which main.cc:300 refuses as "no source configured". DETENT_MANAGED_CONFIG is the same: it picks the agent's source over the file's (:968). r3 F3 asked for rows get/launch-env (DETENT_MANAGED_CONFIG and DETENT_GENERATION_DIR) and get/launch-config-home. The head has get/launch-env with DETENT_GENERATION_DIR alone and no launch-config-home. D5's "the inherited environment is frozen by the env rows" (doc :53-54) holds each program's own parse, not what start() passes from one to the other. | Probes start_unsets_locations, start_unsets_managed_config and start_drops_generation_dir, against the control start_unsets_detent (jobs above); config_dump.cc:474; inputs.txt:377-380 | Run start(plan) in every get dump (`exec:` on every get base and row). Keep `env.NAME` for each variable get's coverage names (`inputs get`, the location variables its parsers report, the logger's), not only DETENT_* and PATH; an allowlist by name keeps the dumper's and the shell's own variables out on every platform. Each get/env:NAME row then keys `process.launch.env.NAME`, and each forwarded get/--FLAG row keys `process.launch.started_argv`. Fails-without: the three probes | every accepted input has a check that holds it (r3 F3's: a repeat) | |
| F2 | yes | gap | this branch | Nothing dumps or tests whether get starts the agent. The condition, main.cc:378 (`DETENT_UNAVAILABLE && !system && managed`), sits inside `#ifndef DETENT_PROCESS_SETTINGS_ONLY` (main.cc:230-505), which the dumper does not compile. The dump prints a plan for every get dump, including the two where get starts nothing: none:get, with no managed source (config-effective.txt:615, :619-620), and get/--system (:1043). No test runs get's start. operator.sh starts its agents itself (operator.sh:93, :124), test_reader_scenarios' agent.json is `{}` (test_reader_scenarios.cc:161), and the quickstart's get never opens managed.json (QUICKSTART.md:110). So a release whose get never starts the agent passes D9, and get stops honoring `--managed`, DETENT_MANAGED_CONFIG and managed_path the way release 1 does. f487a5e3's D5 had the condition (`starts_agent(settings)`, `process.launch=none` under get/--system, mutant launch_when_system; doc :64, :190 there). The head drops it, and neither the doc nor the journal rules on it. | Probe get_never_starts (job above); main.cc:230, :378, :505 | Add a check of the real binary in a D9 leg. cross_version.sh:231 runs PREV's operator.sh on HEAD's binaries. In operator.sh, run `detent get` with a managed source and no running agent, and require the agent it starts (a sibling stand-in's record, or the value the started agent publishes). Under `--system` and with no managed source, require that none starts. This is behavior.sh's part E with a verdict. Beside it, f487a5e3's `starts_agent` as `process.launch=none` keeps the golden from printing a plan get never runs. Fails-without: get_never_starts, and launch_when_system for `--system` | every accepted input has a check that holds it (r3 F3's: a repeat) | |
| F3 | yes | gap | this branch | Nothing dumps `--system`'s effect on the managed loader's options. The dumper's managed role always passes system=false (config_dump.cc:355-356). The agent passes `g_settings.system` to run_managed (main.cc:313-317), and run_managed passes it to load_managed_options (managed_host.cc:210), but the agent role dumps none of those options. The loader's one use of `system` is artifact_mode's default: 0644 under `--system` (delivery configuration.cc:196), so that readers running as other users can open the store's artifacts. The golden holds only 384 and 416 (config-effective.txt:260, 294, 530, 892). The Boundary freezes "the role options its loader returns" (doc :15). This is r3 N11. The doc says it rides with D4-D7 (doc :125-126), but nothing changed. | 261221-235742-082701: managed_system_default survives test_release_config_effective | Dump managed under `--system`, as r3 N11 proposed: the managed role takes `--system`, and a row keys `artifact_mode=420`. Fails-without: managed_system_default | every derived value is dumped (r3 N11's) | |
| N1 | no | nit | this branch | The census table says "Each own read has a row" (doc :87). Two families in the census have readers it does not name. cwd: relay configuration.cc:165 (`absolute(configuration)`, in detent_relay_config) and generation_file_access.hh:103 (`current_path`, in prepared_reader.cc.o and reader core.cc.o); config.cc:202 and :207's relative values have no row, as a value domain. dl: `dlopen` and `dlsym` in disk_store.cc.o, service_runtime.cc.o and mirror_service.cc.o, from completion's posix_volume.h:177-193 (IOKit and CoreFoundation by absolute path). dl appears neither in the table nor on the platform-door line (doc :105-106), and that line also omits `localtime_r` and `isatty`. The architecture review's Q1 list names `dlopen` and `localtime_r`. | 258809, lines 4-19, 46, 73, 115-118 | Name each one as value domain, platform or host | | |
| N2 | no | nit | this branch | The doc's map says "N1, N2, N6, N8 and N10-N11 ride with D4-D7" (doc :125-126), but three of those did not ride. N8's run-time values (the authority's stop grace; the generation directory's 0755 or 0700, managed_host.cc:237) are named neither Frozen nor Outside. N10's CONFIG is still passed twice (config_dump.sh:72-73). N11 is F3. Two notes are missing from the map: N4 (D7's premise "minimal/ holds required keys only", doc :60, while minimal/detent-agent.json holds the optional managed_path and publisher_user) and N5 (config_dump.cc:8-10's frozen-surface sentence does not name the dumper host's constants, though PREV's golden holds 60123-60125). | file:line | State each one as fixed or ruled | | |
| N3 | no | nit | this branch | D4 no longer pins OPENSSL_CONF. f487a5e3 had `OPENSSL_CONF=@ROOT@/system/openssl.cnf`, an empty file (doc :56-57 there). config_dump.py:163-170 now sets none, so the dumper's SSL_CTX_new reads the host's openssl.cnf. That is outside by Q1, and the golden prints certificates by SHA-256, so it changes only if a host's configuration refuses the test certificates. | config_dump.py:163-170 | Keep the empty pin for hermeticity, or say why it went | | |
| N4 | no | nit | this branch | `ACCOUNT=$(id -un)` (config_dump.sh:30) has no reader in tests/release/compat since the account placeholder went. | git grep | Delete it | | |
| N5 | no | nit | this branch | start_scrubs_environment is killed on three rows by the stand-in itself: `line 9: : No such file or directory`, since RELEASE_DUMP_STARTED was emptied. On the fourth row it is killed by `cannot execute detent-agent`, since PATH is gone. A `process.launch.env` line never kills it. The A8 standard (doc :160-161, "never a setup line") holds only through the fourth row. | 261221-215336-535a0e | With F1's fix, add start_unsets_detent (this round's control) as the environment's mutant | | |
| N6 | no | nit | this branch | Seven of my probe jobs gave no verdict: 261221-234911-b04077, -234912-c248d9, -234913-a8c320, -234914-f3473e, -234915-0a3050, -235613-20a49e and -235615-eb3fb7. zsh did not split their arguments, so mutant.sh stopped at `patch does not apply`. `campaign status` lists them as failed at this code. The probe table's jobs supersede them. | their logs | Ignore them | | |

F1 and F2 carry r3 F3's class, which r1's F2 also had, and F3 carries r3 N11's. So the converge
item opens again. All three are items D242 already names ("the launch as a value with its
environment") or notes the architecture review folded into this round. None calls for a new
mechanism: each closes with rows, a filter, a dumper argument or an operator.sh case, and this
round's probes are their fails-without tests.

## Not run

- Every probe ran on macOS. Linux's /bin/sh (dash) exports a different set of its own variables,
  which is why F1's fix keeps variables by name.
- The real detent-agent was not started without its inherited environment. F1's consequence comes
  from the golden's own agent lines (:597, :968, :985) and main.cc:300.
- F2's operator.sh case is not prototyped. Whether a symlinked or copied `detent` can start a
  sibling stand-in, or whether the case should start the real agent and read its value, is the
  contributor's choice.
- The value domains (relative paths, symlinked argv[0], empty TMP-family values) remain the owner's
  open call. I did not probe them.
- CI's macos-arm64 at the head's code: cancelled before any step (run 50978038704).
- My session: I ran as a subagent of the lead, not in a session titled `detent · reviewer
  rc5-operator-values design`.

# rc5-operator-values: journal history

Doing entries trimmed from the journal, oldest first.

- Input table (the first artifact): `tests/release/fixtures/config/inputs.txt`, one row per
  input of detent, detent-agent, detent-authority, detent-relay and the managed file: ID, BASE
  dump set, INPUTS (flag, `env:`, `key:`, `place:`), the dump KEYS it changes, and the parser
  site file:line. Built from the parsers (main.cc process namespaces, logging.cc, config.cc
  location functions, reader_capacity.cc, the loaders' `fields()` lists), not `--help`.
  Exclusions are `exclude ROLE KIND NAME: reason` lines at its end (--config, --help/-h,
  --version, removed --workers/DETENT_AUTHORITY_WORKERS, the STOP_AT/STOP_SIGNAL hooks,
  agent --quiet, get's --hash/--switch/--default lookups and --reader-validation, the
  detent-agent keys detent get never reads).

- Mechanism (0485c9d3, unbuilt): each process namespace exposes the flag and variable lists its
  parser runs on; `release_config_dump ROLE FILE|- [ARGS...]` dumps flags, variables and keys
  (roles authority, relay, managed, agent, get) and `inputs ROLE` lists them; config_dump.sh
  reads CORPUS/inputs.txt, dumps each row, requires each KEYS line to differ from the BASE dump
  and the role's minimal dump, records `row/ID: key=value` lines in config-effective.txt
  (`--record`), and checks HEAD's row dump against PREV's base overlaid with the row's lines.

- Fix round 1 (9b02d9ac and the working tree): observer lists, TMP/TEMP/TEMPDIR, -vvv, system mode,
  carry, UID by key; then D236's logger environment (logging.cc kLoggerVariables, LOGGER_SOURCES
  match, rows for all six per daemon), stale exclusions of unlisted inputs dropped, SITE lines refreshed.

- Committed 6747dd8a (logger environment, goldens; record probe 261221-164324-c9df3c recorded
  them, probe 261221-164558-eb2181 passed config_effective at that tree and killed
  logger_variable_unlisted); merged main 4e8b61e8 (site docs and tests/docs only).

## Round 2 follow-up (moved 2026-12-22, round 3 start)

- Round 2 (D242, architecture review de35bb27 sections 3-4): docs/mechanisms/operator-input-freeze.md
  keeps D3-D7, the launch environment, the door census table and the fix table ("Fixes and what each
  ends": fix, what it ends, the job that proves it). Code: D4 host seam, D5 launch, system-location
  rows (c5e74e26); stop-hooked link, refusal test, golden (3b3f8933); mutants (11a4b0a2).
- Lead ruling on the block: detent-authority-stop-hooked links detent_cli_host
  (tests/detent_authority/CMakeLists.txt:129). Class: every target compiling a program's main.cc
  links detent_cli_host, release_config_dump does not. Sites (grep of every CMakeLists.txt and
  *.cmake for main.cc and ../src sources): detent-agent, detent-reader, detent-relay,
  detent-authority (src/CMakeLists.txt), detent-authority-stop-hooked: all five link it; the dumper
  does not (test_release_dumper_hermetic). Outside the file set, for the lead: test_reader_capacity
  (tests/detent_agent/CMakeLists.txt) compiles no main.cc but takes Host::live by
  `#include "../../src/detent_cli/host.cc"` in test_reader_capacity.cc (a compiled copy, not
  inline or weak); the one shape would link detent_cli_host there instead. Not changed: the target is
  outside the file set.
- Census at 11a4b0a2: imports.sh 261221-214725-258809 passed; doors.sh 261221-214731-55da8c exit 1
  on one expectation only, B-own-env: the architect's fixed eleven (at its commit) against ten now.
  The missing read is round 1's TMP-family getenv loop, which D6 reverted (config.cc's six getenv
  equal main's). Every own read has a census row; added rows for reject_removed_options
  (DETENT_AUTHORITY_WORKERS) and the geteuid ownership refusals.
- Round 2 follow-up (lead, after the b9dde87c jobs): carry_default's FAILs are c3's, the control,
  working: 250 is the head's default (src/detent_relay/configuration.cc:100, golden
  release-1/config-effective.txt:499 `minimal/detent-relay.json: mirror.interval_ms=250`); 500 is the
  probe's own synthetic 1.2 (its perl edit of that line). PREV's minimal file sets no interval_ms, so
  HEAD-1.2 on it reads 500: the detector, not a carry defect. The job's exit 1 came from r2's pre-D7
  EXPECTs: c1 (1.1 adds the key to minimal/) expected pass, and D7 refuses it
  (tests/release/compat/config_dump.py:442): `FAIL config-effective: carry: corpus file
  minimal/detent-relay.json gained key mirror.interval_ms; minimal/ keeps PREV's keys`; c2 (1.2 after
  that refused 1.1) passed only on a 1.1 that cannot land. The quest's copy
  (.scratch/detent/rc5-operator-values/carry_default.sh) expects c1's refusal, drops the impossible c2
  for 1.2 on PREV's own corpus, adds a pass control c0, and each case must show its named line.
- behavior.sh: part B builds main's tree (`--ref MAIN=`) in its own build directory and compares main's
  dumper and detent-agent with the head's (UID leaf normalized); value lines asserted (TMPDIR, TMP,
  TEMP, TEMPDIR chosen, XDG_RUNTIME_DIR, --status naming the XDG config file). Part A was vacuous at
  b9dde87c (0 of 48 accepted: no RELEASE_DUMP_ROOT); now it sets it and a config-free HOME and requires
  >= 20 accepted and >= 3 log levels. Parts C-E (print-only, no verdict) dropped: the census covers them.
- test_reader_capacity links detent_cli_host and includes host.hh (46dd1f41). Main merged (325e842e).

Examined at 87cffd62 (code 325e842e plus docs): suite 261221-230654-425b34 passed (258/258, tagged A4,A8);
account_probe 261221-230700-06544a passed (no-account, account-exists); carry_default
261221-230704-1daa13 passed: c0 pass control shows `PASS ... 621 effective values and 350 operator inputs
..., 0 new`, c1 shows D7's refusal line, c2 and c3 show `minimal/detent-relay.json: mirror.interval_ms: 250
became 500`; behavior 261221-230527-cb5ab3 passed: A identical (48 vectors, 24 accepted, 3 log levels), B
identical (25 environments, 19 runtime directories), values shown. Probes before it: carry
261221-225241-1c814e passed; behavior 261221-225243-f92e0c failed (A vacuous: my malformed user config
under HOME; fixed with a config-free HOME). Build 261221-230657-c692ae.
Examined at b9dde87c: account_probe.sh 261221-215159-8ce066 passed (no-account and account-exists:
621 effective values, 350 inputs, 0 new). carry_default.sh 261221-215201-bffdab exit 1, as D7
designs: c1 (1.1 writes mirror.interval_ms 250 into minimal/) is refused, "minimal/detent-relay.json
gained key mirror.interval_ms; minimal/ keeps PREV's keys", so c2's hidden default (1.2: 500) has
no carried 1.1 to ride on; c3's control fails on the 250 -> 500 lines. The probe's EXPECT lines are
r2's pre-D7 ones (c1 pass, c2 fail). behavior.sh 261221-215203-c78459 exit 125: part A identical
(48 vectors); part B SETUP, main's config.cc does not link against D3/D4's Host signatures. D6 by
inspection: `git diff main -- src/detent_cli/config.cc` keeps temp_directory_path; its only
temp-related changes are geteuid -> host.uid and the reported kRuntimeVariables list.
Examined: record probe 261221-214459-ad7b57 (passed: 13/13 release ctests, golden re-recorded);
print probe 261221-213635-1bfe8c (passed); record probe 261221-213750-b6bb4a (failed: the stop-hooked
link, fixed in 3b3f8933); census 261221-214725-258809, 261221-214731-55da8c (above). Review r2 probes
(failing by design, each showing a finding): 261221-175037-61398d (F3, F4), 261221-175357-0eb665 (F1),
261221-180823-e7d798 (F5). Superseded: suite 261221-172621-9f97d1 and its A8 jobs at 3dec6c78.

## Round 3 (moved from the journal at round 4)

- Round 3 (D244, Detent:424df19b; architecture r2 Detent:68de23ef, sections 3.1-3.4 and 4). Main merged
  (04cecf3f, docs only). The R4 prototype 261222-011852-853c35 is still queued (no log); R4 is proven by
  this round's own jobs. Open findings it closes: design r4 F1-F3, correctness r3 F1.

| Row | Sites | Test | Mutants (each a `--fails-without` job) |
|---|---|---|---|
| R1 root helper | `scratch_root NAME` in tests/release/services/scratch.sh (sourced by lib.sh and the scripts that do not source lib.sh); the 12 `mktemp -d "$PWD/.scratch/..."`: compat/ config_selftest, cross_version, record_guard, ctest_mutant_check, comparators_check, prev_mutant, cli_flags, corpus_env, fixtures_mutated, fixture_lib, config_dump; services/unmanaged | test_release_config_selftest gains DUMPER BINDIR: from `ln -s real link; cd link` it runs config_dump.sh's golden check and launch.sh's seven cases, each must PASS | scratch_root_logical (killed by the launch cases) |
| R2 dump half of D5 out | config_dump.cc get's launch block, `RELEASE_DUMP_ARGV0`; config_dump.py STAND_IN, `argv0:`/`exec:`; inputs.txt's 4 launch rows; get/--reader-validation KEYS `-`; `exclude get env PATH` naming the record; the 36 golden lines | test_release_config_effective; test_release_dumper_hermetic's import check gains fork and execv | dumper_starts (the get role runs start(plan); killed by dumper_hermetic); get_validation_refused (its row, by reading) |
| R3 launch record | compat/launch.sh (seven cases; `--store CONFIG KNOB` the three store cases), compat/launch_recorder.c (compiled by the script), goldens operator/detent-launch.txt and detent-launch-store.txt; operator.sh runs both | test_release_operator (D9: cross_version.sh:231 runs PREV's operator.sh) | re-pointed: get_launch_no_path, launch_drops_generation_dir, launch_sibling_ignored, start_scrubs_environment, launch_reader_validation_dropped; new: get_never_starts, start_unsets_locations, start_unsets_managed_config, start_drops_generation_dir, get_starts_under_system, get_starts_without_managed, get_starts_with_value, get_starts_on_missing |
| R4 managed run | `process::managed_run(settings, args)` (main.cc, ifndef DETENT_READER): file, directory, open mode, `--system`, ManagedSettings (moved to config.hh); run_agent calls it; the dumper's managed role takes `- --managed FILE [ARGS]`, parses with `process::load`, prints `directory` and `open_mode`; the agent role's shutdown timeout through its part `managed_settings` | test_release_config_effective: rows managed/--system (artifact_mode=420) and managed/--initialize-managed (open_mode); correctness r3's differential.sh rerun at the head (207 vectors equal main's) | managed_system_default; managed_run_ignores_system, managed_run_ignores_initialize, managed_run_other_directory, managed_settings_drops_timeout |
| R5 doc | docs/mechanisms/operator-input-freeze.md: Boundary per 3.4, 3.2's table, the consumers' census with its last column | the docs check | none |

  Classes (one line each) and their sites:
  - design r4 F1/F2 (class: every accepted input has a check that holds it; site: the launch): the
    record holds start whole (argv, environment, started or not) on the shipped binary; F1's sites are
    argv (sibling-every-flag), environment (environment, file-under-home), program (path-bare,
    sibling-relative-default); F2's are the condition's three terms (no-start-system,
    no-start-no-managed, store cases).
  - design r4 F3 (class: every parsed value main passes on is the dump's through main's own call;
    sites: run_managed's four arguments and ManagedSettings): R4's function, a mutant per argument.
  - correctness r3 F1 (class: placeholders are deterministic on every host; sites: every harness root
    handed to a shipped binary or a golden, the 12 mktemp sites): R1's helper.

- Coded R1-R5 (d4189512; mutants eb27bc5a). Probe 261222-021536-d930f2: the managed/--system row on
  full/managed.json did not change artifact_mode (full sets 384); the row's base is minimal/. Probe
  261222-033611-348933 recorded the goldens (config-effective: 36 lines out, 13 in; detent-launch.txt 7
  cases, detent-launch-store.txt 3; detent-get.txt unchanged) and passed 13 of 13 release ctests. Was: scratch.sh
  and the 12 sites; the dumper's launch out, its import check with fork/execv*/posix_spawn* and the managed
  role's root refusal; launch.sh, launch_recorder.c, operator.sh's two calls; managed_settings and
  managed_run in main.cc (ManagedSettings moved to config.hh), the managed role on `- --managed FILE`,
  rows managed/--system and managed/--initialize-managed; the doc's Boundary, D3, D5, the dumper's own
  derivations, the census of consumers; README rows. Mutant patches come from
  .scratch/detent/rc5-operator-values/mkmutants3.py (and mkmutants.py for the five re-pointed) after commit.
- Round 4 (D245, Detent:fabb7628; architecture r3 Detent:76e42429, section 4 R1-R4; design r5
  Detent:adfce090 CHANGES). Main merged (5dbfecd0, campaign files only). Round 3 moved to the history
  file. The architect's probes 261222-054405-51250c, -054406-5f4f4e, -054716-d43cb4: still queued, no
  log at the start (never rerun); the round's own mutant jobs decide R3.

| Row | Sites | Test | Mutants (each a `--fails-without` job, A8) |
|---|---|---|---|
| R1 agent role reads managed_run | config_dump.cc agent role: its `managed_settings(p, args)` call goes; `managed_run(p, args)` once, `process.shutdown_timeout_ms` and new `process.detach` from `.settings`; its refusal (none:agent, no managed source) printed as `process.managed_run=refused: <main's message>` in place of the two; `process.daemonize` stays load's | test_release_config_effective: agent/--daemonize KEYS gain `process.detach`; agent/--shutdown-timeout-ms and agent/key:shutdown_timeout_ms keep theirs; none:agent rows that place a managed file gain both lines; differential.sh rerun (A 207/207; B differs only on `agent agent-plain.json` with no DETENT_MANAGED_CONFIG) | managed_run_default_settings, managed_settings_ignores_daemonize (design r5's r5/patches/); managed_settings_drops_timeout stays killed |
| R2 max_clients_explicit | config_dump.cc authority and relay roles: `process.max_clients_explicit`; inputs.txt rows authority/--max-clients:minimal and relay/--max-clients:minimal on the minimal bases, KEYS `process.max_clients process.max_clients_explicit` | test_release_config_effective (full bases print true, minimal false) | authority_max_clients_implicit, relay_max_clients_implicit (r5/patches/) |
| R3 loader copies | config_dump.cc managed role: `view_limits.records`, `.namespaces`, `.strings`, `.overrides` (configuration.cc:186-189); authority role: `configuration` (node.configuration.configuration, service_options.cc:239); KEYS of managed/key:image_limits.records, .namespaces, .string_bytes, .overrides and authority/key:group gain them | test_release_config_effective | managed_view_records_copy, managed_view_namespaces_copy, managed_view_strings_copy, managed_view_overrides_copy, authority_configuration_group_copy (architecture r3's patches/) |
| R4 doc | operator-input-freeze.md: the Boundary over fields (3.3), the census of fields (3.2) beside the census of consumers, D3's agent-role sentence, consumers' rows (run_managed's own loader call: design r5 N1) | the docs check; the design re-review counts fields | none |

  Class (design r5 F1, F2; architecture r3 section 2), one line: every field of what main's own calls
  return (`parse`, `load`, `managed_run`, the three loaders) is a dump line read from that value, or is
  outside by one of four criteria the doc states. Sites: ManagedRun.settings (detach, shutdown_timeout:
  R1), authority and relay Settings.max_clients_explicit (R2), ManagedOptions view_limits' four copies
  and ServiceOptions node.configuration.configuration (R3); every other field is in the doc's census (R4).


- Coded R1-R4 (c1e9fefb). Probe 261222-061446-2c1c64 recorded the golden and passed 10 of 10 config and
  operator ctests. Golden: none:agent's `process.shutdown_timeout_ms=35000` became
  `process.managed_run=refused: no source configured; ...`; every agent set gained `process.detach`;
  the authority and relay sets `process.max_clients_explicit` (full true, minimal and voter false); the
  authority sets `configuration=@GROUP@`; the managed sets the four `view_limits.*`; rows
  agent/env:XDG_CONFIG_HOME and agent/env:HOME gained both managed_run lines. The nine mutants are the
  reviewers' patches, copied as is (each applies at c1e9fefb).


- Round 4 jobs at 1a94cb93: suite 261222-062002-cfa4f4 passed; the nine mutants 261222-062009-8bd39c ..
  -062050-186987 gave NO VERDICT (exit 126, "can't open patch"): the patches were not in c1e9fefb (the
  add ran against the home's paths). Committed in bcdf11d6; the nine are resubmitted. Differential
  261222-062113-670186 (MAIN=d0558c38), read whole: "A: 207 of 207 vectors identical"; "B: 38 of 39
  identical", the one difference `DIFFERENT B agent agent-plain.json []` with only
  `-out: process.shutdown_timeout_ms=35000` (main's dumper printed it, main's binary never computes it:
  D245's expected change); exit 1 by the script's rule on any difference.


- Round 5 (correctness r4 CHANGES, design r6 N1/N2) at 428f5859, after merging main (d262a55c). Probe
  261222-093347-3742ea (the built detent beside the stand-in) settled F2(a)'s case table: with a
  managed source and no store, `Bad!Name`, `knob`, `svc:` read invalid_name and start nothing; `:knob`
  and DETENT_READER_MAPPING_BYTES=4096 fail detent_open (invalid_argument), a 0777 generation
  directory and `--publisher-user 0` fail it (untrusted): get exits before the read. Probe
  261222-094311-e5474d re-recorded the goldens (13 and 3 cases) and passed 7 of 7 release ctests,
  test_release_harness_selftest included.


- Round 5 jobs at 384b458d (code 428f5859): suite 261222-094603-cdc058 (--for A4,A8); mutant_selftest.sh
  261222-094605-dd7dd3 (A8, V0-V2); fails-without (A8) by test_release_operator: get_starts_on_failed_read
  -094607-f02b93, launch_sibling_canonical -094610-83ebcd, launch_argv_order -094612-a46b56,
  launch_child_chdir -094614-2b0a29, launch_child_umask -094616-fa56ea, launch_child_fd_leak
  -094618-217931; by test_release_harness_selftest: setup_wrapped_operator -094620-453e93,
  setup_wrapped_operator_store -094622-ace622, setup_wrapped_selftest -094624-16875c, setup_count_line
  -094626-d934bd, setup_named_first -094628-173b82, setup_cli_unmarked -094630-357ed9,
  scratch_root_cdpath -094633-b45c2f.


- Round 5 read so far, each log grepped whole: suite 261222-094603-cdc058 259/259; mutant_selftest
  261222-094605-dd7dd3 exit 0 (V0 `MUTANT SURVIVED`; V1, V2 `NO VERDICT ... failed on a harness setup
  line: FAIL launch: setup: launch_recorder.c does not compile`); MUTANT KILLED on record lines:
  get_starts_on_failed_read (no-start-invalid-name `started yes`), launch_sibling_canonical (`start
  <root>/real/detent-agent`), launch_argv_order (`argv[1]=--quiet`), launch_child_chdir (`cwd /`),
  launch_child_umask (`umask 0077`), launch_child_fd_leak (`fd 3 character`). The seven harness
  mutants wait behind another campaign's strict hold.

## Rulings of rounds 1-3 (moved from the journal in round 6)

- Round 3 R1: `scratch_root` lives in tests/release/services/scratch.sh, which lib.sh sources; the eight
  sites whose scripts do not source lib.sh source scratch.sh alone (lib.sh installs `set -E`, an ERR
  trap and its own fail/pass). One function, one place.
- Round 3 R3: the cases are launch.sh's, which operator.sh runs (so D9 runs them through cross_version.sh's
  operator.sh line): seven with no store, three with `--store`, two goldens. `env -i` sets argv[0] (no
  perl: FreeBSD's base has none); a 30 s watchdog ends a get that would wait for a generation.
- Round 3 R4: `managed_run` holds run_agent's `!managed` refusal (its precondition) and calls
  `managed_settings` (detach, shutdown timeout); `--system` with `--daemonize` stays in run_agent, so the
  checks run in main's order. (Its second half, the agent role's own `managed_settings` call keeping
  none:agent's shutdown line, is overruled by D245: round 4 R1.) In a build without the managed
  agent, a bad shutdown timeout is now refused before "managed agent support is disabled" (an error text
  in a build release 1 does not ship).

- Follow-up: test_reader_capacity's link is a shape change (one way to get Host::live), not a behavior
  fix: the suite building and running it is its test; no new check (the structural lint is deleted).
- Follow-up: the r2 probes the evidence cites run from the quest's copies in
  .scratch/detent/rc5-operator-values/ (build.sh, carry_default.sh, behavior.sh); account_probe.sh is the
  reviewer's, unchanged.

- Round 2: the dumper refuses to run without RELEASE_DUMP_ROOT (a root `/` would read the host's
  system files); test_release_dumper_hermetic runs each role without it (mutant dump_root_default).
  Dumps run with PATH=/usr/bin:/bin and cwd ROOT, so launch lines are host-independent.
- Round 2: the corpus's @UID@ renders as 60123, the dumper host's UID (mutant corpus_uid_host).
- Round 2: get/--reader-validation keys process.launch.argv: get forwards the flag to the agent it
  starts (mutants get_validation_refused, launch_reader_validation_dropped).
- Round 2: tmp_fallbacks.patch and uid_whole.patch deleted: the code they mutated is gone (D6's
  hand loop; D4 removes the UID placeholder). minimal_key_added.patch is D7's mutant.
- Round 2 (lead's ruling): `Host::live` is host.cc's, library `detent_cli_host`, linked by every
  target compiling a program's main.cc and not by release_config_dump; the struct is host.hh's.
- Round 2: the stand-in writes `/usr/bin/env` whole; the dumper keeps the DETENT_* and PATH lines.
- Round 2: the dumper's command line is release 1's frozen surface, so its Host and argv[0] arrive as
  RELEASE_DUMP_ROOT and RELEASE_DUMP_ARGV0 (set by config_dump.py), not new arguments.
- Round 2: `process.system_publisher` stays keyed (`_detent` on macOS, `detent` elsewhere).
- Round 1, standing: one coverage mechanism, `detent::internal::input_observer`
  (json_fields_internal.hh); the table lives in the corpus (`tests/release/fixtures/config/inputs.txt`)
  and D9 runs PREV's config_dump.sh on PREV's corpus; carry option (a); the pinned logger's six reads
  are inputs (LOGGER_SOURCES match); TLS contexts dump by digest; A8 families as in the fix table.

## Round 5's Next and class lists (moved in round 6)


1. The lead's correctness and design re-review of round 5 (428f5859); fold findings by id.

F1's class, "a mutant is killed only by a FAIL on a value or record line; a setup failure gives no
verdict". Sites, each with its test (test_release_harness_selftest = H; mutant_selftest.sh = V):
mutant.sh:63's rule, now verdict.sh `fail_verdict` (H's fail_verdict cases; mutant setup_named_first;
V1, V2); operator.sh:23 (H "operator.sh's first launch"; setup_wrapped_operator); operator.sh:118 (H
"beside the store", CC that compiles once; setup_wrapped_operator_store); config_selftest.sh:83
symlinked (H "config_selftest.sh's launch cases"; setup_wrapped_selftest); config_selftest.sh:71 and
:89 count lines and :43 golden (H "a missing golden"; setup_count_line); cli_flags.sh:76/78/81
unmarked missing binaries and :108 count line (H "cli_flags.sh without binaries"; setup_cli_unmarked);
launch.sh's own :28/:31/:107/:120 setup lines (H "launch.sh without a C compiler"). The scripts
mutant.sh scores for this quest: test_release_operator, _config_selftest, _config_effective,
_dumper_hermetic, _config_strict, _cli_flags (job list). config_dump.sh/.py, config_strict.sh and
corpus_env.sh mark every setup failure `setup:` and print no wrapper or count line: no change.
Outside: prev_mutant.sh:58 skips setup lines like the old rule (cross_version's own scorer, not
mutant.sh's) and lib.sh's `harness:` lines (F3): the lead's hunt rows.

F2's class, "every field of the exec get makes, and every input of its start decision, has a case or
a doc row". The recorder writes the file that runs (the platform's image path, resolved), argv,
cwd, umask, descriptors below 64 with kinds, the sorted environment, one `start` per exec (appended:
r4's note on a second start). get sets none of cwd, umask or descriptors (start() is fork+execvp; the
reader opens O_CLOEXEC), so the record shows the inherited ones: launch_case fixes umask 0027 and
closes 3-63. The inputs' table is operator-input-freeze.md D5 ("The inputs of get's start
decision"): each read result class, argv[0] bare/relative/absolute/symlinked/dotted, PATH, flags,
variables, cwd, umask, descriptors. Mutants (each test_release_operator): get_starts_on_failed_read,
launch_sibling_canonical, launch_argv_order (r4's, as is), launch_child_chdir (r4's M4),
launch_child_umask, launch_child_fd_leak.

## Round 5's Result (moved in round 6)

Round 5 (428f5859): F1 verdict.sh's `fail_verdict` (any setup line is no verdict), sourced by
mutant.sh; wrappers in operator.sh and config_selftest.sh print the child's lines; count lines lose
FAIL; cli_flags.sh marks setup. Tests: test_release_harness_selftest (ctest) and mutant_selftest.sh
(V0-V2, a job). F2 launch_recorder.c records each exec whole (image, argv, cwd, umask, descriptors,
sorted environment, a `start` per exec); launch.sh's 13 + 3 cases and the inputs table in
docs/mechanisms/operator-input-freeze.md D5. F4 `CDPATH='' cd` in scratch_root. N1, N2: census rows.

# rc5-operator-values: journal

State: waiting on jobs 261222-034134-9a4b40 261222-034147-9e1f2c 261222-034152-2e4dbb 261222-034156-0eeef7 261222-034201-af7f03 261222-034206-fa9890 261222-034210-849bcf 261222-034215-a591e8 261222-034219-ba5ccf 261222-034224-4accfb 261222-034228-d90ebb 261222-034232-f19a26 261222-034237-1cb019 261222-034241-2e4721 261222-034246-12ffba 261222-034250-19f10f 261222-034255-a7f1a6 261222-034259-62ed41 261222-034304-bc4548 261222-034308-e9ee5c 261222-034313-51f7ab 261222-034318-949615 261222-034329-1794db
Quest: .campaign/detent/quests/rc5-operator-values.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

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

## Next

1. Read every job's log whole when they end: the suite 261222-034134-9a4b40 (A4,A8), the 21 mutants
   (A8, `--fails-without`), differential 261222-034329-1794db (A4: 207 vectors and the dumpers' 39 cases
   equal main's). Then the lead's design re-review of the round.

Pending at f759e47a (code d4189512, mutants eb27bc5a, main 54d1f583 merged):
- scratch_root_logical against test_release_config_selftest: 261222-034147-9e1f2c
- dumper_starts against test_release_dumper_hermetic: 261222-034152-2e4dbb
- get_validation_refused against test_release_config_effective: 261222-034156-0eeef7
- get_launch_no_path against test_release_operator: 261222-034201-af7f03
- launch_drops_generation_dir against test_release_operator: 261222-034206-fa9890
- launch_sibling_ignored against test_release_operator: 261222-034210-849bcf
- start_scrubs_environment against test_release_operator: 261222-034215-a591e8
- launch_reader_validation_dropped against test_release_operator: 261222-034219-ba5ccf
- get_never_starts against test_release_operator: 261222-034224-4accfb
- start_unsets_locations against test_release_operator: 261222-034228-d90ebb
- start_unsets_managed_config against test_release_operator: 261222-034232-f19a26
- start_drops_generation_dir against test_release_operator: 261222-034237-1cb019
- get_starts_under_system against test_release_operator: 261222-034241-2e4721
- get_starts_without_managed against test_release_operator: 261222-034246-12ffba
- get_starts_with_value against test_release_operator: 261222-034250-19f10f
- get_starts_on_missing against test_release_operator: 261222-034255-a7f1a6
- managed_system_default against test_release_config_effective: 261222-034259-62ed41
- managed_run_ignores_system against test_release_config_effective: 261222-034304-bc4548
- managed_run_ignores_initialize against test_release_config_effective: 261222-034308-e9ee5c
- managed_run_other_directory against test_release_config_effective: 261222-034313-51f7ab
- managed_settings_drops_timeout against test_release_config_effective: 261222-034318-949615

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A4`); paste `campaign brief`'s generated table here.
A row cites only what proves its criterion: every job it names passed at the code, or is a
fails-without result that still holds.

| Criterion | Evidence |
|---|---|
| A4 | 261221-230654-425b34, 261221-230527-cb5ab3 (passed at fb5e9e9972c4; ignores docs-only docs/mechanisms/operator-input-freeze.md), 261221-230700-06544a, 261221-230704-1daa13 |
| A8 | 261221-230654-425b34; fails without: 261221-150121-ddd589, 261221-150125-89035c, 261221-150129-709263, 261221-150133-3cf058, 261221-150137-1079d4, 261221-150142-f90370, 261221-150146-9fca54, 261221-150150-f7862c, 261221-172624-fb9552, 261221-172627-29ea69, 261221-172630-3552cd, 261221-172633-863dcf, 261221-172637-ad5a94, 261221-172640-c47e1d, 261221-172644-f06138, 261221-172647-f442ce, 261221-172654-9e4f3b, 261221-172658-4a48fb, 261221-172703-dbd1dc, 261221-172707-9fe9aa, 261221-172715-d5176e, 261221-172718-67475b, 261221-172727-47262e, 261221-172737-e5306f, 261221-215218-b0ce5f, 261221-215221-6b0a5f, 261221-215225-dc92f2, 261221-215229-00b136, 261221-215233-e5f997, 261221-215237-f1e618, 261221-215242-e28738, 261221-215246-0828d9, 261221-215249-569c38, 261221-215253-40c28b, 261221-215256-42be17, 261221-215300-35fe82, 261221-215304-54cef0, 261221-215307-d35c39, 261221-215310-9ecfa5, 261221-215312-611dea, 261221-215315-5b3a28, 261221-215318-262668, 261221-215320-de4c60, 261221-215323-33cf23, 261221-215325-30a986, 261221-215328-7d0516, 261221-215331-f484e2, 261221-215334-e32dcd, 261221-215336-535a0e, 261221-215339-484f33, 261221-215342-cf73ef, 261221-215345-8bb04b, 261221-215348-23cd4c, 261221-215351-929ed7 |

Round 2's examined jobs: the history file (round 2 follow-up).

Messages: msg-1 (DEPENDENCY_UPGRADES.md feature level): removed in 47fee678, present tense, the
two mentions (replicated-commands row and the pinned libraries' version fields).

## Result

<When the round's jobs pass: what changed, its measured effect, the jobs behind it, what it leaves
open. The mechanism is docs/mechanisms/operator-input-freeze.md.>

## Resume (for a fresh contributor)

- Probes are unversioned jobs, never evidence (`campaign job submit --quest rc5-operator-values
  --unversioned --cwd <worktree> --level light --cpus 4 --minutes 40 -- bash <script>`):
  `.scratch/probe/record.sh` re-records the goldens and runs the release ctests. mutant.sh applies its
  patch in the worktree: commit nothing while one runs as an unversioned job.
- Mutant patches come from `.scratch/detent/rc5-operator-values/mkmutants.py` on a clean tree.

## Rulings I made

- Round 3 R1: `scratch_root` lives in tests/release/services/scratch.sh, which lib.sh sources; the eight
  sites whose scripts do not source lib.sh source scratch.sh alone (lib.sh installs `set -E`, an ERR
  trap and its own fail/pass). One function, one place.
- Round 3 R3: the cases are launch.sh's, which operator.sh runs (so D9 runs them through cross_version.sh's
  operator.sh line): seven with no store, three with `--store`, two goldens. `env -i` sets argv[0] (no
  perl: FreeBSD's base has none); a 30 s watchdog ends a get that would wait for a generation.
- Round 3 R4: `managed_run` holds run_agent's `!managed` refusal (its precondition) and calls
  `managed_settings` (detach, shutdown timeout); `--system` with `--daemonize` stays in run_agent, so the
  checks run in main's order. The agent role prints the shutdown line through `managed_settings`, so
  none:agent keeps its line and differential.sh's part B is unchanged. In a build without the managed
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

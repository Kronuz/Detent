# rc5-operator-values: journal

State: waiting on jobs 261221-230654-425b34 261221-230657-c692ae 261221-230700-06544a 261221-230704-1daa13 261221-230527-cb5ab3
Quest: .campaign/detent/quests/rc5-operator-values.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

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

## Next

1. Jobs at 6f66d588 (ids in Evidence); when they end, read each log whole.
2. Then the lead's design re-review.

Mutants (`bash tests/release/compat/mutant.sh tests/release/compat/mutants/P.patch TEST`):
- test_release_config_effective: config_key_renamed, ignored_application_keys, flag_dropped,
  ignored_authority_flag, ignored_system, ignored_mapping_bytes, env_dropped, ignored_reader_env,
  ignored_runtime_dir; loader_key_shared_name, logging_flag_added, verbose_not_repeated,
  location_variable_added, logger_variable_unlisted, excluded_flag_dropped, quiet_refused,
  get_validation_refused, system_dir, system_publisher; authority_system_location,
  relay_system_location, get_launch_no_path, launch_drops_generation_dir, launch_sibling_ignored,
  start_scrubs_environment, launch_reader_validation_dropped, corpus_uid_host.
- test_release_config_selftest: carry_disabled, minimal_key_added.
- test_release_dumper_hermetic: dump_root_default.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A4`); paste `campaign brief`'s generated table here.
A row cites only what proves its criterion: every job it names passed at the code, or is a
fails-without result that still holds.

| Criterion | Evidence |
|---|---|
| A4 | (pending, at b9dde87c) suite 261221-215150-01baec; goldens `tests/release/fixtures/release-1/config-effective.txt` (1110 lines; publisher_uid 60123/60124/60125, launch lines under @ROOT@, PATH=/usr/bin:/bin), `cli/*.exits`, `operator/detent-get.txt`; account_probe.sh 261221-215159-8ce066 (the golden with and without the publisher account), carry_default.sh 261221-215201-bffdab, after r2 build.sh 261221-215158-d9025a; behavior.sh 261221-215203-c78459 (examined) |
| A8 | (pending, at b9dde87c) `--fails-without`, mutant.sh PATCH test_release_config_effective: config_key_renamed 261221-215218-b0ce5f, ignored_application_keys 215221-6b0a5f, flag_dropped 215225-dc92f2, ignored_authority_flag 215229-00b136, ignored_system 215233-e5f997, ignored_mapping_bytes 215237-f1e618, env_dropped 215242-e28738, ignored_reader_env 215246-0828d9, ignored_runtime_dir 215249-569c38; loader_key_shared_name 215253-40c28b, logging_flag_added 215256-42be17, verbose_not_repeated 215300-35fe82, location_variable_added 215304-54cef0, logger_variable_unlisted 215307-d35c39, excluded_flag_dropped 215310-9ecfa5, quiet_refused 215312-611dea, get_validation_refused 215315-5b3a28, system_dir 215318-262668, system_publisher 215320-de4c60, authority_system_location 215323-33cf23, relay_system_location 215325-30a986, get_launch_no_path 215328-7d0516, launch_drops_generation_dir 215331-f484e2, launch_sibling_ignored 215334-e32dcd, start_scrubs_environment 215336-535a0e, launch_reader_validation_dropped 215339-484f33, corpus_uid_host 215342-cf73ef; test_release_config_selftest: carry_disabled 215345-8bb04b, minimal_key_added 215348-23cd4c; test_release_dumper_hermetic: dump_root_default 215351-929ed7 |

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

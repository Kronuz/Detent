# rc5-operator-values: journal

State: ready for review (round 5 at 428f5859: r4 F1, F2, F4 and design r6 N1, N2; every job passed)
Quest: .campaign/detent/quests/rc5-operator-values.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Round 5 done: the seven harness mutants MUTANT KILLED by test_release_harness_selftest, each on its
  site's case: setup_wrapped_operator and _store (`not: FAIL operator: launch: ...`),
  setup_wrapped_selftest (`not: FAIL config-selftest: ...`), setup_count_line (`not: FAIL
  config-selftest: 1 checks`), setup_named_first (`fail_verdict: a setup line after a value line:
  'named ...'`), setup_cli_unmarked (`not: FAIL cli: ... is missing`), scratch_root_cdpath (two lines).
  brief's A4 row now names the suite only: round 4's behavior.sh, account_probe and carry_default
  (src unchanged since c1e9fefb) are not rerun; its A8 row names this round's 15 jobs only.

## Next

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

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A4`); paste `campaign brief`'s generated table here.
A row cites only what proves its criterion: every job it names passed at the code, or is a
fails-without result that still holds.

| Criterion | Evidence |
|---|---|
| A4 | 261222-094603-cdc058 |
| A8 | 261222-094603-cdc058, 261222-094605-dd7dd3; fails without: 261222-094607-f02b93, 261222-094610-83ebcd, 261222-094612-a46b56, 261222-094614-2b0a29, 261222-094616-fa56ea, 261222-094618-217931, 261222-094620-453e93, 261222-094622-ace622, 261222-094624-16875c, 261222-094626-d934bd, 261222-094628-173b82, 261222-094630-357ed9, 261222-094633-b45c2f |

Round 2's examined jobs: the history file (round 2 follow-up).

Messages: msg-1 (DEPENDENCY_UPGRADES.md feature level): removed in 47fee678, present tense, the
two mentions (replicated-commands row and the pinned libraries' version fields).

## Result

Round 5 (428f5859): F1 verdict.sh's `fail_verdict` (any setup line is no verdict), sourced by
mutant.sh; wrappers in operator.sh and config_selftest.sh print the child's lines; count lines lose
FAIL; cli_flags.sh marks setup. Tests: test_release_harness_selftest (ctest) and mutant_selftest.sh
(V0-V2, a job). F2 launch_recorder.c records each exec whole (image, argv, cwd, umask, descriptors,
sorted environment, a `start` per exec); launch.sh's 13 + 3 cases and the inputs table in
docs/mechanisms/operator-input-freeze.md D5. F4 `CDPATH='' cd` in scratch_root. N1, N2: census rows.
Earlier rounds: the history file.

## Resume (for a fresh contributor)

- Probes are unversioned jobs, never evidence (`campaign job submit --quest rc5-operator-values
  --unversioned --cwd <worktree> --level light --cpus 4 --minutes 40 -- bash <script>`):
  `.scratch/probe/record.sh` re-records the goldens and runs the release ctests. mutant.sh applies its
  patch in the worktree: commit nothing while one runs as an unversioned job.
- Mutant patches come from `.scratch/detent/rc5-operator-values/mkmutants.py` on a clean tree.

## Rulings I made

- Round 5 F1: one rule in one place: verdict.sh's `fail_verdict`, which mutant.sh sources and the
  harness selftest uses to judge each case. A wrapper prints a child's FAIL lines as they are and
  adds none (operator.sh exits 1; config_selftest.sh prints a context line without FAIL); count lines
  lose their FAIL prefix. A child that fails with no FAIL line adds no FAIL line either, so mutant.sh
  reads it as no verdict, as before.
- Round 5 F1: V0-V2 are mutant_selftest.sh, a job, not a ctest: they apply a patch to the checkout and
  build it. The control patch is mutants/comment_only.patch. The cheap per-site test is the ctest
  test_release_harness_selftest; its child output is indented (`  | `) so its own verdict is its own.
- Round 5 F2: the file that runs is recorded from the kernel's side (`_NSGetExecutablePath`,
  `KERN_PROC_PATHNAME`, `/proc/self/exe`) and resolved, so argv[0] and the image are two lines. The
  child's environment is sorted by the recorder (strcmp, LC_ALL=C's order) and launch.sh prints the
  record whole, in order.
- Round 5 F2: read results outside the cases have doc rows: `not_opened` (get opens its name's own
  namespace), an attach failure of a published namespace (`source_failure`, `untrusted`, `no_memory`,
  `io`: a damaged generation or failing host), and open refusals `source_failure`, `no_memory`, `io`
  (the refusal path two cases hold).
- Round 5 F4: `CDPATH='' cd` in scratch_root only; the other 61 `$(cd X && pwd)` sites take the
  absolute paths ctest passes.

- Round 4 R1: the agent role catches only `managed_run`'s refusal when no managed source is set (it
  rethrows when `p.managed` is set), so a row main refuses for another reason (a bad shutdown
  timeout) still fails as "does not load" rather than printing a line. The key is
  `process.managed_run`, the call's name.
- Round 4 R2: the new rows are `authority/--max-clients:minimal` and `relay/--max-clients:minimal`.
- Round 4 R3: the copies print as `view_limits.records`, `.namespaces`, `.strings`, `.overrides` (the
  struct's names) and `configuration` (FixedConfiguration's field name).
- Round 4: differential.sh runs without `--for`: its part B must now differ on `agent agent-plain.json`
  with no DETENT_MANAGED_CONFIG (D245 expects it), so the script exits 1 by its own rule; the log is read
  for exactly that one difference and part A's 207 of 207.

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

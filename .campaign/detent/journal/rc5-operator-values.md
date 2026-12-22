# rc5-operator-values: journal

State: waiting on jobs 261222-094620-453e93 261222-094622-ace622 261222-094624-16875c 261222-094626-d934bd 261222-094628-173b82 261222-094630-357ed9 261222-094633-b45c2f
Quest: .campaign/detent/quests/rc5-operator-values.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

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

## Next

1. Read round 5's jobs whole (ids under Evidence once queued); then the lead's re-review.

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
| A4 | 261222-064609-37ee82, 261222-064627-3d4fe8, 261222-064629-65f9f6, 261222-064630-30cac8 |
| A8 | 261222-064609-37ee82; fails without: 261221-150121-ddd589, 261221-150125-89035c, 261221-150129-709263, 261221-150133-3cf058, 261221-150137-1079d4, 261221-150142-f90370, 261221-150146-9fca54, 261221-150150-f7862c, 261221-172624-fb9552, 261221-172627-29ea69, 261221-172630-3552cd, 261221-172633-863dcf, 261221-172637-ad5a94, 261221-172640-c47e1d, 261221-172644-f06138, 261221-172647-f442ce, 261221-172654-9e4f3b, 261221-172658-4a48fb, 261221-172703-dbd1dc, 261221-172707-9fe9aa, 261221-172715-d5176e, 261221-172718-67475b, 261221-172727-47262e, 261221-172737-e5306f, 261221-215218-b0ce5f, 261221-215221-6b0a5f, 261221-215225-dc92f2, 261221-215229-00b136, 261221-215233-e5f997, 261221-215237-f1e618, 261221-215242-e28738, 261221-215246-0828d9, 261221-215249-569c38, 261221-215253-40c28b, 261221-215256-42be17, 261221-215300-35fe82, 261221-215304-54cef0, 261221-215307-d35c39, 261221-215310-9ecfa5, 261221-215312-611dea, 261221-215315-5b3a28, 261221-215318-262668, 261221-215320-de4c60, 261221-215323-33cf23, 261221-215325-30a986, 261221-215342-cf73ef, 261221-215345-8bb04b, 261221-215348-23cd4c, 261221-215351-929ed7, 261222-034147-9e1f2c, 261222-034152-2e4dbb, 261222-034156-0eeef7, 261222-034201-af7f03, 261222-034206-fa9890, 261222-034210-849bcf, 261222-034215-a591e8, 261222-034219-ba5ccf, 261222-034224-4accfb, 261222-034228-d90ebb, 261222-034232-f19a26, 261222-034237-1cb019, 261222-034241-2e4721, 261222-034246-12ffba, 261222-034250-19f10f, 261222-034255-a7f1a6, 261222-034259-62ed41, 261222-034304-bc4548, 261222-034308-e9ee5c, 261222-034313-51f7ab, 261222-034318-949615, 261222-064416-8aef46, 261222-064423-98f784, 261222-064431-2700ce, 261222-064442-a66f42, 261222-064454-1f14a1, 261222-064506-2a5103, 261222-064517-913513, 261222-064529-987f81, 261222-064540-0a0854 |

Round 2's examined jobs: the history file (round 2 follow-up).

Messages: msg-1 (DEPENDENCY_UPGRADES.md feature level): removed in 47fee678, present tense, the
two mentions (replicated-commands row and the pinned libraries' version fields).

## Result

Round 4 (D245, architecture r3 76e42429 section 4): R1 the dumper's agent role reads
`managed_run(p, args).settings` (`process.detach`, `process.shutdown_timeout_ms`, or
`process.managed_run=refused: ...`), its own `managed_settings` call gone; R2
`process.max_clients_explicit` for the authority and relay, rows `--max-clients:minimal`; R3
`view_limits.records/.namespaces/.strings/.overrides` and the authority's `configuration` as lines; R4
docs/mechanisms/operator-input-freeze.md: the Boundary over fields, the census of fields, D3, the
consumers' rows (run_managed's own loader call held by nothing: design r5 N1). Open: design re-review;
the compile-checked printing is operator-input-doors A5's.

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

# rc5-operator-values: journal

State: waiting on jobs 261222-064609-37ee82 261222-064416-8aef46 261222-064423-98f784 261222-064431-2700ce 261222-064442-a66f42 261222-064454-1f14a1 261222-064506-2a5103 261222-064517-913513 261222-064529-987f81 261222-064540-0a0854 261222-064627-3d4fe8 261222-064628-643c5c 261222-064629-65f9f6 261222-064630-30cac8
Quest: .campaign/detent/quests/rc5-operator-values.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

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

## Next

1. Read every job's log whole when they end: suite 261222-064609-37ee82 (A4, A8); the nine mutants (A8,
   `--fails-without`, each must die on a value line); the A4 reruns at 36c2bae1 behavior.sh
   261222-064627-3d4fe8 (MAIN 5fe8ac56), build 261222-064628-643c5c, account_probe 261222-064629-65f9f6,
   carry_default 261222-064630-30cac8. Then paste brief's Evidence table and the lead's design re-review.

Pending at 36c2bae1 (code c1e9fefb, patches bcdf11d6):
- managed_run_default_settings against test_release_config_effective: 261222-064416-8aef46
- managed_settings_ignores_daemonize against test_release_config_effective: 261222-064423-98f784
- authority_max_clients_implicit against test_release_config_effective: 261222-064431-2700ce
- relay_max_clients_implicit against test_release_config_effective: 261222-064442-a66f42
- managed_view_records_copy against test_release_config_effective: 261222-064454-1f14a1
- managed_view_namespaces_copy against test_release_config_effective: 261222-064506-2a5103
- managed_view_strings_copy against test_release_config_effective: 261222-064517-913513
- managed_view_overrides_copy against test_release_config_effective: 261222-064529-987f81
- authority_configuration_group_copy against test_release_config_effective: 261222-064540-0a0854

Differential 261222-062113-670186 (A4 by reading, not by tag): part A 207 of 207; part B's one difference
is D245's expected one (the entry above).

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A4`); paste `campaign brief`'s generated table here.
A row cites only what proves its criterion: every job it names passed at the code, or is a
fails-without result that still holds.

| Criterion | Evidence |
|---|---|
| A4 | 261222-034134-9a4b40, 261222-034329-1794db |
| A8 | 261222-034134-9a4b40; fails without: 261221-150121-ddd589, 261221-150125-89035c, 261221-150129-709263, 261221-150133-3cf058, 261221-150137-1079d4, 261221-150142-f90370, 261221-150146-9fca54, 261221-150150-f7862c, 261221-172624-fb9552, 261221-172627-29ea69, 261221-172630-3552cd, 261221-172633-863dcf, 261221-172637-ad5a94, 261221-172640-c47e1d, 261221-172644-f06138, 261221-172647-f442ce, 261221-172654-9e4f3b, 261221-172658-4a48fb, 261221-172703-dbd1dc, 261221-172707-9fe9aa, 261221-172715-d5176e, 261221-172718-67475b, 261221-172727-47262e, 261221-172737-e5306f, 261221-215218-b0ce5f, 261221-215221-6b0a5f, 261221-215225-dc92f2, 261221-215229-00b136, 261221-215233-e5f997, 261221-215237-f1e618, 261221-215242-e28738, 261221-215246-0828d9, 261221-215249-569c38, 261221-215253-40c28b, 261221-215256-42be17, 261221-215300-35fe82, 261221-215304-54cef0, 261221-215307-d35c39, 261221-215310-9ecfa5, 261221-215312-611dea, 261221-215315-5b3a28, 261221-215318-262668, 261221-215320-de4c60, 261221-215323-33cf23, 261221-215325-30a986, 261221-215342-cf73ef, 261221-215345-8bb04b, 261221-215348-23cd4c, 261221-215351-929ed7, 261222-034147-9e1f2c, 261222-034152-2e4dbb, 261222-034156-0eeef7, 261222-034201-af7f03, 261222-034206-fa9890, 261222-034210-849bcf, 261222-034215-a591e8, 261222-034219-ba5ccf, 261222-034224-4accfb, 261222-034228-d90ebb, 261222-034232-f19a26, 261222-034237-1cb019, 261222-034241-2e4721, 261222-034246-12ffba, 261222-034250-19f10f, 261222-034255-a7f1a6, 261222-034259-62ed41, 261222-034304-bc4548, 261222-034308-e9ee5c, 261222-034313-51f7ab, 261222-034318-949615 |

Round 2's examined jobs: the history file (round 2 follow-up).

Messages: msg-1 (DEPENDENCY_UPGRADES.md feature level): removed in 47fee678, present tense, the
two mentions (replicated-commands row and the pinned libraries' version fields).

## Result

Round 3 (D244, architecture review 68de23ef sections 3.1-3.4):
- R1: `scratch_root` (tests/release/services/scratch.sh, `pwd -P`) replaces the twelve logical-path
  sites; config_selftest runs the golden check and launch.sh from a symlinked start directory.
- R2: the dump half of D5 is gone (dumper launch, 36 golden lines, `exec:`); get/--reader-validation is
  a `-` row; get's PATH is an exclusion naming operator/detent-launch.txt; the dumper import check
  refuses fork/vfork/execv*/posix_spawn*.
- R3: tests/release/compat/launch.sh + launch_recorder.c record the shipped detent's launch whole
  (started, argv, whole env) under `env -i`; goldens operator/detent-launch.txt (7 cases) and
  detent-launch-store.txt (3); run by test_release_operator.
- R4: `managed_run`/`managed_settings` (src/detent_agent/main.cc) feed run_agent and the dumper; rows
  managed/--system (artifact_mode=420) and managed/--initialize-managed (open_mode=0).
- R5: docs/mechanisms/operator-input-freeze.md Boundary rewritten, the dumper's derivations table, the
  census of main's consumers with Held-by filled.
Open: design re-review; main's glue and run(configure(...)) stay operator-input-doors A5's.

## Resume (for a fresh contributor)

- Probes are unversioned jobs, never evidence (`campaign job submit --quest rc5-operator-values
  --unversioned --cwd <worktree> --level light --cpus 4 --minutes 40 -- bash <script>`):
  `.scratch/probe/record.sh` re-records the goldens and runs the release ctests. mutant.sh applies its
  patch in the worktree: commit nothing while one runs as an unversioned job.
- Mutant patches come from `.scratch/detent/rc5-operator-values/mkmutants.py` on a clean tree.

## Rulings I made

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

# rc5-operator-values: journal

State: ready for review (round 6 at b447a46b: correctness r5 F1-F3 by D246; every job passed)
Quest: .campaign/detent/quests/rc5-operator-values.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Round 6 (correctness r5 CHANGES, D246): r5's probes 261222-103655-57069e, -103656-c54ca3 and
  -104916-4e9391 were still queued at the round's start (behind exclusive holds); they stand, read
  when they end. Code a6e1752b, 7d70fa04, b447a46b: F1, F2, F3 below; F4 skipped (the lead's hunt row).

## Next

1. The lead's correctness re-review of round 6 (b447a46b); fold findings by id.

F1's class, "a mutant is killed only by a FAIL on a value or record line; a precondition failure gives
no verdict". Round 6's sweep of the scored scripts (operator.sh, launch.sh, config_selftest.sh,
config_dump.sh/.py, config_strict.sh, cli_flags.sh, corpus_env.sh, harness_selftest.sh), sites and
tests (V = mutant_selftest.sh, H = test_release_harness_selftest):
- config_dump.py:365 LOGGER_SOURCES empty: was `coverage:`, now `setup:`, checked before any dump
  (V3; H "LOGGER_SOURCES=''"; mutant setup_logger_sources_coverage).
- config_dump.py:369 a LOGGER_SOURCES entry not a directory: was a traceback (no FAIL, 126 already),
  now `setup:` (V4; H "LOGGER_SOURCES='absent'").
- config_dump.py:374 no getenv call in LOGGER_SOURCES: was `coverage:`, now `setup:` (V5; H
  "LOGGER_SOURCES=<mutants dir>"; mutant setup_logger_sources_no_getenv_value).
- config_dump.sh's last line: lib.sh's ERR trap added a `harness:` line after config_dump.py's FAIL
  lines; it now passes the exit through (setup failures print setup lines only).
- config_selftest.sh carry_case: an edit that matches nothing in the corpus made the carry case's
  expected refusal fail as a value line; now `setup: carry NAME: the edit changes nothing` (V6, H
  "a carry edit that matches nothing"; mutant setup_carry_noop_unchecked).
- Checked, no change: launch.sh:67's `exit 125` (unreachable: the case's redirections into R open
  first); config_dump.py's read_golden/read_table on a missing file (traceback, no FAIL: 126);
  config_dump.py's coverage/carry/row lines (each a value of the dumper or of PREV's table).
- Outside (main's, F4 / r4 F3, the lead's hunt rows): cli_flags.sh:69, operator.sh:178,
  config_strict.sh:37, lib.sh:27-31's ERR-trap `harness:` lines (launch.sh and config_dump.sh inherit
  them).
Round 5's sites: the history file.

F2 (D246): launch_recorder.c fails its start with `detent-agent: launch_recorder: startup failed
(exit 3)` on its stderr; every starting case (8 in detent-launch.txt, 1 in -store) now holds get's
answer whole: exit, stdout, stderr with that line. Mutants (test_release_operator):
launch_child_stderr (r5 M6, fd 2 onto ./detent-agent.err; survived at 428f5859 by r5's reading) and
get_exit_failed_start (exit 2 after an unavailable managed read).

F3 (D246): operator-input-freeze.md D5 lists the six frozen acts, names signal mask and dispositions,
session and process group, resource limits, nice, umask and descriptor identities as outside; the
inputs table stays (its umask/descriptor row says "outside the freeze").

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A4`); paste `campaign brief`'s generated table here.
A row cites only what proves its criterion: every job it names passed at the code, or is a
fails-without result that still holds.

| Criterion | Evidence |
|---|---|
| A4 | 261222-111503-5cb9dd |
| A8 | 261222-111503-5cb9dd, 261222-111505-ade51e; fails without: 261222-094607-f02b93, 261222-094610-83ebcd, 261222-094612-a46b56, 261222-094614-2b0a29, 261222-094616-fa56ea, 261222-094618-217931, 261222-094620-453e93, 261222-094622-ace622, 261222-094624-16875c, 261222-094626-d934bd, 261222-094628-173b82, 261222-094630-357ed9, 261222-094633-b45c2f, 261222-111508-ca1eab, 261222-111510-beab46, 261222-111512-490605, 261222-111515-6d92f9, 261222-111517-07f193 |

Round 6 at 65a9dac9 (code b447a46b), each read: suite 259 of 259; V0 survives, V1-V6 each 126 on its own setup line; launch_child_stderr killed on the missing stand-in line, get_exit_failed_start on `exit 2`, the three harness mutants each on its own H case. Jobs: suite 261222-111503-5cb9dd (A4); mutant_selftest.sh
V0-V6 261222-111505-ade51e (A8); fails-without (A8): launch_child_stderr 261222-111508-ca1eab and
get_exit_failed_start 261222-111510-beab46 (test_release_operator); setup_logger_sources_coverage
261222-111512-490605, setup_logger_sources_no_getenv_value 261222-111515-6d92f9 and
setup_carry_noop_unchecked 261222-111517-07f193 (test_release_harness_selftest).
r5's probes 261222-103655-57069e, -103656-c54ca3, -104916-4e9391: cancelled by the tool, unrun ("head
moved to a6e1752b"), as I had not cited them before the code commit; not rerun (the lead's call).
This round's jobs cover S5 (V3) and M6 (launch_child_stderr); M5, M7-M9 and D1 are D246's outside.

Round 2's examined jobs: the history file (round 2 follow-up).

Messages: msg-1 (DEPENDENCY_UPGRADES.md feature level): removed in 47fee678, present tense, the
two mentions (replicated-commands row and the pinned libraries' version fields).

## Result

Round 6 (b447a46b): F1 config_dump.py's LOGGER_SOURCES failures are setup lines, checked first;
config_dump.sh passes its exit through; config_selftest.sh's carry refuses a no-op edit as setup.
Tests: mutant_selftest.sh V3-V6, harness_selftest's four new cases, three harness mutants. F2
launch_recorder.c's stderr line in every starting case of the operator goldens; mutants
launch_child_stderr, get_exit_failed_start. F3 docs/mechanisms/operator-input-freeze.md D5's frozen
list (D246). Round 5 and earlier: the history file.

## Resume (for a fresh contributor)

- Probes are unversioned jobs, never evidence (`campaign job submit --quest rc5-operator-values
  --unversioned --cwd <worktree> --level light --cpus 4 --minutes 40 -- bash <script>`):
  `.scratch/probe/record.sh` re-records the goldens and runs the release ctests. mutant.sh applies its
  patch in the worktree: commit nothing while one runs as an unversioned job.
- Mutant patches come from `.scratch/detent/rc5-operator-values/mkmutants.py` on a clean tree.

## Rulings I made

- Round 6 F2: the stand-in writes its line to stderr only (D246 freezes get's answer with the agent's
  error); stdout and stdin identity are descriptor identities, outside the freeze. The goldens were
  edited by rule (the line first among each starting case's stderr lines: the stand-in writes before
  get's waitpid returns); the suite checks them.
- Round 6 F1: V3-V6 are patches (tests/CMakeLists.txt's LOGGER_SOURCES; a corpus whitespace edit),
  since ctest's ENVIRONMENT overrides mutant_selftest's variables. harness_selftest gains only the
  carry case (cheap); config_dump.sh's whole run is left to V3-V5.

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
- Rounds 1-3: the history file.

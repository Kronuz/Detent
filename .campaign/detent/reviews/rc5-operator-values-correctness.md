# rc5-operator-values review: correctness

Commit: 6a0f7c4144f01f7a4f38ecec2adc0ef01bfb1c2e
Verdict: CHANGES
Date: 2026-12-22

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

A re-review of correctness r4 F1, F2 and F4 over Detent:7bf43411..6a0f7c41. The main merge
(Detent:d262a55c) brings nothing outside .campaign. Every r4 site is closed, each with its test (table
below). Their classes are still open, at three sites on this branch:

1. F1: config_dump.py prints one setup failure as a value line, so it still reads as a kill.
2. F2: the launch record holds each descriptor's kind, not which file it is, so get's answer when
   the start fails (one of D244's acts) is not frozen.
3. F3: D5 says the record holds every field the agent inherits across exec. It omits the signal
   mask, ignored signals, session, resource limits and nice value, and a blocked SIGTERM keeps the
   agent from stopping.

All three are in r4's classes, so they open the converge item. F2's and F3's class (r1 F1, r2 F4,
r4 F2) opens it again. Each finding rests on file:line. The probes that run them were still queued
at handback, behind the host's strict and exclusive jobs (Not run). No check is loosened (D152), and
no construct in the diff works on only GNU or only BSD.

## Evidence I relied on

- Suite 261222-094603-cdc058 at Detent:384b458d: 259 of 259, among them test_release_operator,
  test_release_config_selftest and test_release_harness_selftest. `git diff 428f5859 6a0f7c41 -- .
  ':!.campaign'` is empty, so the suite ran the head's code.
- CI run 51100267864 at Detent:4b18dadb, which has the same code. I read the logs of
  linux-x86_64-gcc, linux-x86_64-clang, linux-arm64-gcc, linux-asan-ubsan, linux-tsan, macos-arm64
  and macos-x86_64: each passes every test, the three above included. The record's new lines (start,
  cwd, umask and fd kinds) therefore read the same on Linux and macOS, on x86_64 and arm64.
  - bindings-macos-15 and the macos-15 jobs of Release services (run 51100266905) were cancelled and
    are queued again.
  - freebsd-x86_64 is skipped.
- Job 261222-094605-dd7dd3 (mutant_selftest.sh at Detent:384b458d). V0 survives. V1 and V2 give no
  verdict (126) on `FAIL launch: setup: launch_recorder.c does not compile`.
- The 13 mutant jobs at Detent:384b458d. I read each verdict line and the diffs:
  - get_starts_on_failed_read (261222-094607-f02b93), launch_sibling_canonical (-094610-83ebcd),
    launch_argv_order (-094612-a46b56), launch_child_chdir (-094614-2b0a29), launch_child_umask
    (-094616-fa56ea) and launch_child_fd_leak (-094618-217931) each die on `FAIL launch: the record
    of detent get's agent start differs`. Their diffs are, in order: `started yes` and a record;
    `<root>/real/detent-agent`; flipped flags; `cwd /`; `umask 0077`; `fd 3 character`.
  - The seven harness mutants (-094620-453e93 to -094633-b45c2f) each die on
    test_release_harness_selftest's line for its own site.

## What I checked myself

My scripts are in /Users/kronuz/code/Kronuz/Detent/.scratch/detent/review-rc5-operator-values-correctness/r5/,
and each states its contract in its header. All three jobs are at Detent:6a0f7c41, on slot
detent-opv-review-r4.

- f1_closure.sh, job 261222-103655-57069e. V0-V2 rerun r4's verdicts.sh at the head. S1-S4 each
  delete one golden through mutant.sh, with contract 126 each:
  - S1: cli/detent-agent.flags, against test_release_cli_flags.
  - S2: cli/detent.exits, against test_release_cli_flags.
  - S3: operator/detent-launch.txt, against test_release_operator.
  - S4: operator/detent-get.txt, against test_release_operator.
- f2_exec_fields.sh, job 261222-103656-c54ca3. M5-M9 are the exec fields F2 and F3 name, each one
  line first in start()'s child, run through mutant.sh against test_release_operator. D1 sends
  SIGTERM to the head's agent while SIGTERM is blocked. D2 compares get's stderr beside the head's
  real agent under the head's detent and under M6's.
- f3_logger_sources.sh, job 261222-104916-4e9391: S5 (F1).
- F1's class, by reading every script mutant.sh scores for this quest: operator.sh with launch.sh
  and lib.sh; config_selftest.sh (test_release_config_selftest and test_release_dumper_hermetic);
  config_dump.sh with config_dump.py; config_strict.sh; cli_flags.sh; harness_selftest.sh.
  - The marked setup lines: launch.sh's; config_dump.sh:27, 29 and 65; config_dump.py's SystemExit
    lines; config_strict.sh:44 and 49; cli_flags.sh:76, 78 and 81; config_selftest.sh:43.
  - Unmarked: config_dump.py:364 (F1). Also cli_flags.sh:69, operator.sh:178, config_strict.sh:37
    and lib.sh:27-31, all main's (F4, r4 F3).
  - ctest_mutant.sh and prev_mutant.sh score none of these scripts (notes).
- F2's class. I read launch_recorder.c's record against the state execve passes on (F2, F3). I read
  D5's inputs table against main.cc:399's condition and config.cc's search (notes).
- D152, by reading the diff. The goldens gain 117 lines and lose none. operator.sh's `exit 1`,
  symlinked()'s context line and the count lines without FAIL change only which line is the
  verdict. Each script still exits 1 on any failure (operator.sh:24 and 119-120,
  config_selftest.sh:71 and 83-85, cli_flags.sh:107-109).
- Portability, by reading the diff. It uses realpath(3), `mktemp -d TEMPLATE`, `sed -i.bak` and
  `CDPATH='' cd`. It has no `\s` or `\S`, `grep -P`, `readlink -f`, `stat -c` or `-f`, `sort -V` or
  bash 4 construct. The recorder finds its image with `_NSGetExecutablePath`, `KERN_PROC_PATHNAME`
  or `/proc/self/exe`; CI ran the macOS and Linux branches.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | A setup failure in config_dump.py still reads as a kill. logger_environment() finds a missing harness input: LOGGER_SOURCES, which tests/CMakeLists.txt:132, 148 and 163 set. It reports it as `fail("coverage: LOGGER_SOURCES names no logger source directory (tests/CMakeLists.txt sets it)")` (config_dump.py:364), and fail() prints `FAIL config-effective: coverage: …` (:76-77). verdict.sh:5's SETUP_LINE does not match that line, so fail_verdict names it (:13) and mutant.sh prints MUTANT KILLED. A patch that empties the variable, or both FetchContent source directories, therefore dies on a line no value produced. The file's other setup failures raise `SystemExit("FAIL config-effective: setup: …")`. The journal's site list for the class does not name this one, and no harness_selftest case runs config_dump.py. | config_dump.py:76-77, 362-364; verdict.sh:5, 9, 13; tests/CMakeLists.txt:132. Probe S5 in job 261222-104916-4e9391: an empty LOGGER_SOURCES for test_release_config_effective, through mutant.sh, contract 126. It was queued at handback. | Print it as a setup line, as the file's other setup failures do. Test: a harness_selftest case that runs config_dump.sh's check with LOGGER_SOURCES empty and passes only on fail_verdict's `setup`. S5's patch is the fails-without. | a mutant dies on a value line, never on a harness failure (r4 F1; opens the converge item) | "" |
| F2 | yes | gap | this branch | The record holds each descriptor's kind, not which file it is, so get's answer when the start fails is not frozen, though D244 names it among the launch's acts. A started agent reports its own startup error on the stderr it inherits: the daemon's error crosses run_daemon's pipe (task process.hh:223-225), and main.cc:522 prints `detent: <error>` on get's stderr, before get adds `detent-agent startup failed`. The record cannot tell those streams from others. launch_recorder.c:91 writes `fd 2 file` for any regular file, and the stand-in writes nothing to its descriptors. So a get whose child points fd 2, 1 or 0 at another file before execvp (main.cc:216-217) records the same lines, and the operator loses the agent's line. Every case's stdin is /dev/null (launch.sh:74), so a child that reopens /dev/null on fd 0 records the same too. | launch_recorder.c:84-93, 91; src/detent_agent/main.cc:216-217, 522; task-src process.hh:223-225; launch.sh:74. Job 261222-103656-c54ca3: M6 launch_child_stderr (fd 2 onto ./detent-agent.err), through mutant.sh against test_release_operator, contract killed; D2, get's stderr beside the head's real detent-agent with a malformed managed file, under the head's detent and under M6's. Both were queued at handback. | The stand-in writes one line to fd 1 and one to fd 2, and records a line it reads from fd 0, which launch.sh feeds from a file. Each case's stdout and stderr then hold the stand-in's lines by value. Fails-without: M6, killed by test_release_operator. | every honored operator input has a by-value row: get's agent start (r1 F1, r2 F4, r4 F2; opens again) | "" |
| F3 | yes | gap | this branch | D5 says a start holds every field the agent takes from its parent across exec (docs/mechanisms/operator-input-freeze.md:80-87), and the :128 row says those fields reach the agent unchanged. execve also keeps the signal mask, ignored signals, the session and process group, resource limits and the nice value. The record has no line for any of them (launch_recorder.c:84-93). get passes them on unchanged today, but a child that changes one before execvp passes every test. One has a visible effect. The agent installs handlers for SIGTERM and SIGINT (task lifecycle.hh:379-383), and nothing unblocks a signal: no call in src/detent_agent or the task library, and asio's posix_signal_blocker only restores the mask it found. So an agent started with SIGTERM blocked does not stop on SIGTERM, the signal every service manager stops with. | launch_recorder.c:84-93; operator-input-freeze.md:80-87, 128; task-src lifecycle.hh:379-383. Job 261222-103656-c54ca3 runs four mutants through mutant.sh against test_release_operator, each first in start()'s child, contract killed: M5 launch_child_sigmask (SIGTERM and SIGINT blocked), M7 launch_child_setsid, M8 launch_child_nofile (RLIMIT_NOFILE soft limit 64) and M9 launch_child_sighup (SIGHUP ignored). D1 runs the head's detent-agent in the foreground and sends SIGTERM 3 s after start, both as exec'd from a shell and with SIGTERM blocked across exec. All were queued at handback. | Record them, each deterministically: (1) blocked and ignored signals by name over a fixed list, from a state launch.sh sets (each case runs in a bash async list, which ignores SIGINT and SIGQUIT: launch.sh:74); (2) session, process group and nice as get's or not, from getsid, getpgid and getpriority of getppid(); (3) resource limits against values launch.sh sets. Fails-without: M5, M7, M8 and M9, killed by test_release_operator. Or the lead rules a field outside D244 (resource limits as host capacity, for one), and D5 names each such field in its inputs table with the reason, instead of "every field". | every honored operator input has a by-value row: get's agent start (r1 F1, r2 F4, r4 F2; opens again) | r4's fix round (Detent:428f5859 wrote D5's "every field"; no record ever held these fields) |
| F4 | no | defect | main | Three main lines still print a setup failure as a value line, so mutant.sh reads it as a kill. (1) cli_flags.sh:69 (main's :69) reads `$prev/<binary>.exits` unchecked, so a missing golden gives `FAIL cli: … PREV's exits ` with nothing after it. (2) operator.sh:178 (main's :147) diffs `$golden/detent-get.txt` without checking that it exists. (3) config_strict.sh:37 (main's) prints `harness: no loader for …`, r4 F3's class (the lead's hunt row, Detent:730869a1). Hunt candidate. | cli_flags.sh:69; operator.sh:178; config_strict.sh:37. Probes S2 (detent.exits deleted, against test_release_cli_flags) and S4 (detent-get.txt deleted, against test_release_operator), contract 126, in job 261222-103655-57069e, queued at handback. | Before each read, check that the golden exists, and fail with a `setup:` line when it does not; fail_verdict reads `harness:` lines as setup ones (the hunt row). | a mutant dies on a value line, never on a harness failure | "" |

### Closure of r4's findings

| r4 finding | Status | Evidence |
|---|---|---|
| F1 a launch.sh setup failure reads as a kill | Closed at its sites. operator.sh:24 and 119-120 exit 1 after launch.sh fails, with no FAIL line of their own. symlinked() prints the child's FAIL lines, or its tail (config_selftest.sh:83-85). The count lines carry no FAIL (:71; cli_flags.sh:108). mutant.sh and harness_selftest share verdict.sh's fail_verdict, where any setup line is the verdict. The class stays open at F1 (this branch) and F4 (main). | 261222-094605-dd7dd3; the six setup_* mutants (261222-094620-453e93 to -094630-357ed9); suite 261222-094603-cdc058 |
| F2 three start decisions unfrozen | Closed at its sites, each with a case and a mutant killed on a record line. The start condition: no-start-invalid-name, -invalid-argument and -untrusted (detent-launch.txt:206-217). r4's Not run question has its answer: an open refused as invalid_argument or untrusted starts nothing. The sibling: sibling-symlinked and sibling-dotted. The cwd: every case's `cwd` line, and forwarded-relative-config. The class stays open at F2 and F3. | 261222-094607-f02b93, -094610-83ebcd, -094614-2b0a29; with -094612-a46b56, -094616-fa56ea and -094618-217931 for the round's other fields |
| F3 harness lines read as kills (main) | The lead's hunt row (Detent:730869a1), unchanged. config_strict.sh:37 is another site (F4). | tests/release/services/lib.sh:27-31 |
| F4 scratch_root's cd searches CDPATH | Closed: `CDPATH='' cd` (tests/release/services/scratch.sh:8), harness_selftest's CDPATH case, and scratch_root_cdpath killed. | 261222-094633-b45c2f |

Notes, one line each:

- D5's managed-source row (operator-input-freeze.md:122) omits the system file get falls back to when no user file exists (config.cc:112-114). config-effective.txt:647 already freezes that file's location, so a row naming it outside, with that as its reason, closes the gap.
- Read-time source_failure, untrusted, no_memory and io have no case (:120). no-start-invalid-name covers a get that starts on any failed read, but not one that adds a single status to main.cc:399's condition.
- ctest_mutant.sh keeps its own rule: a failure without a FAIL line is a kill, where fail_verdict gives no verdict. It scores only C++ targets, so no script reaches it, but one verdict with two rules is a hunt candidate (main).
- prev_mutant.sh:58 keeps the old rule of skipping setup lines; the lead's hunt row (Detent:573b5083) carries it.
- This review ran as a subagent, not in a session titled `detent · reviewer rc5-operator-values correctness`.

## Not run

- The three probe jobs, queued at handback behind xapiand's strict and exclusive jobs:
  261222-103655-57069e, 261222-103656-c54ca3 and 261222-104916-4e9391. If a result differs from
  what this review reads, that is the next round's first item. By reading I expect:
  - V0 survives, and V1, V2, S1 and S3 give no verdict.
  - S2, S4 and S5 die (F4, F1).
  - M5-M9 each survive (F2, F3).
  - D1's blocked agent is still running 12 s after SIGTERM.
  - D2's head stderr holds the agent's `detent:` line, and M6's does not.
- My probes on Linux or FreeBSD: every job is on macOS x86_64. CI runs the launch cases on Linux
  but skips FreeBSD, so the recorder's `KERN_PROC_PATHNAME` branch has never run.
- D9 (cross_version.sh against a tag), and the daemons' run paths beyond the suite's own tests.

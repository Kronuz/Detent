# rc5-operator-values review: correctness

Commit: 7bf4341173399fb217a2bc57cf310426f3a87f97
Verdict: CHANGES
Date: 2026-12-22

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

A re-review of correctness r3 F1 (f5285d1e..7bf43411), and of the mechanism the fix rounds added:
launch.sh and its recorder, the scratch roots, managed_run. r3 F1 is closed (table below), and
managed_run changes nothing the shipped agent does. Two new blocking findings, each shown by a run.
F1: a launch.sh setup failure reads as a killed mutant (risk 3). F2: the launch cases leave three of
get's start decisions unfrozen (risk 1). F2's class is r2 F4's, so it opens the converge item.

## Evidence I relied on

- Suite 261222-064609-37ee82 at Detent:36c2bae1: 258 of 258, RelWithDebInfo -O2 -g. Its code is
  Detent:c1e9fefb plus the nine round-4 patches; Detent:36c2bae1..7bf43411 changes only the journal.
  It runs test_release_operator (launch.sh's seven and three cases, the get golden),
  test_release_config_selftest (the golden check and the launch cases from a symlinked start
  directory), test_release_config_effective and test_release_dumper_hermetic.
- CI run 51061176337 at Detent:a07636eb, whose code is the head's. Linux x86_64 gcc and clang, arm64
  gcc, asan-ubsan, tsan and macos-x86_64 passed, each running test_release_operator and
  test_release_config_selftest, so the macOS-recorded launch goldens hold on Linux. macos-arm64 and
  bindings-macos-15 were cancelled (no runner acquired); freebsd-x86_64 and headers were skipped.
- The round-3 mutant jobs (261222-034147-9e1f2c to 261222-034318-949615) and round 4's nine
  (261222-064416-8aef46 to 261222-064540-0a0854). I read every verdict line: each is MUTANT KILLED on
  a value line (a launch record that differs, a config-effective line, the dumper's `_execvp _fork`
  imports), none on a wrapper line (F1). launch.sh, launch_recorder.c, operator.sh,
  config_selftest.sh, corpus_env.sh, scratch.sh and src/detent_agent are unchanged since those
  commits. scratch_root_logical (261222-034147-9e1f2c) dies on "the launch cases from the symlinked
  start directory".
- Differential 261222-062113-670186 at Detent:1a94cb93 against main Detent:d0558c38 (main's src and
  tests are the same at Detent:da619911), log read whole. A: 207 of 207 vectors identical (13 exit 0,
  194 nonzero, 16 starts of the stand-in), among them the agent's no-source runs, `--daemonize`,
  `--system` and `--system --daemonize`. B: 38 of 39; the one difference is D245's
  `process.shutdown_timeout_ms=35000` on `agent agent-plain.json`.
- Design probe 261222-045208-992f88 at Detent:54e4bf87: operator.sh passes from a symlinked start
  directory (seven and three launch cases, ten get cases) and fails under scratch_root_logical.
  Detent:54e4bf87..7bf43411 changes none of src/, operator.sh, launch.sh, corpus_env.sh or
  tests/release/services.

## What I checked myself

Scripts live in /Users/kronuz/code/Kronuz/Detent/.scratch/detent/review-rc5-operator-values-correctness/r4/.
Every job ran at the head on macOS x86_64; I read each log whole.

- **r3 F1's class, every root is physical.** All 13 roots under tests/release come from scratch_root
  (tests/release/services/scratch.sh:6-9, `pwd -P`). r3 F1's own site, the dumper's relative-argv0
  row, went with D244: config_dump.py runs no launch. The selftest runs config_dump.sh's golden
  check and launch.sh's cases from `$scratch/link` (config_selftest.sh:73-89), and operator.sh passes
  the same way in the design probe. Closed.
- **Risk 1, the launch record.** By reading launch.sh and both goldens: the root and the argv uid are
  normalized (launch.sh:52), environment lines are sorted under LC_ALL=C (:74, :78), argv keeps exec's
  order (:73), and stdout and stderr are separate files (:59). Every case reads only files under the
  root: each passes `--config` or puts the user file under its HOME or XDG_CONFIG_HOME, and
  no-start-system's generation_dir is the file's (src/detent_agent/main.cc:133-134). Neither golden
  holds a host path, uid or time, and CI's Linux jobs pass them. Against get's start, though,
  main.cc:399 starts on `DETENT_UNAVAILABLE` alone, and the ten cases read unavailable (six), found,
  missing, `--system` and no managed source. Two probes:
  - launch_mutants.sh, job 261222-083227-36474a (exit 1), runs three mutants through mutant.sh
    against test_release_operator. M1 launch_argv_order dies on the record's diff. M2
    get_starts_on_failed_read and M3 launch_sibling_canonical survive (`test_release_operator
    passes`). Then each binary runs beside launch_recorder.c:
    - d1, `get Bad!Name` with a managed source. The head gives `ERR invalid_name` and starts
      nothing. M2 starts `<root>/real/detent-agent` and adds `detent: managed agent startup:
      detent-agent startup failed`.
    - d2, argv[0] `<root>/linked/detent`, a symlink to `../real/detent`. The head starts
      `<root>/linked/detent-agent`; M3 starts `<root>/real/detent-agent`.
  - launch_cwd.sh, job 261222-084317-edae16 (exit 1). M4 launch_child_chdir survives
    test_release_operator. Under the head's detent, a stand-in runs in `<root>` and finds the
    forwarded `--config get.json`. Under M4's, it runs in `/` and does not.
- **Risk 2, managed_run.** By reading the diff (main.cc:229-256 and 326-342 against main's run_agent):
  the same checks, in main's order, with main's messages. managed_run copies the file and directory
  before run_daemon, run_managed's loader still reads the file inside the daemon, and generation_dir
  is set whenever managed is (main.cc:133-134). managed_paths.sh compares main's (Detent:da619911) and
  the head's detent-agent over 19 vectors the differential lacks. They are a malformed, absent and
  unknown-key managed file by flag, variable and config file; the same with `--initialize-managed`,
  `--system`, `--daemonize` and bad timeouts; and a loadable file on an empty store, ExistingManaged
  against FreshEmpty, each under a 10 s alarm.
  - Job 261222-083229-e2b7d7: 17 of 19 identical. The other two differ only in how many
    `managed delivery failures N` retry lines fit before the alarm, in opposite directions (main 7,
    head 6; then main 6, head 7).
  - Rerun 261222-085657-388ca2, dropping retry lines past the third: 19 of 19 identical. That covers
    exit codes, messages and the trees each run leaves: FreshEmpty's `g/change` and `g/owner.lock`, and
    `--system`'s 755/644 modes against 700/600. The one difference by reading is in a build without the
    managed agent (notes).
- **Risk 3, failure modes.** launch.sh's own checks hold: setup lines at :28, :31, :107 and :120, an
  empty golden differs at :121, `set -euo pipefail` and lib.sh's ERR trap. An empty config-effective
  golden fails ("row X is not recorded"). Its callers are F1. verdicts.sh, job 261222-083226-a847eb
  (exit 1), runs a comment-only patch through mutant.sh. The control against test_release_operator
  survives. With CC=false, test_release_operator and test_release_config_selftest both give MUTANT
  KILLED, exit 1, where the contract is no verdict (126). C1, scratch_root with `CDPATH=.` exported,
  prints two lines (F4); by hand under /bin/bash 3.2 the same.
- **Risk 4, portability.** By reading every changed script: POSIX tools only. sed's `\(…\)` and
  `-i.bak`, `mktemp -d TEMPLATE`, `pwd -P`, `LC_ALL=C sort`, and `nm -u | awk '{print $NF}'`, which
  reads GNU's `U fork@GLIBC_…` and macOS's `_fork` alike. No `\S`, `grep -P`, `readlink -f`, `sort -V`
  or bare `sed -i`; lib.sh's mode_owner tries `stat -c`, then `stat -f`. CI's Linux and macOS x86_64
  jobs pass.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | A launch.sh setup failure reads as a killed mutant. launch.sh marks a harness failure `FAIL launch: setup: …`: no detent (:28), a recorder that does not compile (:31), a missing store (:107) or golden (:120). mutant.sh:63 skips such lines. operator.sh:23 and :118, though, follow any launch.sh failure with `FAIL operator: launch: detent get's agent start`. config_selftest.sh:83 prints `FAIL config-selftest: the launch cases from the symlinked start directory …: exit 1: FAIL launch: setup: …`, and its count lines (:89, and :71 after :43's missing golden) add another. mutant.sh takes the first FAIL line that is not a setup one. So a mutant whose launch cases never ran is MUTANT KILLED, exit 1, which a `--fails-without` job counts as a pass. On a host without cc, every test_release_operator and test_release_config_selftest mutant dies this way. | verdicts.sh, job 261222-083226-a847eb: the control survives; with CC=false a comment-only patch is `MUTANT KILLED … by test_release_operator: FAIL operator: launch: detent get's agent start` (after `FAIL launch: setup: launch_recorder.c does not compile`) and `MUTANT KILLED … by test_release_config_selftest: FAIL config-selftest: the launch cases from the symlinked start directory …`; operator.sh:23,118; config_selftest.sh:43,71,83,89; mutant.sh:63 | Let launch.sh's own line be the verdict: operator.sh exits 1 on a launch.sh failure without a FAIL line of its own, and symlinked() prints the child's FAIL lines as they are and counts the failure. The count lines lose their FAIL prefix, or carry `setup:` when every failure did. Test: a ctest, or a ctest_mutant_check.sh case, that runs operator.sh and config_selftest.sh with CC=false and passes only when every FAIL line they print is a setup one. At this commit it fails on operator.sh:23's line (V1). | a mutant dies on a value line, never on a harness failure | r3's fix round (D244, Detent:d4189512) |
| F2 | yes | gap | this branch | The launch cases leave three of get's start decisions unfrozen, so a release that changes one passes every test. (a) The start condition. get starts only on `DETENT_UNAVAILABLE` (src/detent_agent/main.cc:399). The ten cases read unavailable, found, missing, `--system` or no managed source (launch.sh:88-111), so a get that also starts on another failed read, such as an invalid name with a managed source, passes. (b) The sibling of a symlinked or dotted argv[0]. launch_plan takes `std::filesystem::absolute`'s parent (main.cc:193-195, D244's absolute()). Every case's argv[0] is a regular file under a physical root (launch.sh:38, 88-103), so `canonical()` or `lexically_normal()` gives the same record. (c) The agent's working directory. The stand-in records argv and environ only (launch_recorder.c:14-17), and every forwarded path is absolute. So a child that changes directory before exec passes, and with it a forwarded relative `--config` that no longer resolves. | Job 261222-083227-36474a: get_starts_on_failed_read and launch_sibling_canonical `MUTANT SURVIVED … test_release_operator passes`. d1: the head gives `ERR invalid_name: Bad!Name` and starts nothing; M2 starts `<root>/real/detent-agent`. d2: the head starts `<root>/linked/detent-agent`, M3 `<root>/real/detent-agent`. Job 261222-084317-edae16: launch_child_chdir survives; the agent runs in `/` and the forwarded `--config get.json` no longer resolves. main.cc:193-195, 399; launch.sh:38, 88-111; launch_recorder.c:14-17 | Cases: a managed read of an invalid name, and of each other status such a read returns, records `started no`. argv[0] as a symlink into another directory and as `./bin/detent`, with a stand-in beside each, records the lexical sibling. The stand-in writes its cwd, and one case forwards a relative path. Fails-without: get_starts_on_failed_read.patch, launch_sibling_canonical.patch and launch_child_chdir.patch (probe directory), each killed by test_release_operator. | every honored operator input has a by-value row: get's agent start (r1 F1, r2 F4; opens the converge item) | "" |
| F3 | no | defect | main | Harness errors also read as kills. lib.sh's ERR trap prints `FAIL <leg>: harness: <file>:<line>: <command> exited N` for a command that fails outside a check (tests/release/services/lib.sh:27-31). mutant.sh:63 skips only `setup:` lines, and prev_mutant.sh:58 skips only those and daemon-start lines. Hunt candidate. | lib.sh:27-31; mutant.sh:63; prev_mutant.sh:58 | Treat `harness:` lines as `setup:` ones in both verdicts. | a mutant dies on a value line, never on a harness failure | "" |
| F4 | no | nit | this branch | scratch_root's `cd "$made"` takes a relative path, so bash searches CDPATH. With CDPATH exported and holding `.`, cd prints the directory, every root is two lines, and every tests/release script fails, loudly. | 261222-083226-a847eb C1: 2 lines with `CDPATH=.`, 1 without; by hand under /bin/bash 3.2 the same, and 1 with `CDPATH=/nonexistent`; tests/release/services/scratch.sh:8 | `cd "./$made"`: a leading `.` skips CDPATH. | placeholders are deterministic on every host (r3 F1) | r3's fix round (Detent:d4189512) |

### Findings carried from the third round

| Finding | Status | Evidence |
|---|---|---|
| r3 F1 symlinked start directory | Closed. Every tests/release root is scratch_root's physical path. The dumper's relative-argv0 row is gone (D244). The golden check and the launch cases pass from a symlinked start directory in the selftest, and operator.sh does in the design probe. | 261222-064609-37ee82; CI 51061176337; scratch_root_logical 261222-034147-9e1f2c; 261222-045208-992f88 |
| r3 F2 behavior evidence in the docs | Closed in part. docs/mechanisms/operator-input-freeze.md:124-127 cites differential.sh, rerun at the round's head. The D6 row (:229) still credits behavior.sh with the generation directories, which it prints as `none`. | 261222-062113-670186; 261221-230527-cb5ab3 |

Notes, one line each:

- config_selftest.sh:24's import list (fork, vfork, execv*, posix_spawn*) misses system, popen and execl*, so a dumper that runs a shell still passes "starts no process".
- launch_recorder.c:11 truncates its record, so a get that starts the agent twice records one start; append mode with a line per start would show it.
- In a build without the managed agent, a bad `--shutdown-timeout-ms` is now refused before "managed agent support is disabled" (main.cc:328 before :340, as the journal's round 3 R4 says). Release 1 ships the agent.
- The selftest's symlinked checks run only when release_config_dump and test_release_bindir exist (tests/CMakeLists.txt:137-140), and print nothing otherwise. Every suite and CI build has both.
- operator.sh from a symlinked start directory is shown by a probe (261222-045208-992f88), not by a committed test. scratch_root's single definition and the killed scratch_root_logical carry it.
- This review ran as a subagent, not in a session titled `detent · reviewer rc5-operator-values correctness`.

## Not run

- My probes on Linux or FreeBSD: every job ran on macOS x86_64. CI ran the launch cases on Linux,
  not FreeBSD, which it skips, nor macOS arm64, cancelled for capacity.
- A status other than invalid_name in F2(a): the probe shows one; whether untrusted, source_failure
  or invalid_argument reach main.cc:399 with a managed source, or throw earlier, is the fix's case
  table to settle.
- D9 (cross_version.sh against a tag), and the daemons' run paths beyond the suite's own tests and
  managed_paths.sh's 10 s runs.

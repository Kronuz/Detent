# rc5-operator-values review: correctness

Commit: f5285d1e3fc4a865f25ccffb70d488241ed43bf4
Verdict: CHANGES
Date: 2026-12-22

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

Round 3, a re-review of round 2's F1-F7 under ruling D242. Round 2's seven findings are closed (table
below). One new blocking finding, F1: a symlinked working directory breaks the golden through the
relative-argv0 launch row this round added.

## Evidence I relied on

- Suite 261221-230654-425b34 at Detent:87cffd62, whose code is the head's (`git diff Detent:87cffd62 Detent:f5285d1e`
  changes the journal and one line of docs/mechanisms/operator-input-freeze.md): 258 of 258,
  RelWithDebInfo -O2 -g with asserts live. It runs test_release_config_effective,
  test_release_config_selftest, test_release_dumper_hermetic (`nm -u` lists no getpw*/getgr*; each
  role refuses to run without RELEASE_DUMP_ROOT) and test_reader_capacity (Host::live's production
  locations).
- The 30 `--fails-without --for A8` mutant jobs, 261221-215218-b0ce5f to 261221-215351-929ed7, at
  Detent:b9dde87c. Outside .campaign and docs, Detent:b9dde87c..Detent:f5285d1e touches only tests/detent_agent/CMakeLists.txt,
  test_reader_capacity.cc and test_frames_next_slot.py (from main), and none of the three tests reads
  them. I read the FAIL lines in every log. Each mutant is MUTANT KILLED by the test its family names:
  27 by test_release_config_effective, carry_disabled and minimal_key_added by
  test_release_config_selftest, and dump_root_default by test_release_dumper_hermetic.
- account_probe 261221-230700-06544a: the golden holds with and without the system publisher
  account (621 values, 350 inputs).
- carry_default 261221-230704-1daa13: D7 refuses a 1.1 that writes mirror.interval_ms into minimal/,
  and a 1.2 default change shows as `minimal/detent-relay.json: mirror.interval_ms: 250 became 500`.
- behavior 261221-230527-cb5ab3 at Detent:fb5e9e99, whose code is the head's. Part A, main's logging.cc in
  the head's dumper, is identical over 48 vectors. Part B, main's and the head's dumper and
  `detent-agent --status`, is identical over 25 environments for the runtime directory and the config
  location. What it leaves out is F2.
- CI run 50978038704 at Detent:1cdc65d7, whose code is the head's: every job passed except macos-arm64,
  which was cancelled because no hosted runner was acquired. freebsd-x86_64 and headers were
  skipped. Docs run 50981542014 at Detent:f5285d1e passed.

## What I checked myself

Scripts live in /Users/kronuz/code/Kronuz/Detent/.scratch/detent/review-rc5-operator-values-correctness-r3/.

- **Risk 1, hermetic.** hermetic.sh, job 261222-000251-e91a3a (exit 1, from H2), runs
  test_release_config_effective's command (`config_dump.sh DUMPER CORPUS GOLDEN`) four ways:
  - H0, a plain cwd: PASS.
  - H1, a hostile parent environment, PASS. It sets umask 002; HOME and the XDG config, state and
    runtime variables; the TMP family; DETENT_RUNTIME_DIR, DETENT_MANAGED_CONFIG,
    DETENT_GENERATION_DIR, DETENT_READER_* and DETENT_AUTHORITY_*; NO_COLOR, TERM, COLORTERM and
    TERM_PROGRAM; TZ=Asia/Kolkata; and a de_DE.UTF-8 locale. Every user location holds a malformed
    detent-*.json, and PATH starts with a detent-agent that records any start. It never started.
  - H2, the cwd reached through a symlink: FAIL. This is F1.
  - H2c, the same cwd, with PWD not naming it (the way ctest starts the test): PASS.

  By reading, the injected root reaches every location row. Each `--system` row's runtime, config
  and agent-state line is `@SYSTEM_RUN@`, `@SYSTEM_CONFIG@` or `@SYSTEM_AGENT_STATE@`, and src/
  holds no literal system path.
- **Risk 2, behavior.** differential.sh with vectors.txt, job 261222-000253-b4bb47 (exit 0), builds
  main Detent:5fe8ac56's four binaries from main's tree and compares them with the head's. No vector starts
  a daemon.
  - A: 207 of 207 vectors are identical in exit code, stdout, stderr and the stand-in agent's record
    (argv[0], arguments, DETENT_*, PATH, HOME, XDG_*, TMPDIR). The vectors cover the parse errors,
    mode combinations, environments and config locations of the authority (56), the relay (33), the
    agent (58, `--status` and no-source runs) and get (38). They also cover 22 agent starts: by
    path, relative path, `./path`, bare name through PATH and PATH order, alone, from the
    environment, from a config, and under `--system`. 16 of them recorded a start.
  - B: the process lines of main's and the head's dumpers, which come from the binaries' parse
    functions, are identical over 39 cases. These cover the agent's generation directory over
    XDG_STATE_HOME, HOME, DETENT_* and relative file paths (17 of them under the root), and the
    authority's and relay's runtime directory, port and reactors over files, DETENT_AUTHORITY_* and
    the TMP family.

  By reading against main: launch_plan and start equal main's launch_agent (src/detent_agent/main.cc:
  180-227 against main's 250-282). publisher_uid and the default directory functions equal main's
  once host.root is "/" and host.uid is geteuid. The parse refactors keep main's check order. Error
  and usage texts are unchanged.
- **Risk 3, mutants.** mutants.sh, job 261222-000252-28591b (exit 0), runs two sharper mutants
  through mutant.sh. Each is killed only through its value line:
  - system_publisher_known.patch makes the system publisher the other platform's name, which the
    dumper's host resolves. It dies on `process.system_publisher: @SYSTEM_PUBLISHER@ became detent`
    in both --system-config rows.
  - launch_drops_detent_env.patch unsets DETENT_GENERATION_DIR, DETENT_RUNTIME_DIR and
    DETENT_MANAGED_CONFIG in the child before execvp. It dies on `row get/launch-env …:
    process.launch.env.DETENT_GENERATION_DIR: dropped (was @ROOT@/env-state)`.

  Of the round's 30, 28 die on their family's own line. That is a value, coverage, carry or
  hermetic line, or, by design, a `does not load` line: KEYS `-` rows, launch rows, and the strict
  load of a renamed key. Two die on a harness load failure instead (notes).
- **Risk 4, D7.** carry_all.py, job 261222-000254-0fd0f3 (exit 0), runs 23 carry cases and all
  come out as expected. Each of the four minimal/ files is refused when it gains a top-level,
  nested or list-element key, loses a key, renames one, turns a scalar into an object, or is
  removed. full/ and rows/ may gain keys but not lose one. Two info cases pass: an added empty
  object, and an added element of a scalar list.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | The golden check fails when config_dump.sh starts in a directory whose logical path goes through a symlink. ROOT is `$PWD`'s logical path (tests/release/compat/config_dump.sh:32), and the dumper runs with cwd ROOT (config_dump.py:172). For row get/launch-sibling-relative (inputs.txt:378), the dumper resolves argv0 `bin/detent` with std::filesystem::absolute, which uses the physical getcwd (src/detent_agent/main.cc:193). The three recorded `@ROOT@/bin/detent-agent` values (config-effective.txt:1096-1098) then print a physical path that no placeholder matches. Bash keeps an inherited PWD that names its cwd, so tests/release/compat/README.md:33's documented invocation fails from such a directory. Examples are macOS /tmp and /var, FreeBSD's default /home → /usr/home, and `cd build/tests && ctest` through one of them. A `--record` run there writes the raw path (config_dump.py:143-153). ctest started from the build root passes: its PWD names another directory, so bash takes the physical one (H2c). | 261222-000251-e91a3a H2: `process.launch.program: @ROOT@/bin/detent-agent became …/out/real/.scratch/config-effective.QcoB3E/bin/detent-agent`, and the same for `.argv` and `.started`. H0, H1 and H2c pass. | Make ROOT physical once in config_dump.sh: `root=$(cd "$(mktemp -d "$PWD/.scratch/config-effective.XXXXXX")" && pwd -P)`. cross_version.sh needs no change, because it only passes its cwd on. Fails-without: a config_selftest.sh case (or a ctest) that runs `config_dump.sh DUMPER CORPUS GOLDEN` after `ln -s real link; cd link` and expects PASS (hermetic.sh's H2). | placeholders are deterministic on every host (r1 F3, r2 F1, F2, F7: opens the converge item) | r2's fix round: D5's relative-argv0 row (Detent:c5e74e26) |
| F2 | no | gap | this branch | The evidence the docs cite for "no behavior change" covers less than they say. behavior.sh B's agent file is `{}`, so all 19 of its `process.generation_dir` lines are `none`, and it runs no authority, relay or get. The docs (operator-input-freeze.md:79-81 and :116) say it compares generation directories and the binaries. The claim itself holds: differential.sh shows it. | 261221-230527-cb5ab3 out/config-head.txt (19 of 19 lines `none`); 261222-000253-b4bb47 (207 of 207 vectors, 39 of 39 dumper cases, 17 generation directories) | Cite 261222-000253-b4bb47 at :79-81 and :116 (differential.sh and vectors.txt are in the probe directory), or rerun it as the quest's own job. | the shipped programs behave as main's (r2 F6) | "" |

### Findings carried from the second round

| Finding | Status | Evidence |
|---|---|---|
| r2 F1 host account | Closed by D4. The dumper's host knows `_detent`/`detent` (60124) and detent-row-user (60125) and throws for any other name (config_dump.cc:122-140). The dumper imports no getpw* or getgr*. | account_probe 261221-230700-06544a; corpus_uid_host 261221-215342-cf73ef; dump_root_default 261221-215351-929ed7 |
| r2 F2 host /etc | Closed by D4. Every system location is built on host.root (src/detent_cli/config.cc:40-98), and the dumper's root is $RELEASE_DUMP_ROOT, which it requires. test_reader_capacity pins Host::live's locations. | system_dir 261221-215318-262668; dump_root_default 261221-215351-929ed7; H1 261222-000251-e91a3a |
| r2 F3 `--system` location of the authority and relay | Closed by rows authority/--system-location and relay/--system-location (inputs.txt:20,149). | authority_system_location 261221-215323-33cf23; relay_system_location 261221-215325-30a986 |
| r2 F4 get's agent start | Closed by the launch rows (inputs.txt:377-380) and D5, whose plan equals main's launch_agent. The relative-argv0 row is F1's site. | get_launch_no_path 261221-215328-7d0516; launch_drops_generation_dir 261221-215331-f484e2; launch_sibling_ignored 261221-215334-e32dcd; start_scrubs_environment 261221-215336-535a0e; launch_drops_detent_env 261222-000252-28591b; 16 starts identical to main's in 261222-000253-b4bb47 |
| r2 F5 minimal/ keys | Closed by D7 on all four minimal/ files. | minimal_key_added 261221-215348-23cd4c; carry_default 261221-230704-1daa13; carry_all 261222-000254-0fd0f3 |
| r2 F6 temp_directory | Closed by the D6 revert (config.cc:54). | behavior 261221-230527-cb5ab3 B; differential 261222-000253-b4bb47 B |
| r2 F7 UID collision | Closed. The golden holds no `@UID@`, and publisher_uid prints the dumper host's numbers (60123-60125) or the rows' (4242, 4243). | corpus_uid_host 261221-215342-cf73ef |

Notes, one line each:

- system_publisher (261221-215320-de4c60, `cannot resolve publisher user: _detentd`) and start_scrubs_environment (261221-215336-535a0e, the stand-in loses $RELEASE_DUMP_STARTED) die on a load failure; their twins in 261222-000252-28591b show the value lines catch them, and could replace them as exact witnesses.
- A8's own three families (a renamed key, a flag, a variable) die on value lines; the rename dies through HEAD's strict load of PREV's file.
- D7 compares leaf paths and `leaf_paths({})` is empty (config_dump.py:323-328), so a minimal/ file that gains `"k": {}` passes carry (261222-000254-0fd0f3, info case); that hides a default only where a field's absence and `{}` differ.
- default_state_dir's system branch (src/detent_cli/config.cc:58-63) has no production caller.
- This review ran as a subagent, not in a session titled `detent · reviewer rc5-operator-values correctness`.

## Not run

- My probes on Linux or FreeBSD: they ran on macOS x86_64 only. F1's FreeBSD trigger
  (/home → /usr/home) is by reading.
- CI macos-arm64 at the head's code (cancelled for capacity). freebsd-x86_64 and headers were
  skipped. A rerun is the land gate's.
- D9 (cross_version.sh against a tag), the daemons' run paths beyond the suite's own tests, and
  `--version`.
- A `--record` run from a symlinked cwd: F1's record consequence is by reading.

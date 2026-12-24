# producer-sources review: correctness

Commit: 68a29fa9
Verdict: CHANGES
Date: 2026-12-23

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

## Evidence I relied on

None terminal. Every job the journal names was still queued when this review was written:
261223-202200-e8e5de and 261223-202202-d8d189 (test_set_sources mutants, fails-without),
261223-202212-ee8b3f (test_set_sources plain), 261223-203748-abafac (test_agent_lookup against
get_launch_no_path, fails-without), 261223-203750-eb10d9 (test_agent_lookup plain),
261223-203911-84f614 (mutants_killed.sh, the 19 release mutants), 261223-203913-d46ceb
(test_release_operator plain, through comment_only.patch) and 261223-203915-82186d (suite). CI at
7177db62 (journal-only beyond 68a29fa9) is queued: runs 51493675175 (CI) and 51493674921 (Docs).
Those jobs settle the tests' own results; F1 below does not depend on them, and predicts that
84f614 fails.

## What I checked myself

Read main..68a29fa9 whole (src, tests, release mutants, golden, docs). Scripts under
`.scratch/detent/review-producer-sources/`:

- `lookup_edges.sh`, job 261223-204525-38601b (queued): builds detent at 68a29fa9 and runs get and set
  through a symlinked detent (a stand-in beside both the link and its target), a relative argv[0], a
  bare argv[0] found on PATH behind a decoy directory that comes first, and a sibling at mode 0644
  with a decoy on PATH. Each must run only the target's `detent-agent`, or refuse naming the sibling
  with the decoy never run. Exit 1 on any FAIL.
- Job 261223-204526-8dcc70 (queued): `tests/release/compat/mutant.sh
  tests/release/compat/mutants/get_launch_no_path.patch test_release_operator` at 68a29fa9. It exits 0
  when the mutant survives, which confirms F1, and 1 when it is killed, which refutes it.

**Q1, D260 on every load path.** The callers and the `system_fallback` value each passes:

| Caller | Passes | Rule |
|---|---|---|
| `detent_agent::process::load_set` (main.cc:221) | `false` | D260: `--config`, `--system`'s, or the user file |
| `detent_agent::process::load` (main.cc:259), the daemon and `detent get` | default `true` | the system file as fallback, unchanged |
| `detent_agent::load_config` → `detent_cli::load_config` (agent config.cc:55) | passes it through | |
| detent-authority main.cc:99, detent-relay main.cc:74 | default `true` | unchanged |
| test_private_config.cc:30, test_reader_capacity.cc:26,141,143 | default, always with `--config` | the flag is never consulted |

`detent set` loads config only in `load_set`. The reader's `set` calls `exec_set` before `load()`
(main.cc:723), and the agent's producer mode returns `cmd_set` before `load()` (main.cc:726). So
D260 holds on every path that reads `producer_path`. In `config_path` (config.cc:227), `--config`
returns first, and `--system` skips the new early return. Every defaulted caller wants the old
rule, so none is left on it by accident. The shape is a nit (N1).

**Q2, D261 everywhere detent starts an agent.** The sources start processes in two places only:
`start()` (main.cc:348) and `exec_set` (main.cc:604). Both now use `execv` of `sibling_agent()`.
`own_executable` takes the platform's record of the image and resolves it with `canonical`. That
resolves a symlinked `detent` to its target's directory, which the golden case sibling-symlinked
records for get. A relative argv[0] never enters: the golden case sibling-relative-default records
get starting `<root>/bin/detent-agent`. A sibling that cannot be run makes execv fail, the child exit
127, and `start` throw, with no PATH search. A failure in `own_executable` is caught in `cmd_get`'s
try (main.cc:575). Nothing else reads `Host::executable` (N2). Job 38601b runs these edges for both
commands.

**Q3, golden and mutants.** detent-launch.txt changes exactly four lines, each D261's effect.
path-bare's argv[0] goes from `detent-agent` to `<root>/pathbin/detent-agent`. sibling-symlinked's
start and argv[0] move from `linked/` to `real/`. sibling-dotted's argv[0] loses its `./`.
scratch_root is `pwd -P`, so canonical paths still normalize to `<root>`. The golden was edited by
hand; d46ceb is its first run.

How the 19 mutants compare with main's:

1. 15 keep the same mutation with only their context rebased: the get_starts_* family, the
   launch_child_* family, start_*, get_never_starts, launch_drops_generation_dir and
   launch_reader_validation_dropped.
2. launch_argv_order keeps its mutation but drops its `// mutant:` marker.
3. launch_sibling_ignored keeps its meaning, a bare `detent-agent` found through PATH, now in two
   hunks.
4. launch_sibling_canonical is inverted to `absolute` in place of `canonical`. On Linux that gives
   `/proc/self/detent-agent`, so every starting case kills it there.
5. get_launch_no_path is inverted to a PATH fallback used only when no sibling exists. No
   test_release_operator case can kill it: F1.

**Q4, the tests check values.** test_set_sources compares the credential path for `--system`, the
user file and `--config`. It compares the plan's program and argv, and checks that a PATH-only
`detent-agent` is refused and never runs. test_agent_lookup checks the status and the sibling path
in the refusal, that the decoy never runs, and the exact first argv of the stand-in it starts. Each
patch reverts the change it names, and its test fails on it. One gap remains: A1's "uses their own
founded/producer.json" (N3).

**Q5, docs.** The producer-state.md and configuration.md rows are exact and in present tense.
operator-input-freeze.md has three stale or unproven lines: N4, and the path-bare and `PATH` rows
under F1.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | gap | this branch | The release record cannot show that get never searches PATH. Every directory launch.sh runs detent from has a `detent-agent` beside it, and path-bare's PATH is that same directory. Regenerated get_launch_no_path falls back to PATH only when no sibling exists, so under it every case records the same bytes. test_release_operator cannot kill it, though mutants_killed.list says it does, so 84f614 fails. The same claim stands in operator-input-freeze.md:106 and :134 and in inputs.txt:411 ("operator.sh's launch record … path-bare holds it"). test_agent_lookup (abafac) does kill the mutant, so D261 itself has a test. The release claims are what is false. | tests/release/compat/launch.sh:42-48 (a stand-in in bin, pathbin, real, linked), :56 (base PATH=$R/nopath), :108; probe 261223-204526-8dcc70 (exit 0 = survives) | Add a launch.sh case with no sibling and a recorder on PATH: `R/alone/detent` copied with no agent beside it, run with `PATH=$R/pathbin`. Record it in detent-launch.txt as get's refusal naming `<root>/alone/detent-agent`, with `started no`, and give it a row in the freeze doc's case table. get_launch_no_path then dies under test_release_operator; rerun mutants_killed.sh. Alternatively, move get_launch_no_path to test_agent_lookup in the list and point inputs.txt:411 and the freeze doc's PATH row at test_agent_lookup. | one agent lookup, proven by the release record | |
| N1 | no | nit | this branch | `system_fallback` is a defaulted bool beside another defaulted bool (`role_fields`), so agent config.cc:55 reads `…, schema, false, system_fallback)`. Every default caller wants the fallback today (Q1), but a new set-path caller gets the old rule silently. | src/detent_cli/config.hh:93, src/detent_agent/config.hh:19 | Owner's taste: drop both defaults so each of the three production callers names its rule, or use a two-value enum. Keeping it is also fine. | | |
| N2 | no | nit | this branch | `Host::executable` is now read by no program, only by test_reader_capacity.cc:34. operator-input-freeze.md D4 (line 60) still lists it as part of the seam. | src/detent_cli/host.hh:17 | Remove the field and `Host::live`'s argv0, or state that no program reads it. | | |
| N3 | no | gap | this branch | A1's "uses their own founded/producer.json" is shown only as "no credential named". The state directory in test_set_sources is empty, so the first case never checks that the founded file wins over the system file's producer_path. | tests/detent_agent/test_set_sources.cc:41 | Place an own S/founded/producer.json under XDG_STATE_HOME and compare the chosen path with it. | | |
| N4 | no | nit | this branch | The `absolute` (cwd) door row still names agent main.cc and "a relative argv[0]". main.cc no longer calls `absolute` (only config.cc:318,323 do), and a relative argv[0] now reaches `canonical` of the platform path. | docs/mechanisms/operator-input-freeze.md:262 | Name config.cc only, and the relative path and `--config`. | | |
| N5 | no | nit | this branch | Four changed files are outside the quest's file set: src/detent_agent/config.hh, src/detent_cli/host.hh, tests/detent_agent/test_agent_lookup.sh and tests/release/fixtures/config/inputs.txt. `campaign status` lists them under "to land". | campaign status producer-sources | The lead extends the set. | | |

## Not run

- Every journal job (listed above) and CI were queued. 84f614 is expected to fail on
  get_launch_no_path (F1). A failure of d46ceb would mean the hand-edited golden is wrong.
- Probe 261223-204525-38601b (lookup edges) was queued. If it fails, that is a blocking finding next
  round.
- Linux and FreeBSD behavior of `own_executable` was read, not run. That is CI's (Linux).
- The founded-credential half of A1 end to end (N3), and the publish itself: test_set.py's existing
  cases cover founded publishing, and this branch does not change that code.

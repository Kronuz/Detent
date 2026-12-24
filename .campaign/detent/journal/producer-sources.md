# producer-sources: journal

State: waiting on jobs 261223-233026-38237a (suite) 261223-233114-a79cda (get_launch_no_path vs operator) 261223-233119-ef3775 (19 mutants)
Quest: .campaign/detent/quests/producer-sources.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- D260: load_config/detent_cli::load_config take `system_fallback` (default true); load_set passes false, so a user-mode set reads only --config or the user file.
- D261: launch_plan takes the agent path; cmd_get and exec_set both use sibling_agent() (own_executable, moved above cmd_get); start() uses execv. host.executable no longer read.
- tests/detent_agent/test_set_sources.cc (ctest test_set_sources) + two mutants; docs: producer-state.md, configuration.md.

## Next

1. Submit A1/A2 fails-without jobs, A4 suite; push.
2. Message lead: tests/release/compat/mutants/get_launch_no_path.patch no longer applies (execvp line gone; launch_plan signature changed).

## Blocked on

<What, and who decides. "Nothing" when nothing.>

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | fails-without 261223-202200-e8e5de (mutant_system_fallback), plain 261223-202212-ee8b3f; test tests/detent_agent/test_set_sources.cc |
| A2 | fails-without 261223-202202-d8d189 (mutant_path_search); same test (launch_plan path, start() refuses PATH-only agent) |
| A3 | docs/mechanisms/producer-state.md (credential table, process section); site/src/content/docs/reference/configuration.md (producer_path row) |
| A4 | suite 261223-202204-effc45 |

Lead's msg on the 19 mutants: all regenerated against sibling_agent()/launch_plan/start (tests/release/compat/mutants/*.patch, listed in tests/release/compat/mutants_killed.list); get_launch_no_path is now "PATH fallback when no sibling exists" and launch_sibling_canonical drops own_executable's canonical. One-line proof: job 261223-203746-76c1f1 (tests/release/compat/mutants_killed.sh LIST) runs mutant.sh on each and passes only when every one applies and test_release_operator kills it (exit 1). The 7 broken at main untouched.
A2 end to end: tests/detent_agent/test_agent_lookup.sh (ctest test_agent_lookup) runs get and set against one PATH decoy, with no sibling (both refuse naming the sibling, decoy never runs) and with a stand-in beside detent (both run it); fails-without get_launch_no_path.patch 261223-203748-abafac; plain 261223-203750-eb10d9.
Golden: D261 changes three recorded launch cases (path-bare argv[0], sibling-symlinked, sibling-dotted); I edited tests/release/fixtures/release-1/operator/detent-launch.txt lines 67, 148, 149, 173 (outside my set; lead informed) and launch.sh comments; test_release_operator plain job 261223-203753-2e9f24.

msg-1510 sent to lead: release compat mutants touching launch_plan/start. Most of tests/release/compat/mutants/*.patch already fail `git apply --check` at this branch (stale before my change, e.g. state_codec.cc).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

A1/A2 are proven by test_set_sources (a C++ test over load_set and launch_plan/start with a host root), not test_set.py: the system file lives under /etc, which a non-root test_set case cannot write.


Round 3 (68a29fa9): golden committed; operator-input-freeze.md lines 60, 71-74, 107, 111-112, 134-135, 163, 262-264 now state the sibling-only rule; inputs.txt:411 (exclude get env PATH) reworded (outside the set: tell lead; may need a check). Cancelled 261223-203746-76c1f1 and 261223-203753-2e9f24, resubmitted as 84f614 and d46ceb. Also outside the set: src/detent_agent/config.hh, src/detent_cli/host.hh (comment), tests/detent_agent/test_agent_lookup.sh. check_docs.py: 28 gaps, 28 listed, 0 unlisted, so no exception needed.

Round 4 (review F1, N4, N1): F1: launch.sh case path-no-sibling (R/alone/detent, no agent beside it, PATH=R/pathbin holds a recorder); golden records get's refusal naming <root>/alone/detent-agent, started no; freeze doc rows added (case table, PATH row). Class: every "never searches PATH" claim rests on a record where PATH would differ; sites: operator-input-freeze.md:106,134, inputs.txt:411 (lead: reword to name path-no-sibling, outside my set). N4: absolute (cwd) row now names config.cc, forwarded-relative-config. N1 left: the default has 20 other callers (tests, release mutant patches whose context lines name the call) outside my set. Superseded jobs 84f614, d46ceb, 82186d cancelled.

Round 5 (suite 1d89b7 at 908335f3: 4 failures): (a) test_agent_default_source: it symlinked detent and the twin into one directory; D261 resolves links, so the sibling was the build dir's detent-agent, not the hooked twin. Fix: cp instead of ln -s (31a2c216); passes locally. (b) test_release_config_effective/_selftest/_harness_selftest: D260 empties process.config_path for producer.json (full, minimal) and none:set; the golden tests/release/fixtures/release-1/config-effective.txt lines 341, 605, 687 must read `process.config_path=`. Recorded locally to .scratch/detent/producer-sources/ce.txt, diff is exactly those 3 lines; not applied, the file is outside my set (msg-1516). D260 changes the release record's effective value; stated here. Next: on widening, cp ce.txt over the golden, run ctest -R test_release_config, commit, cancel 0a3333 / 4f7860 if queued, verify A4, push.
Round 5 done: golden lines 341, 605, 687 changed by D260 (process.config_path= empty); ctest test_release_config*, harness_selftest, default_source pass locally.

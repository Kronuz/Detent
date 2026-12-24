# quickstart-page: journal

State: waiting on jobs 261224-044249-5a600d 261224-044300-bdaa1b
Quest: .campaign/detent/quests/quickstart-page.md (the lead's; never edit it)

## Doing

- Round 1 written and verified by hand on macOS (Release build of main at 7b84a6fd, `--build-dir`
  and `--installed` modes, 23 blocks, 0 failed): the page is three commands, `detent-authority
  --daemonize`, `detent set search:max_results '{"default":25}'`, `detent get search:max_results`,
  then a change-a-value block. Founding does not run as root (one sentence, with the remedy); the
  linked-state-directory remedy (XDG_STATE_HOME at the target) was run by hand and is on the page.
- Pages that continued the old shell now use `detent set` (settings-and-flags, rollouts,
  group-overrides, index.mdx); next.md stops the daemons by `--status` pids and removes the state
  directory; http-api pages' `ca:` is `{state}/founded/tls/ca.pem`.
- run_e2e.py: `DETENT_E2E_STATE` (the run's state directory, per platform and mode) in the
  session, `{state}` in a `rest` block's `ca:`. check_docs.py: the chmod RULE_LINES for the old
  page and QUICKSTART.md are gone. mutants.py M2 renames `--daemonize` in the authority's source.
  e2e_exceptions.txt: two CLI reference blocks are now asserted, logging#1-2 reasons updated.
- Carried sites: QUICKSTART.md is a pointer (no curl); operations/services.md:24 rewritten.
- References updated for founding, `detent set` and the default source: reference/cli/*, architecture/agent,
  how-it-works, guides/shell-and-agent, README, docs/SERVICES.md, docs/PRODUCTION_CONTRACT.md.

## Next

1. `campaign wait` the two jobs; read each log whole. Then watch CI on the pushed branch (Docs,
   RPM package-e2e, Bottles; start rpm.yml and bottles.yml by hand if the push does not trigger
   them) with `gh run watch -i 120`.

## Blocked on

Nothing. Findings for the lead (outside my file set or the code):
- docs/dev/docs-e2e.md is outside the file set and stale: its page-form example uses the old
  `publish` helper and `"status":"applied"`, its Ports paragraph says the Quick-start's
  `managed.json` gets `"port"` by `rewrite` (now a `run:` hook on the first block), and it lacks
  `DETENT_E2E_STATE` and `{state}` in `ca`.
- docs/USAGE.md:112 still says `detent get` and `detent-agent` exit `no source configured` with no
  source named; the founded `managed.json` is now the default source (D3). Outside the file set.
- Founding writes no `port` in `managed.json` and `producer.json`, so `DETENT_AUTHORITY_PORT` or
  `--port` moves the authority and leaves its clients on 8317. The e2e patches the two files with a
  `run:` hook (random port per run); the page tells the reader to add `"port"` to both.
  Code, so reported here, not changed.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261224-044249-5a600d (lead, forced, at 7af2d3dc); earlier 261224-023422-78ffbb passed at 5a93b9ef (23 blocks, 0 failed) |
| A2 | 261224-044300-bdaa1b (lead, the suite at 7af2d3dc); earlier 261224-023426-b56bd0 passed at 5a93b9ef |
| A3 | CI at 7af2d3dc: Bottles 51567999425, Docs 51567999422, RPM 51567999448 (runs at 2e21310d superseded). At b3bbc44d: Docs, RPM incl. Package e2e rocky-8, CI all green; Bottles macos-26 and macos-15-intel green (intel failed once on a rubygems network error, rerun passed); macos-15 never got a runner in two reruns |

## Result

<after the jobs pass>

msg: lead committed 7af2d3dc (quickstart.md wording: founded files name no port, they reach the default 8317); the page's port sentence is the lead's.

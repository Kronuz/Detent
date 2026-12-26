# rc5-services-followups: journal

State: ready for review
Quest: .campaign/detent/quests/rc5-services-followups.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Code done (rc5-services-followups head): lifecycle.sh (check_drained after SIGTERM, restarted_by_manager and crash_restart re-check directories, CRASH_MARK taken after the killed pid is gone, LIFECYCLE_SOURCE_ONLY for the test), check_routes.sh (/vN closed by quote, slash or EOL), smoke-test.sh (ldd presence), bottles.yml (tree version, tag must equal it; contents: read; new `attach` job holds contents: write and runs only on publish; bottle tarballs go through bottle-tar-* artifacts), rpm.yml (contents: read; only `release` writes), action.yml (uploads the tarball instead of attaching). tests/release/services/checks_test.sh runs each check on a violating fixture plus a control; wired into release-services.yml.

## Next

0. CI failed at first push: test_unprefixed_api flagged checks_test.sh's /v2 fixtures; fixed in 13d5e90f (SKIP list in tests/docs/check_unprefixed.py), suite and checks_test resubmitted at the new head, branch pushed again.
0. At handoff (earlier): checks_test at head job 261225-233611-f83266 done exit 0; mutant job 261225-233619-dedf64 and A4 suite 261225-233626-03f8fa still queued/running. CI runs at pushed head (51903887725 RPM success; Release services 51903887864, CI 51903888267 running; Bottles 51903887739 queued, macOS starved). Check Release services with .scratch/detent/ci-check/ci_run_ok.sh; Bottles rerun at most twice if cancelled for no runner. Then paste campaign brief's table into Evidence and write Result.
1. Jobs: checks_test at head (A1,A2); fails-without at mutant branch mutant/rc5-followups-reverted (f981217e); suite A4; CI after push (Release services, Bottles, RPM dry runs).

- Release services at 1b110889 failed: check_routes flagged checks_test.sh's own fixtures (route literals); fixed by skipping that file in check_routes.sh. Old mutant dedf64 was invalid (root setup failure); mutant rebuilt on this head as mutant/rc5-followups-reverted-r2. A3: [artifact] workflow lines bottles.yml 52-54 (contents: read), 152-154 (attach job, contents: write, publish only), 199-204 (tree version, tag must equal), rpm.yml likewise; plus Bottles/RPM green at the head.

## Blocked on

Nothing

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261226-005503-3c0f1c; fails without: 261226-005505-8f4929 |
| A2 | 261226-005503-3c0f1c; fails without: 261226-005505-8f4929 |
| A3 | [artifact] `.github/workflows/bottles.yml`: "  contents: read" (top-level permissions, line 53); `.github/workflows/bottles.yml`: "    name: Attach bottles to the release" with "      contents: write" (the attach job, if: publish only, lines 150-154); `.github/workflows/bottles.yml`: "[ \"${TAG#v}\" = \"$TREE_VER\" ] || { echo \"FAIL bottles: tag $TAG is not project(detent VERSION $TREE_VER)\"; exit 1; }" (line 204); `.github/workflows/rpm.yml`: "  contents: read" (line 48) and "    # The only job that writes: a branch push never runs it." (release job, line 275). Dry runs: Bottles 51907080087 and RPM 51907080079 succeeded at 35be21fa; `git diff --stat 35be21fa..HEAD -- .github/workflows .github/actions` is empty, so neither workflow changed up to the head. |
| A4 | 261226-005507-1f36ab |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- N1 proof line per daemon: agent 'managed delivery drained', authority 'shutting down' (its teardown line, after the lifecycle drained), relay 'drained'.
- N3: the mark is taken after the killed pid is gone (a killed process writes nothing later); a new process logging before the mark would fail the check, never falsely pass.
- N6: bottle attach moved out of the bottle cells into an `attach` job (artifacts bottle-tar-*), because job permissions cannot depend on an expression; it precedes the tap merge.

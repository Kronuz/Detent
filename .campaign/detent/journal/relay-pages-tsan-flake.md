# relay-pages-tsan-flake: journal

State: waiting on jobs 261207-144500-18ebd6
Quest: .campaign/detent/quests/relay-pages-tsan-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Both CI failures (runs 46670171796 attempt 1, 46702316579; artifacts in .scratch/detent/relay-pages-tsan-flake/r1, r2 of
the home) carry one signature: relay builds 2, incremental 1, deltas 0, delta_records 1, and the agent took the
whole delta as ONE records answer (2397540 bytes to build, same in both). So Namespace delta() answered records
at the head: either choose_encoding picked records or the delta branch did not wait. first-read-1ms's edit of
run_relay_pages.py is a pure parser refactor (git diff 2a3c82fc~1 2a3c82fc), no semantic change.
Probe commit 9647ba98 (temporary stderr prints in namespace_relay.cc delta/answer/sync) built under a local macOS
TSan build; job 261207-144500-18ebd6 runs the test 8 times and prints the relay's decision per run.

## Next

1. Read the probe job's output; name the cause.
2. Deterministic reproduction in tests/detent_relay/test_relay_pages.cc (outside the file set: ask lead) and the fix in src/detent_relay.
3. Remove the probe commit's prints; job: system test x30 under TSan at the fix, fails-without at the repro commit.

## Blocked on

Lead: file set widening (msg: set narrowed to run_relay_pages.py, namespace_relay.cc/.hh). A deterministic
reproduction needs tests/detent_relay/test_relay_pages.cc (its answer_owns harness holds builds with a BuildRunner);
the system test alone reproduces only by chance (2 failures in CI). Please add that file when the probe names the
cause; until then I continue with the probe job. Fails-without logs must print a line starting 'FAIL <what>'.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

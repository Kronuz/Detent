# packaging-first-run: journal

State: blocked on cli-set (D251). Correctness review CHANGES at 672b1b05 (.campaign/detent/reviews/packaging-first-run-correctness.md): F1 caveats run `detent set` before it exists; F2 prepare-runtime's directories untested. After cli-set lands: take back rpm.yml and tests/release/services/**, merge main, add the bottles.yml caveats step checking 25 (fails at 672b1b05), extend prepare_runtime_leg

CI at 672b1b05 (lead): RPM 51274881628's Package e2e failed: 19 of 25 docs blocks failed in `run_e2e.py --installed /usr` as alice, and the log does not say which or why (make the test print each failed block). The system-mode rows all passed. On macOS, CI, Bindings and Bottle (macos-15) were cancelled: no hosted runner was acquired.

Quest: .campaign/detent/quests/packaging-first-run.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Round 1 code committed and pushed: units (no --config, RestartPreventExitStatus=78), launchd/rc.d templates, prepare-runtime dirs, RPM without detent-agent.json (smoke-test updated), formula service+caveats, File Permissions rows, run_e2e.py --installed PREFIX, packaging/rpm/package-e2e.sh, rpm.yml `package-e2e` job, bottles.yml step.
- CI runs on the pushed head: RPM (A1), Bottles (A1), CI, Docs, Release services (watch for breakage from the unit change: tests/release/services/lifecycle.sh installs these units).

## Next

1. Submit A2 job, watch RPM and Bottles runs, fix what they show.

## Blocked on

Nothing yet.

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

- Package e2e script lives in packaging/rpm/ (in my file set). System mode publishes with the founded producer.json over the API because `detent set` is cli-set's and not landed; swap when it lands.
- Units' sandbox (ProtectSystem=strict, no ReadWritePaths) is checked by unit text; a container has no systemd.
- prepare-runtime plist runs `/bin/sh -c install ...` to make three directories.

# relay-service-layouts-base-flake: journal

State: waiting on jobs 261226-004758-3c8534 261226-004800-690714 261226-004803-13750f 261226-004806-dbc33c 261226-004809-a4119d 261226-004812-05fa50 261226-004814-ef43f2 261226-004817-cd2b7a 261226-004820-1aa081 261226-004823-e4035c 261226-004831-aa950b 261226-004834-de92dd (+ the A2 verify)
Quest: .campaign/detent/quests/relay-service-layouts-base-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Cause (from CI logs' kinds {section, block} and a forced reproduction): the layouts check needs a base, which only a cut makes; a cut needs enough seals (roll-ups every 4th seal, small roll-ups carried back as sections), and the seals' number follows the writes' pace (seal_after 1 s, D136). The authority behaves as designed; the test left the cut to the load. Test cause, fixed in the test.
- Fix 8a306141: Run.cut() in tests/detent_relay/test_relay_service.py, after churn(27, 1): rounds of 3 writes + 1.3 s (one settled seal each, max 40) until the authority's files hold a base and a section; then the unchanged :971 check. Knob RELAY_SERVICE_SEAL_TRANSACTIONS (default 3) sets the layout's seal_transactions, to force few seals.
- Forced run (local, light): SEAL_TRANSACTIONS=40, test minus `run.cut()` -> "the layouts reach only {'block', 'section'}" (the CI failure's kinds); the fix at 40 -> passes. At 12 the test without cut() fails on a missing section; pace sweeps (0-1.2 s per write) did not reproduce on this machine.
- Build/scratch drivers: .scratch/build (ignored), .scratch/*.sh.

## Next

1. Wait on the jobs in State; paste `campaign brief`'s table; write Result.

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
| A1 | 10 strict batches of 5 plain runs (50 total): 261226-004758-3c8534, -004800-690714, -004803-13750f, -004806-dbc33c, -004809-a4119d, -004812-05fa50, -004814-ef43f2, -004817-cd2b7a, -004820-1aa081, -004823-e4035c; forced timing (seal_transactions 40) fails with run.cut() removed (fails-without) 261226-004831-aa950b, passes at the fix 261226-004834-de92dd |
| A2 | `campaign verify --for A2` (suite), ci:ci at landing |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

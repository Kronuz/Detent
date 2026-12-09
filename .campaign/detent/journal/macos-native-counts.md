# macos-native-counts: journal

State: waiting on jobs 261208-183009-d3c3fc 261208-183012-1fdb4f 261208-183015-c063bd
Quest: .campaign/detent/quests/macos-native-counts.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Both tests count the macOS file primitives (Read, Write, Sync, SyncData) the queue accepted as the
work and require that nothing ran natively; Linux and FreeBSD keep the queue's counts. Jobs submitted
at the code commit.

## Next

1. Record the job ids, then read each log whole (grep FAIL) and fill the Evidence table.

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
| A1 | native 261208-154617-2fa944, pins 261208-154618-a616bd; plain run of both tests 261208-154607-43f624 |
| A2 | passes-iff-killed mutants, each aborting on the new macOS assertion (line checked): service-no-fallback-count 261208-183009-d3c3fc, service-native-counted 261208-183012-1fdb4f, transport-no-storage 261208-183015-c063bd (script .scratch/macos-native-counts/mutant.sh) |
| A3 | CI on the pushed branch |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- A2: raw fails-without jobs 261208-154610-0baa20 and d4dbc1 were not counted; the service mutant (async storage off) died at the telemetry wait, before the new check. Replaced by passes-iff-killed jobs whose mutants reach the new assertion; the script requires the abort line inside the new block.

- test_service: health carries only the aggregate and the 12 legacy per-primitive arrays (SyncData is an extension, not exposed). macOS checks `io_native_submitted == 0` and Write+Sync+Read of `io_fallback_by_primitive` > 0.
- test_transport_peers: macOS requires the accepted file primitives > 0, `native_submitted == 0` and `fallback_submitted == fallback_completed` (drained), the analog of `native_completed > 0 && submitted == completed`.

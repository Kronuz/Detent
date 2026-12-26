# completion-sync-flush-query: journal

State: waiting on jobs dc4c10 69f7c6 256777
Quest: .campaign/detent/quests/completion-sync-flush-query.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Code committed (completion:202429c): syncs_need_device_flush in posix_sync.h, IO virtual (default true), PosixIO override, forwarded in test wrappers image_close_test/create_into_test, test device_flush_query + static_asserts in sync_primitives_test table_rows, test/query_mutant.sh, flush-mode.md section, CHANGELOG 2026-12-26.

## Next

1. `campaign wait` the jobs; fix any failure; paste brief's table; fill Result.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | dc4c10 (test), 69f7c6 (fails-without) |
| A2 | `CHANGELOG.md`: "syncs_need_device_flush"; `docs/mechanisms/flush-mode.md`: "`syncs_need_device_flush`: when the flush adds anything" |
| A3 | 256777 (suite); CI after push |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

1. API text taken verbatim from journal-delete-flush-by-mode's "completion API"; no name differed (FlushMode, SyncPlatform, host_sync_platform, sync_calls_.mode exist as assumed).
2. Only wrappers that forward flush_device forward the query: test/image_close_test.cc and create_into_test.cc (no library wrapper exists; map_test's stub IO has a no-op flush_device and keeps the default).
3. The fails-without mutant is test/query_mutant.sh (PosixIO answers the opposite), since a mutant of the constexpr table would fail to compile instead of failing a test.

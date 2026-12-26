# completion-sync-flush-query: journal

State: ready for review
Quest: .campaign/detent/quests/completion-sync-flush-query.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- All three criteria met per campaign status; CI runs on the pushed branch.
- Code committed (completion:202429c): syncs_need_device_flush in posix_sync.h, IO virtual (default true), PosixIO override, forwarded in test wrappers image_close_test/create_into_test, test device_flush_query + static_asserts in sync_primitives_test table_rows, test/query_mutant.sh, flush-mode.md section, CHANGELOG 2026-12-26.

## Next

1. Lead: land once CI at the head is green.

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
| A1 | 261226-173324-dc4c10 (test passes); fails without: 261226-173326-69f7c6 ("failed: PosixIO answers syncs_need_device_flush by its mode") |
| A2 | `CHANGELOG.md`: "syncs_need_device_flush"; `docs/mechanisms/flush-mode.md`: "`syncs_need_device_flush`: when the flush adds anything" |
| A3 | 261226-173328-256777 (suite, 29 of 29); CI running on the pushed branch (CI's) |

## Result

completion gains `syncs_need_device_flush(FlushMode, SyncPlatform = host)` (posix_sync.h, true for macOS plain only) and `virtual bool IO::syncs_need_device_flush() const noexcept` (default true; PosixIO answers by its mode; test wrappers forward). Docs: docs/mechanisms/flush-mode.md section `syncs_need_device_flush`; CHANGELOG 2026-12-26. Test: static_asserts and device_flush_query in test/sync_primitives_test.cc; mutant test/query_mutant.sh. Open: the Linux/FreeBSD rows are the table's, not device-measured. The default-true of an IO that does not override is untested (no minimal IO in the suite).

## Rulings I made

1. API text taken verbatim from journal-delete-flush-by-mode's "completion API"; no name differed (FlushMode, SyncPlatform, host_sync_platform, sync_calls_.mode exist as assumed).
2. Only wrappers that forward flush_device forward the query: test/image_close_test.cc and create_into_test.cc (no library wrapper exists; map_test's stub IO has a no-op flush_device and keeps the default).
3. The fails-without mutant is test/query_mutant.sh (PosixIO answers the opposite), since a mutant of the constexpr table would fail to compile instead of failing a test.

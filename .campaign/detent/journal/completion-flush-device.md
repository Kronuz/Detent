# completion-flush-device: journal

State: ready for review (code at completion:9dc82d7; local macOS suite 25/25 passed; jobs next)
Quest: .campaign/detent/quests/completion-flush-device.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

`IO::flush_device()` pure virtual (io.h); `PosixIO::flush_device` (posix.h) via the new `SyncSite::device` row of
`sync_call` (posix_sync.h): macOS F_FULLFSYNC (owner file when held, else directory) in either mode; Linux/FreeBSD
directory fsync. Test doubles implement it. Tests: sync_calls_test (macOS: plain/full/refusal/target; Linux+FreeBSD:
one more `fsync:dir`), sync_primitives_test table_rows, sync_seam_test timing_flush_device. Mutants d1, d2 in
tools/mutants.py. Docs: flush-mode.md, ARCHITECTURE.md table, sync-timing.md, AGENTS.md, CHANGELOG.

## Next

1. Commit, submit jobs (suite, TSan, ASan, fails-without d1), push, wait for CI (io_uring, FreeBSD, macOS).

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
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- No PrimitiveKind: the quest names a synchronous virtual shaped like sync_directory(); the thread pool, io_uring
  and AIO queues run IO methods, so PosixIO is their one implementation (the ring and AIO have nothing native to add
  for a call that is not a queued primitive). A native Kind::FlushDevice can follow when journal-flush-device wants it async.
- Pure virtual (no default): a default would let a double or foreign IO silently skip the flush.
- macOS flushes through the owner file when held, as sync_directory's full flush does; otherwise the directory.
- The macOS plain row lives in sync_call (SyncSite::device), the one table, so the table test and mutant d2 cover it.

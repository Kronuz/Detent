# consensus-completion-asio: journal

State: waiting on jobs 261213-215415-9630bf (A2, 20 runs), 261213-215418-733d81 (A3 suite)
Quest: .campaign/detent/quests/consensus-completion-asio.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Cause (A1, job 261213-213310-53db8c; CI main run 48176189282 macos-x86_64 and macos-arm64 fail the same test): a TEST assumption, not code. completion's BsdCompletionQueue (pinned 9289796) submits natively only under __FreeBSD__ (aio + SIGEV_KEVENT); on macOS every primitive runs on the worker thread (fallback_submitted), so native_submitted/native_completed stay 0. Test checked native counters unconditionally (worker check line 221, and main check native_completed<3 which would have failed next). Linux (io_uring/native) and FreeBSD unaffected. Fix: test/completion_asio_test.cc picks the platform's own path (native on Linux/FreeBSD, fallback elsewhere), same thresholds, nothing loosened. Commit 30333d6.

## Next

1. Jobs: 20-run A2 job, then campaign verify for A3.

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
| A1 | [manual] lead (2026-12-13): completion:9289796 bsd_completion.h:100-119 submits native aio only under __FreeBSD__; the A1 probe at main (native=0) and consensus main CI (macos-x86_64, macos-arm64) fail the same test |
| A2 | 261213-215415-9630bf |
| A3 | 261213-232931-765be7 |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

Native counters kept as the check on Linux/FreeBSD (not weakened to native+fallback there), so a native regression still fails.

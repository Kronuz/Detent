# reader-test-thread-count: journal

State: ready for review
Quest: .campaign/detent/quests/reader-test-thread-count.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

The lead's edit at Detent:985e91d2: tests/detent_reader/thread_count.hh holds the one thread counter; both reader tests use it.

## Next

1. Jobs for A1-A3 and the suite at the head.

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
| A1 | 261215-101010-472855 (FreeBSD suite through gh_run, at b860bfc3) |
| A2 | 261215-101014-e94bc2 (suite at b860bfc3: test_reader_core and test_reader_switch on macOS) |
| A3 | 261215-101012-b43c3a (`/proc/self/task` only in thread_count.hh) |
Before the fix: freebsd-storage-policy's 261215-081449-4b18b5 failed test_reader_core with "No such file or directory [/proc/self/task]".

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

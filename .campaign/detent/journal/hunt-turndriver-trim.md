# hunt-turndriver-trim: journal

State: ready for review
Quest: .campaign/detent/quests/hunt-turndriver-trim.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Code at journal:586454f (TurnDriver::trim, TurnLog::groups(), test `trim` run as part of turn_buffers_test `warm`, evict_trims_pools bound 104/group + 4096), docs at journal:9c2563b (docs/mechanisms/turn-log-pools.md, "TurnDriver's buffers"). Branch pushed.
- Probe job 261227-160519-bcb152 (586454f, no tags) passed: warm (incl. trim) 5334 checks 0 failures, seal, recycle, evict_trims_pools. Capacities 4096/4096/4096/4096 -> 1024 (at 1024 groups), 64, 1, 0; none at 1500; during a turn they stay until completed().
- Mutants under refs/mutants/hunt-turndriver-trim/: trim-nothing = journal:b3648d1 (TurnDriver::trim returns at once; A2), log-stage-untrimmed = journal:d51e9c9 (TurnLog::trim skips spare_.notes; A3).

## Next

1. Done; the lead lands. Jobs were: A1 3b8768 (warm at head), A2 b910eb (fails-without trim-nothing), A3 116e7c + b3e313 (evict_trims_pools; fails-without log-stage-untrimmed), A4 6f626f (seal, recycle, warm: no allocation on a steady turn), A6 9de2f1 (suite).
2. Paste `campaign brief`'s table into Evidence; write Result.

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
| A1 | 261229-110048-3b8768 |
| A2 | 261229-110048-3b8768; fails without: 261229-110052-b910eb (trim-nothing, journal:b3648d1) |
| A3 | 261229-110056-116e7c; fails without: 261229-110101-b3e313 (log-stage-untrimmed, journal:d51e9c9) |
| A4 | 261229-110105-6f626f |
| A5 | docs/mechanisms/turn-log-pools.md, section "TurnDriver's buffers" (journal:9c2563b) |
| A6 | 261229-110109-9de2f1 |

Probe 261227-160519-bcb152 (586454f, untagged) passed too. CI at 9c2563b was running at brief time.

## Result

TurnDriver::trim (turn_driver.h) cuts pending_, flight_, records_ and order_ to their share once the log's groups (new TurnLog::groups()) fall to a quarter of what they were sized for; at zero groups they are freed; skipped in flight or in a sealer, owed to completed(). A 4,096-record peak (4096 slots each, about 1 MB per loop) falls to 1024, 64, 1, 0 slots at 1024, 64, 1, 0 groups, and stays at 4096 at 1500 groups. evict_trims_pools bound is now peak*104 + 4096 (4096 groups: 425,344 B held against 430,080; the untrimmed stage vector gives 621,952 B and fails). Docs: docs/mechanisms/turn-log-pools.md.

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- TurnDriver sizes by the log's live groups (the rule of TurnLog's pools), so the driver needs the count: `TurnLog::groups()` (one accessor; the lead added turn_log.h to the file set).
- The test is the `trim` function in turn_buffers_test.cc, run by the existing ctest case `warm` (`{"warm", [] { warm(); trim(); }}`): CMakeLists.txt is not in the file set, so no new ctest entry. It reads the four private buffers' capacities by explicit instantiation (Steal), as host_test does for Host.
- `trim` skips while a turn is in flight or a sealer is called (the buffers are in use); the leaves since are owed to completed(), as TurnLog's.
- A1/A2 test passes `survivors` 1500 (no trim: 4*1500 > 4096), 1024, 64, 1, 0, between turns and during a turn, and runs the survivors' next turn on the trimmed buffers.

# authority-test-reliability: journal

State: waiting on jobs 261130-123932-cc9334 261130-124338-bce9d7 261130-124348-efc585 261130-124355-2427a3 261130-103925-a57b84
Quest: .campaign/detent/quests/authority-test-reliability.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

A1 restart_wake, cause (probe 261130-103905-430b4c, instrumented service_runtime.cc via
.scratch/atr/probe.patch, never committed; 24 runs 4 at once at main, 12 failed): slow storage I/O
under load, not a lost wake. Every 250 ms sleep that expired had its storage or history job still in
flight (active 1->1); every job that finished during a sleep woke it (active 1->0, woken). A start
runs 3-4 storage jobs (F_FULLFSYNC, full flush mode fixed in service_runtime.cc:586), 160-460 ms
each; over 96 starts the start was up to 1046 ms, storage up to 858 ms, history up to 354 ms, owner
time at most 187 ms. Stops of 257 and 293 ms began with a storage job in flight.
Fix 4d0a3564: start bound applies to start minus storage drive time (io_original_drive_ns sum from the
start's own snapshot, used only when stamped before the constructor returned); a stop begins once two
fresh snapshots show the same submissions all completed; idle seal off. Bounds unchanged (1 s, 200 ms).
Jobs: bce9d7 100 runs at the fix; efc585 fails-without at main (100 runs); 2427a3 mutant (39e5ab7e's
sleep-through defect restored) must still fail at the fix: the check is not loosened.

A2 done in fdbef4a5 (repeat a57b84, queued at fdbef4a5; requeue at the final head).

A4 history_ranges: probe cc9334 (layout trace per write, at main) queued. Hypothesis: /v2/history/layouts
answer grows past the 4096-byte reply bound before a file passes 4x the bound, so the loop never sees one.

## Next

1. Read cc9334; fix history_ranges.
2. Requeue A2 at the final head; campaign verify --for A3; push.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When ready for review: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

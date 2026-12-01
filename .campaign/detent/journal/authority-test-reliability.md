# authority-test-reliability: journal

State: blocked on lead: A1 stop bound needs the stop's storage drive time published (service_runtime.cc); jobs 261130-165501-422bb3 (A2) and 261130-165540-be8464 (A1 attribution) queued
Quest: .campaign/detent/quests/authority-test-reliability.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

A1 restart_wake. Cause: slow storage I/O on a loaded, thermally throttled host (CPU_Speed_Limit
60-66), not a lost wake (probe 430b4c: every expired 250 ms sleep had its job in flight; every job
finishing in a sleep woke it).
- Start, fixed (4d0a3564, 095ada27): the 1 s bound applies to the start minus its storage jobs' drive
  time (io_original_drive_ns sum from the start's own snapshot, told by wake_lateness_ns count 0).
  Probe 7fc958 (8 runs 4 at once): starts up to 1126 ms, storage up to 1022 ms, owner time at most
  337 ms; 6 of 24 restarts over 1 s elapsed, 0 over 1 s of owner time. bce9d7 had failed because the
  first version never accepted the snapshot (ms age 0).
- Stop, blocked: 3 of 32 stops in 7fc958 took 216, 217 and 358 ms. Before each, storage was idle
  (submitted 116 = completed 116, fresh snapshot); after begin_shutdown() the shutdown issued its own
  storage job, in flight 196-308 ms (sleeps "woken active 1->0"). Nothing published after drain()
  carries that job's drive time: health is published only from the service loop, never in the stop's
  drain loop.
- be8464: 100 runs at 095ada27 to show start failures 0 and count stop failures.

A2: c9e35b failed 100 of 100 with "no daemon pid in --status": --status keys the pidfile by --port
(the bound port) while the daemon started with --port 0 holds detent-authority-0.pid, so at main the
stop was silently skipped and cleanup's pkill raced rm. Fixed in e32a1c78 (pid from the pidfile).
Repeat 422bb3 queued (--inputs, counts at the final head).

A4 done: c481cb64; f8d220 100 of 100 at the fix; f48170 fails-without at main.

## Next

1. Lead: rule on the stop metric (Blocked on). Then queue A1 at the final head.
2. Read 422bb3 and be8464; campaign verify --for A3.

## Blocked on

Lead: A1's stop bound (200 ms) cannot be held on a loaded disk without the shutdown's own storage
write being measurable. Exact change needed in src/detent_authority/service_runtime.cc: call
publish_health() once after the stop's drain loop ends (the `while (active || history_active ||
(storage_flight && ...) || ...)` loop at about line 2244, before the pending tasks are completed), so a
/v1/health read after Service::drain() carries io_original_drive_ns including the stop's jobs. The
test then bounds stop time minus (post-drain sum_ns - pre-stop sum_ns), exactly as the start does.
Options: (1) widen this quest's file set to service_runtime.cc for that one call (recommended: one
line, no behavior change); (2) a separate quest; (3) keep stop elapsed-time bound and accept a
load-dependent failure rate (3/32 in 7fc958), which D152 rules out.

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

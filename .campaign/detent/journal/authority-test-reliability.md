# authority-test-reliability: journal

State: waiting on jobs 261130-143357-7fc958 261130-144127-c9e35b 261130-144130-f8d220 261130-144136-f48170
Quest: .campaign/detent/quests/authority-test-reliability.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

A1 restart_wake. Cause (probe 430b4c): slow storage I/O under load, not a lost wake (see Result).
Fix 4d0a3564 failed its repeat bce9d7: every round printed "storage 0 ms" (the start snapshot was never
accepted: its ms age cannot prove it predates the constructor's return, and a role-change publish in the
main loop's first pass may replace it), and stops of 205-282 ms still came after the idle check.
efc585 (fails-without at main) and 2427a3 (mutant) failed as they should. Probe 7fc958 (runtime sleep
trace + startup snapshot fields + stop-time sleeps, at 4d0a3564) decides the next step: if a stop's own
shutdown issues the slow I/O, its drive time is not published anywhere a test can read, and the honest
fix needs a published metric outside this file set (Blocked on).

A2: repeat a57b84 failed on the job's binary path (.scratch/a2/src/... does not exist), not the test.
Requeued as c9e35b (.scratch/atr/a2.sh finds the binary; --inputs so it counts at the final head).

A4 history_ranges. Cause (probe cc9334, at main, layout trace per write): a layout answers only once
history has written the latest seal (503 before). Writing back to back, each transaction about 0.6 s on
a busy disk, history never caught up: in one run every layouts read was 503 for 22 writes (12.7 s); on a
busier host the 30 s ran out. Fix c481cb64: each write waits for the layout before the next; the file,
the 4x-bound and the range checks are unchanged. Jobs: f8d220 (100 runs 4 at once at the fix), f48170
(fails-without at main, 40 runs 4 at once).

## Next

1. Read 7fc958; finish A1 (or write Blocked on).
2. Queue A1 at the final head; campaign verify --for A3; ready for review. Branch pushed at fbf369b6 (CI gives A3 an early read).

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

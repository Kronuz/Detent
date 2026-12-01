# authority-restart-wake: journal

State: blocked on lead: the stop writes only in some rounds (see Blocked on)
Quest: .campaign/detent/quests/authority-restart-wake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Fix at 4856209c. A1 and the 100-of-100 soak passed; the A3 suite is running (261201-034521-2e77c4); branch pushed for CI.

## Next

1. When 261201-034521-2e77c4 and CI finish green: set ready for review, once the lead rules on A2's fails-without.

## Blocked on

Job 261201-042709-7d0dfe (DIAG lines, 5 runs x 4 rounds): the delay never fires in a constructor (armed 0, lagged unchanged between "after stop" and the next ctor): no bleed. Starts with storage 0 (227-359 ms; 981-1022 ms under load in 138891) are constructors with 20-35 syncs each (cumulative counts, ~7-10 ms per real F_FULLFSYNC): the start's recovery syncs run in the constructor, before the first loop pass, so the startup snapshot is not "own" and the test subtracts nothing. That is the start correction's gap (Detent:095ada27, `own`), not a wake bug.

The stop writes in only one round per run (run 1: none; lagged 0 to 4 or 6 once): consensus `Worker::close_store` writes the store's close record only when a checkpoint covers every batch (worker.h close_store), so whether a stop writes depends on checkpoint timing. (b) therefore fails only in the runs where a stop writes (4 of 5 here), not every run.

Options (my recommendation first):
1. Test-only, in the test's file: round 0 starts with a small `consensus.log_entries` so a checkpoint is due and covers its 4 transactions, so round 0's stop writes the close record (round 0's start is not bounded). Unproven: the checkpoint ceilings (node.cc:26-83) may reject a tiny value. One diagnostic job tells.
2. Clamp the stop's subtraction to its own window (min(storage, wall)), as the lead asked, and subtract the lagged syncs the hook itself measured: it removes the -6..-29 ms readings but does not make a stop write.
3. Drop the hook's claim of determinism: (b) at x20 fails with near certainty (a write in 4 of 5 runs of 4 rounds is 1 - 0.2^... over 20 runs), and record it as probabilistic.
Waiting on the lead's choice.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261201-014807-050727 (restart_wake once at the fix: passes; round 0 stop 82 ms wall, 89 ms storage, so 0 ms of the owner's own time) |
| A2 | 261201-035306-138891 (fix x20, sync lag armed); fails-without 261201-035308-3d1925 (old runtime + the same test). Superseded, no lag in the test: soak 261201-014822-07c9de 100 of 100 at the fix; 261201-014824-2664a9 passed at main too, so it was not a fails-without. |
| A3 | suite 261201-034521-2e77c4 (running); CI after the push |

Jobs examined: all three above, failure included. No messages (msg-N) listed.

## Result

`Service::Runtime::run` publishes one more health snapshot after the stop's drain loop (src/detent_authority/service_runtime.cc: publish_health and its leader/serving lambdas moved out of the try; it runs once when the service started and did not fail). `test_restart_wake` reads the storage drive time before `begin_shutdown` and after `drain`, and subtracts the difference from the stop, as it does for the start. No bound changed (D152): the stop still must be under 200 ms.

Measured (A1 job, round 0): stop 82 ms wall, storage 89 ms, so the stop's own time is about 0 ms; the old probe (7fc958) had 196-308 ms of the 216-358 ms slow stops in this write. Soak: 100 of 100 at the fix. Open: A2's fails-without, which an idle host cannot show (Blocked on).

## Rulings I made

None.

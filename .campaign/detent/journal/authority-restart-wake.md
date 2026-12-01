# authority-restart-wake: journal

State: waiting on jobs 261201-042709-7d0dfe (diagnostic: restart_wake -V x6 with per-phase sync counts, 'DIAG' lines). Lead's finding: 138891 run 11 failed on a start (round 3 start 1022 ms, storage 0); rounds 1 and 3 starts sit near 1 s with the delay in the test, stops 0 ms. Cause unknown: either syncs bleed past the disarm or the start waits on a timer; the DIAG lines say which
Quest: .campaign/detent/quests/authority-restart-wake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Fix at 4856209c. A1 and the 100-of-100 soak passed; the A3 suite is running (261201-034521-2e77c4); branch pushed for CI.

## Next

1. When 261201-034521-2e77c4 and CI finish green: set ready for review, once the lead rules on A2's fails-without.

## Blocked on

Nothing. The lead ruled A2's fails-without: option 3, a deterministic delay. Done in the test file alone (no widening): the test replaces the journal's default sync seam (`kronuz::journal::detail::sync_seams.entries[0]`, completion's posix_sync.h) with calls that sleep 250 ms while armed around the stop, so a stop that counts its own write is over 200 ms every run, and the fixed test subtracts it. The bound is untouched (D152). The fails-without commit 4adb533f (kept at refs/scratch/authority-restart-wake-mutant, local) is the fixed test at main's service_runtime.cc. If the Linux io_uring backend ignores the seam, the delay is a no-op there and the test still passes; the proof is the macOS jobs.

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

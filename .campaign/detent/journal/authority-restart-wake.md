# authority-restart-wake: journal

State: waiting on jobs 261201-034521-2e77c4 (A3 suite); A2 fails-without is blocked on the lead (see Blocked on)
Quest: .campaign/detent/quests/authority-restart-wake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Fix at 4856209c. A1 and the 100-of-100 soak passed; the A3 suite is running (261201-034521-2e77c4); branch pushed for CI.

## Next

1. When 261201-034521-2e77c4 and CI finish green: set ready for review, once the lead rules on A2's fails-without.

## Blocked on

A2's fails-without cannot pass as written. Job 261201-014824-2664a9 (plain restart_wake x100 at main 39291062, exclusive, unthrottled host) PASSED 100 of 100, so campaign marks it failed: "the test passed without the fix". The flake is load-dependent (probe 7fc958: 3 of 32 stops under a busy disk); an idle exclusive host does not reproduce it at main. Decision for the lead, options:
1. Accept the soak at the fix plus the mechanism evidence (A1: the stop's snapshot now carries the shutdown's own write; the test subtracts it), and waive the fails-without.
2. Add a deterministic fails-without: a job at main's src with the fixed test under an fsync load (a `dd conv=fsync` loop beside it) expecting a failure; it is probabilistic, and I cannot promise it fails.
3. Add a test hook that slows the storage drive (a service-level delay), so the old stop fails deterministically; that changes the file set (service code/test support).
Recommendation: 1, since the mechanism is visible in the output (round 0 stop: 82 ms wall of which 89 ms storage; the write the old test counted as the stop's).

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261201-014807-050727 (restart_wake once at the fix: passes; round 0 stop 82 ms wall, 89 ms storage, so 0 ms of the owner's own time) |
| A2 | soak 261201-014822-07c9de passed 100 of 100 at the fix (exclusive); fails-without 261201-014824-2664a9 FAILED: the test passed 100 of 100 at main too (see Blocked on) |
| A3 | suite 261201-034521-2e77c4 (running); CI after the push |

Jobs examined: all three above, failure included. No messages (msg-N) listed.

## Result

`Service::Runtime::run` publishes one more health snapshot after the stop's drain loop (src/detent_authority/service_runtime.cc: publish_health and its leader/serving lambdas moved out of the try; it runs once when the service started and did not fail). `test_restart_wake` reads the storage drive time before `begin_shutdown` and after `drain`, and subtracts the difference from the stop, as it does for the start. No bound changed (D152): the stop still must be under 200 ms.

Measured (A1 job, round 0): stop 82 ms wall, storage 89 ms, so the stop's own time is about 0 ms; the old probe (7fc958) had 196-308 ms of the 216-358 ms slow stops in this write. Soak: 100 of 100 at the fix. Open: A2's fails-without, which an idle host cannot show (Blocked on).

## Rulings I made

None.

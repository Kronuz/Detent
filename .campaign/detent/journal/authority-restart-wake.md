# authority-restart-wake: journal

State: waiting on jobs 261201-062358-3ff88f (A2 x20 -V at the head a6f4df26, until-fail; queued), 261201-063631-f1feda (campaign verify suite, A3; resubmitted at the docs head). Pushed to origin. Fails-without 261201-062401-9465ab at mutant 2f33974e (head + main's service_runtime.cc): 20 of 20 runs failed, round 2 'started in 1496-1646 ms' with 0 ms published, and round 0 stops 1061-1681 ms; the pass condition is met (exit 8). Earlier: 261201-054150-bffebb (stop fails-without at d800ec64, 20 of 20), 261201-054148-8aa841 (run 14 start 1020 ms, nothing subtracted); smoke 261201-062011-8b31d1 10 of 10 at a6f4df26. Next: read 3ff88f whole; if 20 of 20 pass, fill Evidence, mark ready for review.
Quest: .campaign/detent/quests/authority-restart-wake.md (the lead's; never edit it)

## Doing

msg-1 answered: the lead's ruling (round 0 stop takes a delayed sync; one subtraction for starts and stops) is in the test (8d00e162), and the finding in 261201-051234-c1db66 held in every run: each writing stop (delayed syncs > 0) begins with retirement_turn io_job=1 and waits for it; every stop that begins with io_job=0 closes with no write (close_store closed=0 seq=0 base=0); checkpoint fields are 0 before every stop. So 1cd2a921 creates the condition by construction: round 0 arms the sync delay, sends one transaction on a thread, and begins the stop once its persist's first delayed sync starts; the stop waits on it, then closes the group. The assertion that round 0's stop took delayed syncs counts syncs after the persist's first. Rounds 1-3 stop once storage is idle. Diagnostics (getenv, DIAG prints, log_entries, per-sync logging, .scratch/diag.sh) removed.

## Next

0. If a start fails its 1000 ms bound under load, the constructor's 20-35 syncs are outside this quest's fix: record the number as a follow-up finding (981-1022 ms), not a test change.

1. Read both jobs: x20 passes; fails-without fails on the stop bound every run (read its log).
2. Push (GH_TOKEN=$(gh auth token --user Kronuz) git push -u origin HEAD), `campaign verify authority-restart-wake` for A3, fill Evidence, ready for review.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261201-014807-050727 (restart_wake once at the fix: passes; round 0 stop 82 ms wall, 89 ms storage, so 0 ms of the owner's own time) |
| A2 | pending: 261201-062358-3ff88f (x20 at the head); fails-without 261201-062401-9465ab (mutant 2f33974e, 20 of 20 failed on the start and stop bounds), 261201-054150-bffebb (the stop alone at d800ec64, 20 of 20); failed earlier: 261201-054148-8aa841 (a start at 1020 ms, nothing subtracted: fixed by start_io_drive_ns). |
| A3 | pending: 261201-063631-f1feda (campaign verify); CI after the push |

Jobs examined: all three above, failure included. No messages (msg-N) listed.

## Result

`Service::Runtime::run` publishes one more health snapshot after the stop's drain loop (src/detent_authority/service_runtime.cc: publish_health and its leader/serving lambdas moved out of the try; it runs once when the service started and did not fail). `test_restart_wake` reads the storage drive time before `begin_shutdown` and after `drain`, and subtracts the difference from the stop, as it does for the start. No bound changed (D152): the stop still must be under 200 ms.

Measured (A1 job, round 0): stop 82 ms wall, storage 89 ms, so the stop's own time is about 0 ms; the old probe (7fc958) had 196-308 ms of the 216-358 ms slow stops in this write. Soak: 100 of 100 at the fix. Open: A2's fails-without, which an idle host cannot show (Blocked on).

## Rulings I made

- The start publishes `start_io_drive_ns` and `start_ns` (health, fixed when the start completes): the storage jobs' drive time plus the wall of the owner's storage steps that sync on its thread (format check and stamp, node construction, history attach, recover or create, the pre-ready service steps, Start); and the start's length. Replay stays the owner's own time. The published figure was under the syncs' time while recover, node construction, and the pre-ready steps ran unwrapped (jobs above); the hook's window now ends at `start_ns` (a constructor returning late under load counts the first persist's syncs, which run after the start), and the cross-check caps the syncs at the window's wall (overlapping syncs sum above it), for the stop too. Files: only service_runtime.cc and the test; Lead accepted the recover() decode counting as start storage (msg: lead on rulings); the fields are documented in docs/AUTHORITY_READINESS.md (02bf4454), added to the file set by the lead.
- Round 2 delays the start's first 5 syncs by 250 ms (lag_budget) so a start with no subtraction is over 1000 ms; the test fails if fewer than 5 were delayed.

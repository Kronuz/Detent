# authority-restart-wake: journal

State: waiting on jobs 261201-053633-233750 (A2 x20 at 4923e51c), 261201-053650-9833bb (A2 fails-without: main's service_runtime.cc as local ref refs/mutants/authority-restart-wake = 7a43ec41, until-pass:20, passes only if every run fails). Lead's correction applied in 4923e51c: 052711-7b2ac9 passed x20 but 052715-ef8064 passed at main (the hook's own sync time made the test compute what the fix computes), so the stop and start bounds use the service's published storage time again; the hook only cross-checks the stop figure (>= hook sync time - 20 ms, <= stop wall). Cancelled diagnostic jobs 053517-8f0690, 053521-06f269.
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
| A2 | 261201-035306-138891 (fix x20, sync lag armed); fails-without 261201-035308-3d1925 (old runtime + the same test). Superseded, no lag in the test: soak 261201-014822-07c9de 100 of 100 at the fix; 261201-014824-2664a9 passed at main too, so it was not a fails-without. |
| A3 | `campaign verify` after the push; CI after the push |

Jobs examined: all three above, failure included. No messages (msg-N) listed.

## Result

`Service::Runtime::run` publishes one more health snapshot after the stop's drain loop (src/detent_authority/service_runtime.cc: publish_health and its leader/serving lambdas moved out of the try; it runs once when the service started and did not fail). `test_restart_wake` reads the storage drive time before `begin_shutdown` and after `drain`, and subtracts the difference from the stop, as it does for the start. No bound changed (D152): the stop still must be under 200 ms.

Measured (A1 job, round 0): stop 82 ms wall, storage 89 ms, so the stop's own time is about 0 ms; the old probe (7fc958) had 196-308 ms of the 216-358 ms slow stops in this write. Soak: 100 of 100 at the fix. Open: A2's fails-without, which an idle host cannot show (Blocked on).

## Rulings I made

None.

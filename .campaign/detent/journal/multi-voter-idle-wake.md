# multi-voter-idle-wake: journal

State: blocked on lead: file set (msg-492: service_runtime.cc, tests/detent_authority/CMakeLists.txt); A1 test at main queued
Quest: .campaign/detent/quests/multi-voter-idle-wake.md (the lead's; never edit it)

## Doing

Session 3 (2026-12-01): merged main at Detent:24e58ef5 (consensus pin 00207af carries
`PeerOptions::wake` and `Worker::next_deadline`: no pin bump is left). Build and suite at the
merge: job 261201-014655-a6a438. Test tests/detent_authority/test_multi_voter_idle.py written:
three daemons idle 10 s; per voter, owner turns <= 2 x (admitted frames + health and heartbeat
deadlines) + 50 (A1), and <= 5% of admitted frames wait above 16 ms (A2).

## Next

1. Lead widens the file set (msg-492) to src/detent_authority/service_runtime.cc (the owner
   loop moved there from service.cc; held by authority-restart-wake) and
   tests/detent_authority/CMakeLists.txt (held by server-composition-adoption).
2. Then in service_runtime.cc: `peer_options->wake = [wake] { wake.raise(); }`; the history fetch
   wrapped so its `done` raises the wake; `wake_by` goes; `transient` drops `peers` and gains
   retained inputs, `worker().runnable()` and a snapshot transfer in flight; the idle sleep ends
   by origin + `worker().next_deadline()` ms; `in_flight` drops `peers` and counts outstanding
   history fetches; the stop drain keeps a 1 ms poll for Peers only (stop() leaves no wake).
3. Mutant patch test_multi_voter_idle_mutant_no_wake.patch (drops the wake) for A2.

The draft of step 2 is .scratch/detent/multi-voter-idle-wake/owner-loop.patch (scratch, not
committed: the file is outside the set); probe 261201-015551-147f45 runs the test with it applied.

Messages: msg-1 and msg-2 (lead): answered. B1-B3 resolved as ruled; main merged at
Detent:24e58ef5 and built first (261201-014655-a6a438); the files the change needs are named to
the lead in msg-492.

## Blocked on

B4 (lead, msg-492): widen the file set to src/detent_authority/service_runtime.cc (held by
authority-restart-wake) and tests/detent_authority/CMakeLists.txt (held by
server-composition-adoption, `tests/*/CMakeLists.txt`). Recommended: widen now; the change is
the draft patch (about 40 lines in the owner loop) plus one add_test with FIXTURES_REQUIRED
authority_tls. B1-B3: resolved (msg-2).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | <no evidence yet> |
| A2 | <no evidence yet> |
| A3 | <no evidence yet> |

Probe jobs (not evidence): 261121-131854-a90774 (build, consensus a73c6e3 cascade),
261121-131855-852b66 (check_pins at the same commit): failed, 3 mismatches, as B2 predicts:
completion d8b538c declares task 18eb516, http_lib c813531 and reactor ab69cf2 declare bdafa5f,
the manifest pins 95798a0. The build job failed at configure: `completion::asio` not built (B2).

## Result

None yet.

## Rulings I made

- R1: the probe commit Detent:eab1d2d9 edits cmake/dependencies.json, outside the file set, because
  the assignment names the pin bump; it moves journal, completion and task with consensus because no
  consensus main commit past 0acfaff pins the journal Detent pins. Reverted at Detent:810d2d31.

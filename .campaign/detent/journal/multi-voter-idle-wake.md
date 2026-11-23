# multi-voter-idle-wake: journal

State: blocked on lead: B1 resolved (consensus:a068ba0 has PeerOptions::wake); B2 (pin wave) and B3 (service.cc held) stop the work
Quest: .campaign/detent/quests/multi-voter-idle-wake.md (the lead's; never edit it)

## Doing

Nothing (session 2, 2026-11-21): every step the quest needs is outside its file set or held by
another quest (Blocked on B2, B3). No code written; nothing running.

## Next

1. Lead: rule on B2 and B3 below (B1 is resolved).
2. After the rulings: service.cc drops `wake_by`; the turn sleeps until min(its deadlines,
   origin + `node.worker().next_deadline()` ms); `transient` loses `peers` and gains what Peers
   leaves the owner (a retained input admit() refused: `occupancy().retained_inputs`, a channel
   transfer in flight, `worker().runnable()`); the stop loop's `peers && !retiring` sleep goes too.
   `peer_options->wake = [&wake] { wake.raise(); }` (service.cc:1826, before AuthorityPeers is
   built at :2070); `wake_by` (:1566) and `peers` in `in_flight` (:1573) go.
   Tests in tests/detent_authority: A1 three voters idle 10 s
   counting `owner_turn_ns.count`; A2 a frame during an idle wait admitted within one turn, mutant
   dropping the wake.

## Blocked on

B1: resolved at consensus:a068ba0 (consensus-peers-wake, checked 2026-11-22).
`PeerOptions::wake` (include/consensus/transport/peers.h:52-56), a `std::function<void()>`,
runs on the executor from Peers' own completions when owner work waits: a Control input for
admit(), a Bulk frame or written snapshot frame for the channel, a Bulk session opened or lost.
Detent sets it to `OwnerWake::raise` in service.cc; no consensus change is left.

B2 (lead): the bump to a068ba0 is still a pin wave. Its CMakeLists.txt declares task 95798a0,
completion d8b538c and journal 9e11713 (unchanged since consensus:8894776); Detent pins task
bdafa5f, completion 560c288, journal e5f6ff1. Declared task pins disagree, checked at the pinned
commits: journal 9e11713 declares 95798a0, completion d8b538c 18eb516, http c813531 and reactor
ab69cf2 bdafa5f. At the heads they still disagree: completion 02ab67f and journal 8b063a1 declare
95798a0, http 944e8cf and reactor 01db032 declare 18eb516. So check_pins fails for any task Detent
picks until those libraries agree (pin-wave's work; planned, after reader-s6 and legacy-h).
The cascade also breaks Detent's configure (probe 261121-131854-a90774, Detent:eab1d2d9): journal
9e11713 sets a normal `COMPLETION_ASIO OFF` before populating completion, which shadows Detent's
cache `COMPLETION_ASIO ON` (CMakeLists.txt:94), so `completion::asio` is not built and
src/CMakeLists.txt:73 and src/detent_authority/CMakeLists.txt:27 fail. The fix is Detent's
CMakeLists.txt making completion available before consensus, as consensus does standalone
(its CMakeLists.txt:9-15). That file and cmake/dependencies.json are outside this file set.

B3 (lead): the owner-loop change is src/detent_authority/service.cc (`wake_by` :1566, `in_flight`
:1573, the PeerOptions at :1826), held by restart-capacity and server-composition-adoption; per
the assignment, not forced. Registering the test needs tests/detent_authority/CMakeLists.txt,
also outside the file set (tests/detent_authority/test_multi_voter_idle*).
- (a) Recommended: order this quest after pin-wave (consensus, journal, completion, task, http,
  reactor together, with the completion-before-consensus fix) and after restart-capacity and
  server-composition-adoption; widen the file set to service.cc and
  tests/detent_authority/CMakeLists.txt. The change is then about 10 lines plus the A1/A2 test.
- (b) A consensus-only wave now as its own quest (the same six libraries at commits that agree on
  task, plus the CMake order fix), so this quest need not wait on reader-s6 and legacy-h. Only if
  pin-wave stays far off.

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

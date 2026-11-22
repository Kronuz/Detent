# multi-voter-idle-wake: journal

State: blocked on lead: B1 resolved (consensus:a068ba0 has PeerOptions::wake); B2 (pin wave) and B3 (service.cc held) stop the work
Quest: .campaign/detent/quests/multi-voter-idle-wake.md (the lead's; never edit it)

## Doing

Nothing (session 2, 2026-11-21): every step the quest needs is outside its file set or held by
another quest (Blocked on B2, B3). No code written; nothing running.

## Next

1. Lead: rule on B1 and B2 below.
2. After the rulings: service.cc drops `wake_by`; the turn sleeps until min(its deadlines,
   origin + `node.worker().next_deadline()` ms); `transient` loses `peers` and gains what Peers
   leaves the owner (a retained input admit() refused: `occupancy().retained_inputs`, a channel
   transfer in flight, `worker().runnable()`); the stop loop's `peers && !retiring` sleep goes too.
   `peer_options->wake = [&wake] { wake.raise(); }` (service.cc:1826, before AuthorityPeers is
   built at :2070); `wake_by` (:1566) and `peers` in `in_flight` (:1573) go. Tests in tests/detent_authority: A1 three voters idle 10 s
   counting `owner_turn_ns.count`; A2 a frame during an idle wait admitted within one turn, mutant
   dropping the wake.

## Blocked on

B1: resolved. consensus:a068ba0 (consensus-peers-wake) adds `PeerOptions::wake`
(peers.h:52-56), called on the executor for a Control input awaiting admit(), a Bulk or snapshot
frame, a Bulk session opened or lost.

B2 still holds at consensus:a068ba0: its CMakeLists.txt declares task 95798a0, completion d8b538c,
journal 9e11713, unchanged from a73c6e3; Detent pins task bdafa5f, completion 560c288, journal
e5f6ff1, and http c813531 and reactor ab69cf2 still declare task bdafa5f, so check_pins fails for
any task Detent picks. New: the cascade does not configure either. Probe 261121-131854-a90774
(Detent:eab1d2d9) failed at cmake generate: completion d8b538c has no `completion::asio` target,
which src/CMakeLists.txt:73 (detent_delivery_coordinator) and src/detent_authority/CMakeLists.txt:27
(detent_authority_transport) link. So the bump also edits those two files. pin-wave is planned, not
landed (`campaign status pin-wave`: after reader-s6, legacy-h).

B3 (lead): the change is in src/detent_authority/service.cc (the owner loop, `wake_by`, the
PeerOptions it builds), which restart-capacity and server-composition-adoption hold; the lead's
assignment says not to force it. The file set (tests/detent_authority/test_multi_voter_idle*) also
lacks cmake/dependencies.json, src/CMakeLists.txt, src/detent_authority/CMakeLists.txt (B2) and
tests/detent_authority/CMakeLists.txt (registering the new test).
- (a) Recommended: order this quest after pin-wave (which carries the consensus, journal,
  completion, task move and the `completion::asio` rename) and after restart-capacity and
  server-composition-adoption land; then widen the file set to service.cc and
  tests/detent_authority/CMakeLists.txt. The change is then about 10 lines in service.cc plus the
  A1/A2 test.
- (b) A consensus-only pin wave now (consensus, journal, completion, task, plus http and reactor at
  commits that declare that task, and the two CMake target renames), as its own quest, so this one
  need not wait for reader-s6 and legacy-h. Only if pin-wave stays far off.

Earlier analysis (session 1), kept for the record:

B1 (lead): consensus has no Peers wake at any commit, main a73c6e3 included. `Peers` takes only an
executor, a host and options; its reader retains a Control frame's input and waits on its own
`admission_wake` until the owner calls `admit()` (peers.h `reader`, `admit`), and calls nothing the
host could hook (`PeerHost` is `worker()` and `channel()`, read only in `admit()` and by the Bulk
lane). consensus:0acfaff's wake is the Driver's (driver.h: inputs mark a group ready), which the
authority does not use: it drives a Worker with `Peers`.
- (a) Recommended: a consensus quest (peers-owner-wake): `PeerOptions::wake`, a
  `std::function<void()>` (empty: none), called on the executor after each event that leaves the
  owner work: a reader retains a Control input, a Bulk frame reaches the channel, a session closes,
  a snapshot frame is consumed. Detent passes `OwnerWake::raise`. A Peers test counts one wake per
  received frame and none at rest. This quest then pins past it.
- (b) Detent wraps Peers' executor so every Peers completion raises the wake: no consensus change,
  but it wakes on every write, keepalive and timer too (not "only deadlines and frames"), and an
  `any_io_executor` adapter is fragile. Not recommended.
- (c) Fold into detent-on-drivers (Driver + HostTransport wake groups on input): no Peers change,
  but far later.

B2 (lead): the bump is a pin wave, not one pin. The first consensus main commit past 0acfaff
(consensus:8894776, 2026-11-20) and every later one pin journal 9e11713, completion d8b538c and
task 95798a0; Detent pins journal e5f6ff1 (97 commits behind), completion 560c288 and task
bdafa5f. The declared task pins disagree among the libraries: consensus and journal 9e11713
declare 95798a0, completion d8b538c declares 18eb516, http c813531 and reactor ab69cf2 declare
bdafa5f (their heads 18eb516). So check_pins (CI) fails whatever task Detent picks until those
libraries agree, which is pin-wave's work (msg-193 there), and cmake/dependencies.json is not in
this quest's file set (server-composition-adoption also changes it).
- (a) Recommended: order this quest after pin-wave (or a consensus-only wave that moves consensus,
  journal, completion and task together once their task pins agree) and after B1(a). This quest
  then changes only service.cc and its tests.
- (b) Carry the cascade here (Detent:eab1d2d9 is that probe): only if the build job passes, and
  with check_pins red until task pins agree, so it cannot land green.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | <no evidence yet> |
| A2 | <no evidence yet> |
| A3 | <no evidence yet> |

Probe jobs (not evidence): 261121-131854-a90774 (build, consensus a73c6e3 cascade),
261121-131855-852b66 (check_pins at the same commit): failed, 3 mismatches, as B2 predicts:
completion d8b538c declares task 18eb516, http_lib c813531 and reactor ab69cf2 declare bdafa5f,
the manifest pins 95798a0. The build job was still queued when this session ended; the lead reads
it (`campaign job show 261121-131854-a90774`).

## Result

None yet.

## Rulings I made

- R1: the probe commit Detent:eab1d2d9 edits cmake/dependencies.json, outside the file set, because
  the assignment names the pin bump; it moves journal, completion and task with consensus because no
  consensus main commit past 0acfaff pins the journal Detent pins. Reverted if the lead rules B2(a).

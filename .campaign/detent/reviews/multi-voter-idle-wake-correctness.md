# multi-voter-idle-wake review: correctness

Commit: Detent:daf8e7e284d10738a7296a6c3049ef3939eabe56 (code Detent:fba92f76; later branch commits, to 6826d503, are journal only)
Verdict: CHANGES
Date: 2026-12-02

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

The runtime is right: with the two tests brought to main's configuration and command line, the
idle and persist tests pass, both mutants fail for their own reasons, and I found no lost wakeup.
What blocks is the merge with main: the tree does not build, and neither of the quest's tests can
start a voter, so no A1, A2 or A3 job has passed at any commit since the 18ae8eb1 merge.

## Evidence I relied on

- 261202-024310-2e9c85 (build at daf8e7e2): failed, log lines 726-730. CI 46802271587 (8c738e47,
  same tests and CMake): the same compile error on all seven platform jobs.
- 261202-024501-ce5627, ef8d17, 42a73e (reruns at 449aaa12, the same code): failed. Every idle
  run stops at "node 0 exited"; the persist test aborts with "unknown or duplicate field".
- The chain 70b30b, acc30c, a90d00, 3391b5 and d7e6d7 never ran: skipped after 2e9c85.
- Read whole: the quest file, the journal at 6826d503, `git diff main...fba92f76` (merge base
  59060dd8 = main's code, whose service_runtime.cc is c664fd54's), `OwnerWake`
  (include/detent/owner_loop.hh), `Runtime::sleep` and `StorageWait`, the start, serving and stop
  loops, `PeerHistory`, and consensus 00207af's `Peers` (wake sites, `admit`, `occupancy`) and
  `Worker` (`busy`, `runnable`, `next_deadline`, `submit_retained`).

## What I checked myself

Scripts are in `.scratch/detent/review-multi-voter-idle-wake-correctness/`. `build.sh` builds
only detent-authority, the persist test and test_authority_restart_wake, which sidesteps F1.
`common.sh` `fix_cfg` brings the idle test to main's shape in the job checkout: credentials go in
a private secrets file, as in test_multivoter.py, and the daemon gets `--config`. All jobs ran at
daf8e7e2, light, in slot review-mvi-correctness.

- p0 261202-025254-f8f652 (the shipped tests as they are): 2 of 2 failed. Idle: "node 0 exited".
  Persist: "unknown or duplicate field". This is F2.
- p1 261202-025315-db655f (configuration fixed; the CLI fix was not in yet):
  - Persist passed 3 of 3. Each follower took 10-17 turns with an input retained while
    persisting, and 0 polls.
  - test_authority_restart_wake passed.
  - Idle failed 3 of 3 on "detent-authority: unknown argument: --authority" (F2's second half).
- p1b 261202-031930-0b7b07 (configuration and CLI fixed): idle passed 3 of 3. A1 by value, per
  10.53 s window:
  - Followers took 162-165 turns, about 15.5 per second, for 95-98 frames and 42 deadlines,
    against bounds of 324-330. None of their frames waited above 16 ms.
  - Leaders took 422-433 turns, about 41 per second, for 190-194 frames and 147 deadlines,
    against bounds of 725-733. One frame per run waited above 16 ms; the test allows 5%.
- p3 261202-025319-9ae768 (the shipped retained-poll mutant): it applies at offset +176, and all
  3 of 3 runs failed on the polls. Node 1 polled 2756, 2561 and 2085 times, against 0 at the head
  (p1).
- p2b 261202-031933-0835f9 (the shipped no-wake mutant, regenerated at fba92f76): it applies,
  and 2 of 2 runs failed on admission only, which is the right reason:
  - 42-47 of 47-54 follower frames and 20-40 of 87-89 leader frames waited above 16 ms.
  - Followers took 64-79 turns, under their bounds of 228-242.
  - No run failed on startup or on a missing leader.
- p4b 261202-031936-147e0c (A1's baseline: main's runtime, 59060dd8, under the same test): it
  failed on turns. The three voters took 8886-8910 turns in 10.53 s, about 845 per second,
  against bounds of 304-687. At the head (p1b), a follower takes about 55 times fewer turns and
  the leader about 21 times fewer.
- p5b 261202-031938-2b9331 (stop as a wake source): three voters idled 3 s, then took SIGTERM, a
  follower first and then the leader. Every daemon exited in 4-5 ms with status 0, in 3 of 3 runs.
- Q1, lost wakeups, read against the code: none found. `OwnerWake` is level-triggered:
  `begin_turn()` clears the flag only at the head of a turn, so a raise that comes later makes
  `arm()` expire at once, or posts a cancel to the wait. Peers run on the owner's io_context, so
  no Peers completion runs between `arm()` and `async_wait`. Each wake source, checked against the
  sleep predicate:
  - A control frame: `wake()` after `input.emplace`. `admit()` hands over one input per turn.
    What it leaves is `retained`, which polls at 1 ms unless the Worker is `persisting`.
  - A retained input while the Worker persists (`busy() && active`): `submit_retained` refuses
    with Busy whenever `core_->busy()`. `active` means a completion is in flight, and the
    completion handler clears `active` and then raises. Any other refusal (Pressure, maintenance
    or output) leaves `persisting` false, so the loop polls.
  - Bulk frames, session open or lost, and a written snapshot frame: Peers raises. A snapshot in
    progress is also `transient`.
  - A fetch reply: `--fetching; done(); raise()` on the owner. History's callback runs `attempt()`
    synchronously, and the write it queues raises at its completion.
  - Deadlines: `next_deadline()` is read after the turn's `service()` and admits. It is mapped to
    `origin + ms`, the same origin `tick` uses.
  - Stop: `Service::stop` and `drain` raise after they set `stopping_`, and the loop checks
    `stopping_` at the head of each turn. p5b measured it at 4-5 ms.
- Q3: the idle claim is measured by value. The test prints each voter's turns, frames and
  deadlines, and bounds turns at 2 x (frames + deadlines) + 50. The head runs at 0.50-0.59 of that
  bound; main runs at 13-29 times it (p4b). The retained-poll claim is a value too: polls == 0,
  against 2085-2756 for the mutant (p3). Latency is bounded: at most 5% of frames may wait above
  16 ms, and the contention job reruns the test, so it bounds latency under load once it runs
  (F1 and F2 skipped it).
- Q4: both mutants fail for the right reason (p2b, p3). a90d00's command asserts its reason.
  acc30c's command does not (F3).
- Q2, the merge's stop accounting: the single-voter path is unchanged. With `peers` null,
  `wake_by` was the identity, `fetching` is always 0, and the stop loop's new expression gives
  `storage_wait`. That makes every restart-wake line identical for a single voter. `StorageWait`,
  `SyncSlot`, the sliced `sleep` and the `publish_health` lambda (now ahead of the try) are
  byte-identical to c664fd54. test_authority_restart_wake passed in p1.
  - With peers, the stop sleeps 1 ms only while Peers drain after retirement, as main did. It
    sleeps until the completion (250 ms cap, sliced) only while it retires with I/O in flight.
  - Restart-wake's exclusive measurements are single-voter only (test_restart_wake.cc:82), so the
    multi-voter stop's own time is not measured by any test (N5).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | The tree does not build. test_authority_leader_wait links only `detent::authority_node`, which carries no asio include path. leader_wait.hh includes task_asio.hh, which fails on `asio/any_io_executor.hpp`. This has failed since 5c142ab2 (b33890). | 2e9c85 log 726-730; CI 46802271587, all 7 platforms | tests/detent_authority/CMakeLists.txt:117: also link `task::asio`, as `detent_authority_transport` does. Its test is the full build and suite. |
| F2 | yes | defect | Neither of the quest's tests can start at the head. test_multi_voter_idle.py writes `credentials` inline in each node's file, which main's D175 (02ff4903, merged at 18ae8eb1) rejects ("unknown or duplicate field"). The idle test also starts the daemon with `--authority`, which main removed ("unknown argument: --authority"). The persist test loads the same files. No A1/A2 run has passed since 18ae8eb1. | p0 f8f652; p1 db655f; ce5627, ef8d17, 42a73e | Write a private secrets file as test_multivoter.py's `private_authority` does, and pass `--config`. That is `fix_cfg`'s edit, after which p1b and p1 pass. The fixed tests passing in the suite is the check. |
| F3 | yes | gap | The no-wake mutant job (acc30c) takes the exit status of `git apply && build && test` as its result. It fails without the fix for any reason: a patch that does not apply, a build error, or F2's startup exit. At this head it would have passed on "node 0 exited". | p0 f8f652 (the startup failure the mutant would inherit); the acc30c command | Assert the reason, as a90d00 does: require "waited above 16 ms" in the output and no "exited" or "no leader". p2_nowake.sh does that. |
| N1 | no | gap | The persist test asserts polls == 0 but not how long the retained input waits once the held sync is released. A mutant that dropped the storage completion's raise could pass it. That raise is loop-idle-waits' code and the single-voter idle tests cover it. | test_multi_voter_idle_persist.cc:205-227 | Optional: assert the follower's `decoded_to_admitted` for the retried append after release. |
| N2 | no | nit | `fetching` is never decremented for fetches dropped by `PeerHistory::stop()`, because `want` and `answered` return without `done`. It is read only by the start loops' `idle()`, which have ended by then. | service_runtime.cc:975-983; peer_history.cc:21-37,61-64 | None needed. |
| N3 | no | nit | `node.worker().runnable()` now counts as transient for a single voter too, so it sleeps 1 ms rather than until its deadline. This is the safe direction, and it is outside the multi-voter branch the quest names. | service_runtime.cc:2307 | None needed. |
| N4 | no | nit | The retained-poll patch's hunk header is stale (@@ -2129). It applies at offset +176. | p3 log | Regenerate it with the next change. |
| N5 | no | gap | No test measures a multi-voter stop's own time. Restart-wake's tests are single-voter. | test_restart_wake.cc:82 | Optional. |

## Not run

- The full suite and CI: both are blocked by F1.
- The contention job (3391b5): skipped. I did not rerun it under hogs. p1b ran on a host at load
  70-335 and kept followers at 0 frames above 16 ms.
- TSan: the wake paths are single-threaded on the owner's io_context, apart from `raise()`'s
  atomic flag. That is CI's job.
- Linux's native ring with the persist test, which runs on "fallback" by design.

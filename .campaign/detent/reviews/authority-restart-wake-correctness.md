# authority-restart-wake review: correctness

Commit: Detent:b385ef570446 (later branch commits, to f4788233, are journal only)
Verdict: CHANGES
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Round 2. It re-reviews the restart wake mechanism as a whole: the start's ready and replay loops,
the stop's drain, `storage_wait_ns` / `start_storage_wait_ns`, and the test's lower check and cap.
Round 1's F1-F5 are closed: F1 by the owner-wait figure and the cap (see R1 for what the cap still
lets through), F2 by the Linux default-backend pass, F3 and F5 by text and test changes, and F4 by
the union count.

## Evidence I relied on

- A2: x20 261201-103949-b1cc46 (20 of 20 at b385ef57). Fails-without jobs 261201-103946-85b2a6 and
  261201-101216-a3936d (10 of 10 each at mutants of 29d62356), and 5e80af, 5b3fb5, ff0acb and 5df53c
  (5 of 5 each). Together they show that the replay-loop predicate and the cap catch what they name.
- CI 46717354132 at b385ef57: success on attempt 2. restart_wake passed on linux-x86_64-gcc,
  linux-x86_64-clang, linux-arm64-gcc, linux-asan-ubsan, linux-tsan, macos-arm64 and macos-x86_64.
  Attempt 1 failed only `test_authority_frames_service` on ASan (session_busy).
- Read whole: the quest file, the journal at f4788233, `git diff main...b385ef57` of
  service_runtime.cc, test_restart_wake.cc and AUTHORITY_READINESS.md, commits c4f33ea1 and
  b385ef57, and `OwnerWake` (include/detent/owner_loop.hh). Also read `Worker::runnable`
  (consensus@00207afb include/consensus/worker.h:235) and the driver's drive loop
  (completion@834bbbd include/completion/asio_completion.h:254-342).

## What I checked myself

Scripts are in `.scratch/detent/review-authority-restart-wake-correctness-r2/`. `patch.py`
instruments one build, and `PROBE_MODE` picks the configuration. `probe.sh MODE:RUNS ...` builds and
runs each mode, and `analyze.py` prints the summary. Rerun on a fix with the same commands as the
two jobs below.

- 261201-115824-0916cd (b385ef57; modes none 3, race 8, race_spin 8, hold 4, ready_old 8,
  drive_block 5): every mode passed the shipped test. 355 sleeps in total.
  - Q1, lost wake (race, race_spin): each job sync completes, then is held until the owner flags
    the sleep it is entering; race_spin also spins the owner 3 ms between the flag and `arm()`.
    Ready-loop sleeps released during the sleep woke 0.20 ms after the release at the median
    (5.04 ms at most) in race, and 0.27 ms (2.87 ms at most) in race_spin. The drain sleeps that
    ran to the timer after a release ended with the job still in flight, because its next primitive
    is a lagged 250 ms sync. Of 223 timer-ended sleeps, none ended with nothing in flight.
    `begin_turn()` before the visit plus `arm()` reading the flag covers a completion posted
    between the check and the sleep. Completions settle on the owner thread, so none interleaves
    with the predicate. The replay loop never slept in any mode, so its sleep branch is reached only
    through the same `OwnerWake` path.
  - Q2, spin (hold: every job sync in a start or stop window takes 400 ms longer): the ready loop
    waited up to 2525 ms of wall time on 121 ms of CPU (0.05). The drain waited 4034 ms on 185 ms.
    The replay loop yielded up to 21 times with a job in flight and no applied progress, but ran at
    most 2.4 ms. No loop burns CPU on a slow job.
  - Q3, ready-loop gap (ready_old: only the ready loop's `if (in_flight())` restored): 24 of 32
    starts slept after ready. Each of those sleeps was on a history job with no journal job in
    flight, so none was counted, and the longest was 28.9 ms. The worst start's own time was 62 ms,
    against 14 ms at the head. The shipped test passed 8 of 8. See R2.
  - Q4, drive_block at 500 ms: the block lay inside the job's own lagged syncs, so it measured
    nothing. That is the reason for the next job.
- 261201-123548-77b555 (b385ef57, `PROBE_BLOCK_MS=2000`; none 2, drive_block 5): a posted handler
  blocks the owner thread for 2 s while the drain sleeps on round 0's journal job. Stop wall time
  went from 1076-1092 ms to 2564-3139 ms. The published stop storage went from 1094 ms to
  2550-3102 ms, but the hook's syncs stayed at 1094-1680 ms. The cap followed the drive
  (2568-3132 ms), the stop's own time stayed between -16 and 37 ms, and the test passed 5 of 5.
  See R1.
- Q5: CI prints no output for passing tests. `main()` ORs both passes, and the second runs
  unconditionally, so a green exit means both returned 0. Nothing asserts that the default pass ran
  on io_uring (R4).
- Starts in the 0916cd runs: `history syncs delayed` read 0 in all 144 (R3).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| R1 | yes | gap | The cap does not catch owner time that delays a job's reap. `StorageWait` counts `asleep && in_flight` until the completion callback runs on the owner thread. The driver's drive (`original_drive`, which ends at the reap on that same thread) grows by the same stall, so the cap rises with the figure. A handler that blocks the owner thread while the loop sleeps on a job is therefore published as storage, the cap passes, and the start's or stop's own time hides it. In the probe, 1.5 s of owner block passed a 200 ms stop bound, with the figure 1.5 s above the hook's syncs. The journal's claim (Rulings, round 1) that the drive "cannot hide owner time" holds only for blocks inside the main loop's own turn, not for other owner-thread handlers during its sleep. The start's ready loop sleeps on journal jobs as well (12 sleeps in hold mode), so starts share the exposure. | 261201-123548-77b555 (drive_block, 2000 ms) | Options for the lead: (1) In hooked passes, check the figure from above against the hook's union of syncs plus 50 ms, as round 1 proposed, and keep the cap for the io_uring pass. Measured figure-minus-syncs was 5-25 ms in these runs. (2) Have the completion library stamp each completion where it lands (worker or CQE), and end the counted wait at that stamp: its own quest. (3) Accept the gap by ruling, and correct the journal's claim and the doc's "owner's work while a job runs is its own time". Fails-without for (1) or (2): `PROBE_BLOCK_MS=2000 probe.sh drive_block:5` must fail. |
| R2 | no | gap | The ready-loop change has no forcing test, and none is practical. Reverting it only adds sleeps on uncounted history jobs after ready (max 28.9 ms; start own time 62 ms against 14 ms). It cannot hide owner time, and the 1 s bound bounds it. Forcing it would need a write seam on history jobs, or a start bound under about 60 ms, which would flake under load. | 0916cd ready_old | None needed. Record the measurement in the journal. |
| R3 | no | gap | The test says "each later start delays history's first syncs", but no start issues a history sync before the constructor returns: 0 delayed in all 144 starts on macOS. The F3 check is vacuous there, and the test never asserts that it fired. | 0916cd round lines | Assert `history_lagged > 0` where it is expected, or drop the claim from the comment. |
| R4 | no | nit | The Linux default-backend pass never checks that it ran on io_uring (`io_native_submitted > 0`). If the ring is unavailable, it silently runs fallback with no hook. | test `main()`; CI prints no passing output | Assert native submissions in that pass when `io_native_available` is true. |
| R5 | no | gap | A2's 100-run soak 261201-103951-79b5a7 hit its 10-minute exclusive deadline after 64 passes and 0 failures (exit 124, invalid). A2's 100 of 100 is not yet shown at b385ef57. | 79b5a7 log | Split the soak, for example 4 jobs of 25 runs. |

## Not run

- No Linux probe: race, hold and drive_block ran on macOS (fallback-equivalent queue) only.
- The replay loop's sleep branch was never reached in any mode, so the race probe never exercised
  it there.
- No TSan or ASan locally; CI covers them.
- I ran as a subagent, not a session of my own, so no `claude -n` title applies.

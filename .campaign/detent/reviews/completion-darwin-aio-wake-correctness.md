# completion-darwin-aio-wake review: correctness

Commit: completion:35250da (quest/detent/completion-darwin-aio-wake, 35250da92d4e; re-review of
the fix range completion:56b18aa..35250da, and of the whole wake mechanism)
Verdict: CHANGES
Date: 2026-12-07

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

The driver and queue code are right, and F1 is closed: section 10's numbers match the eight
exclusive jobs. One thing blocks. The N1 fix's 100 ms bound in driver_watchdog_test times the
whole write, and on this shared host the `pwrite` call alone sometimes takes over 100 ms. The
test failed 1 run in 300 under load, and the trace shows the watchdog was not at fault.

## Evidence I relied on

- 261206-220431-ef6576 (suite, light, 35250da): 28/28, including completion_queue_wake, stress
  and driver_watchdog.
- CI run 47760986756 at 35250da: success on every job.
- 261206-220418-c2c0d1 (A1 fails-without, at the mutant with main's bsd_completion.h): exits 1
  with `the finished primitive wakes the descriptor within 2000 ms (waited 2000.26 ms)`. That is
  the right reason.
- 261206-220423-99b317 (N1 fails-without, at mutant completion:3d0e90c, where the deadline is
  250 ms): exits 1 with `a lost wake costs about the watchdog's period, not a stall`. That is the
  right reason.
- The code under include/ is identical at 56b18aa and 35250da: 35250da changes only docs and
  test/driver_watchdog_test.cc. The round-1 probes at 56b18aa therefore still hold: race 20000
  strict (261202-045804-f1afaf, 0 late wakes) and lost 500 strict (261202-045807-c2959a).
- The two round-1 probes that failed, 261202-043742-81c832 and 261202-043803-625e97, are
  root-caused. I read both logs whole. Both failed while building, before running: the
  reviewer's own `wake_probe.cc:162` passed a `std::unique_ptr<File>&` to
  `Stamped(std::shared_ptr<File>, bool)`, which has no matching constructor. That is a defect in
  the probe, not in completion. The fixed probe passed at the same commit (c2959a and
  261202-045811-332f83), and again at 35250da (below).

## What I checked myself

The scripts are in `.scratch/detent/review-completion-darwin-aio-wake-correctness/`:

- `wake_probe.cc` and `build.sh`: the race, lost and order modes. Round 2 adds a separate summary
  of the watchdog-reaped writes and resume-after-I/O checks in the order mode.
- `watchdog_trace.cc` and `build_trace.sh`: the watchdog test's run, with each write's stages
  timed.
- `watchdog_loop.sh`: runs the suite's own test N times.
- `a2_table.py`: recomputes section 10 from the jobs' logs.

All probes ran at 35250da on fresh checkouts.

- **Ordering (risk 2): 261206-221648-ecbb02, light, order 300. Passed.**
  - In every round, A's write ran before B's sync, and B read A's bytes.
  - No step resumed before its file call ended: A's write, B's sync and B's read.
  - B's sync never started before A resumed.
  - B's read never started before B's sync resumed.
- **Lost or coalesced wakes (risk 1): 261206-221658-18b863, light, race 20000, at load 32 on 16
  CPUs.** No wake took over 900 us. The wake stage measured p50 13.8 us, p99 47.1 us, p99.9 192 us
  and max 850 us.
- **Delivered watchdog under load (risks 1 and 3): 261206-221653-4fb6e8, light, lost 2000, at
  load 31 to 32.** 1614 writes were reaped by the watchdog. From the file call's end to the reap,
  those writes measured min 0.92 ms, p50 1.95 ms, p99 3.04 ms and max 7.81 ms. 43 of them took
  over 2.5 ms.
- **The suite test under load: 261206-221702-3ee38b, light, driver_watchdog_test run 300 times.
  It failed: 1 of 300 runs.**
  - Run 272 failed the 100 ms check. The test exits before printing that run's slowest write.
  - In the 299 runs that passed, the slowest write per run measured p50 2.52 ms, p99 37.4 ms and
    max 47.3 ms. 31 of those runs had a write over 20 ms.
  - One run did 20 polls for 20 writes, so in that run the watchdog never fired, and the test
    still passed.
- **Root cause: 261206-235649-afec66, light, `watchdog_trace` 1000 runs (20000 writes), at load
  11 to 19.** 3768 writes took over 20 ms and 9 took over 100 ms; the worst took 1352 ms. In
  every one of them the time was spent in the file call itself, a 256-byte `pwrite`: it averaged
  32 ms, and the worst took 1350 ms. The driver was not the cause:
  - The worker started the call within 0.03 ms of the submit.
  - The watchdog kept polling: the widest gap between polls was 12.45 ms, and usually about
    2.5 ms. The 1352 ms write was polled 677 times.
  - Every write was reaped within 3.94 ms of its file call's end.

  This rules out a stall in the code. The bound is wrong: it measures the shared disk's write
  latency, not the watchdog. That is B1. I cancelled the strict twin, 261206-235654-ed29d0,
  because the light run settled the question.
- **A2 numbers (risk 4): `a2_table.py` over the full logs of the eight jobs that section 10
  cites.**
  - Every table cell matches: the medians, the ranges, the paired gaps (23.4 us, 9.9-35.8, 24 of
    24, and p99 49 us), the stage medians, the 15.4 us floor gap and the 1.6 us PosixIO-vs-worker
    gap.
  - The CHANGELOG's p99 change, 1.54 ms to 152 us, also matches.
  - One prose number is off; see N9.
- **Reading of the whole mechanism (risk 1).**
  - The worker publishes the result, then sets `ready_` with a release store, then triggers
    `EVFILT_USER` (bsd_completion.h:222-229).
  - `poll()` drains the kqueue and only then loads `ready_` with acquire (:163-187).
  - The driver's coroutine does not suspend between `submit`, `poll` and registering the
    `async_wait` (asio_completion.h:283-317). Asio's reactor runs on the same thread, so it
    cannot consume the outer kqueue event while no wait is queued.
  - Each primitive gets one trigger, `EV_CLEAR` coalescing is harmless, and a stale trigger can
    only cause a spurious wake.
  - When the deadline fires, `await_asio` returns `operation_aborted` and does not throw (task
    docs/mechanisms/await-asio.md, "Cancellation"). The loop then polls again.
  - Shutdown with a primitive in flight still calls `std::terminate` in `~BsdCompletionQueue`,
    as on main. That is the drain contract, unchanged by this quest.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| B1 | yes | defect | driver_watchdog_test's `slowest < 100` ms check times each whole write, start to resume. On the shared host the `pwrite` inside it sometimes takes over 100 ms, so the test is flaky under load. It failed 1 of 300 runs, and the driver reaped every write within 3.94 ms of its file call's end. The suite and CI run this test under `ctest -j4`, so the flake will hit the suite and CI. The test also checks only `polls >= writes`, which every passing run satisfies. One run of 299 never fired the watchdog and still passed. | 261206-221702-3ee38b (run 272); 261206-235649-afec66 (trace); test/driver_watchdog_test.cc:155-159 | Time from the end of the file call to the reap: a File wrapper stamps the end of `write_at`, and `complete()` stamps the reap, as `watchdog_trace.cc` does. Keep the 100 ms bound on that interval. Make the watchdog path certain: hold `write_at` until the driver has polled once for that write, and check `polls >= 2 * writes`. Print the slowest interval before checking it. Fails-without: the 3d0e90c-style 250 ms deadline mutant must fail the new test. Rerun `watchdog_loop.sh BUILD 300` at light with 0 failures. |
| F1 | no (fixed) | gap | A2 evidence. Section 10 now carries the exclusive before and after rows, and they match the eight jobs. | `a2_table.py` over aaf8a5, 1b1cec, 7989a1, a1db12, c450ab, 7ad8a9, 81166d, c1f664 | Done. |
| F2 | no (fixed) | defect | The macOS CI build failure (`SIGEV_KEVENT`). | CI 47760986756 green | Done. |
| N1 | no (fixed, see B1) | gap | The watchdog test's bound is now 100 ms, and the 250 ms mutant fails it (99b317). The bound measures the wrong interval. | 99b317 | Superseded by B1. |
| N2 | no | nit | The docs give "1.8-2.5 ms", which is the p50 to max of all 500 writes in a quiet strict run. The writes the watchdog itself reaped measured 0.92-3.04 ms (min to p99) at load 32, with a max of 7.8 ms. | 4fb6e8; c2959a; completion-wake.md:9-11; PLATFORM_FINDINGS section 10 | Optional: "about 1-2.5 ms on a quiet host (one tick plus the loop's wake), longer under load". |
| N3, N7 | no (fixed) | nit | The CHANGELOG now names the driver wait change on every platform. README, ARCHITECTURE and AGENTS no longer say macOS is polled. | 35250da diff | Done. |
| N4 | no | gap | The `notification_failed_` fallback is still untested. | asio_completion.h:310-313 | Optional. |
| N5 | no | gap | The stress test does not cover Close or teardown with a primitive in flight. | test/completion_stress_test.cc | Optional. |
| N6 | no | nit | `needs_native_polling()` is dead API. | bsd_completion.h:81 | Follow-up quest. |
| N8 | no | gap | A2's bar is not met. After the change, the driver's p50 is still 23.4 us above inline on the loop: higher in 24 of 24 paired trials, about 2.5% of Xapiand's 0.93 ms write. The docs state this honestly, and per the quest file the lead takes it to the owner. | PLATFORM_FINDINGS section 10 | The owner decides. |
| N9 | no | nit | Section 10 says three "before" runs had p50 1306-1386 us. Run 1b1cec's trials reach down to 1196.7 us, so the range is 1197-1386 us. | `a2_table.py`; 261202-110245-1b1cec | Correct the number. |

## Not run

- Linux and FreeBSD were not probed: the owner's ruling. They are covered by CI 47760986756.
- TSan at 35250da: A3's job 261206-220426-17789c was still queued when I finished, so I did not
  read its result. The code under include/ is the same as at 16bbe29, where TSan job 525fa4
  passed.
- macOS arm64 is covered by CI only. My probes are Release builds on x86_64 macOS 15.8.
- No exclusive re-measurement: the strict trace job was cancelled once the light trace settled
  B1.
- The session title was not checked: this reviewer ran as a subagent of the lead's session.

# completion-darwin-aio-wake review: correctness

Commit: completion:56b18aa655e6 (quest/detent/completion-darwin-aio-wake; the code under review is
16bbe29's, plus 56b18aa's `#ifdef SIGEV_KEVENT` guard in bench/aio_notify_probe.cc)
Verdict: CHANGES
Date: 2026-12-02

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

The code is right: no lost or double completion found, ordering kept, the watchdog still reaps,
Linux and FreeBSD safe. The one blocking item is evidence: A2 has none, because both exclusive A2
jobs failed to build.

## Evidence I relied on

- 261202-042834-60075f (A1 fails-without, at bdc77ba): exits 1 with `failed: the finished primitive
  wakes the descriptor within 2000 ms (waited 2001.74 ms)`. That is the right reason: a native
  `SIGEV_NONE` write never makes the kqueue readable. It is not a crash or a build error.
- 261202-042850-525fa4 (TSan, 16bbe29): completion_stress 200 rounds, 2940 primitives each
  completed once, 812 runs finished and 388 cancelled. driver_watchdog: 20 writes with every wake
  lost, slowest 2.80 ms. queue_wake and asio_seam pass. The `turn_running_` assertion text in the
  log is asio_seam's forked child, which must abort.
- 261202-042906-7a3df0 (suite, 16bbe29): 28/28, including queue_wake, stress and driver_watchdog.
  56b18aa changes only a bench file, which this configuration does not build.
- CI 46882919416 at 56b18aa: every job is green. The Linux (tsan, asan-ubsan, clang, arm64-gcc) and
  FreeBSD jobs ran queue_wake, stress and driver_watchdog and passed. CI 46881587122 at 16bbe29
  failed to build on macOS (F2).

## What I checked myself

The scripts are in `.scratch/detent/review-completion-darwin-aio-wake-correctness/`.
`wake_probe.cc` has three modes, and `build.sh BUILD_DIR` builds it in a job checkout.

- 261202-045804-f1afaf (strict, 56b18aa), `race 20000`. A real queue runs back-to-back 64-byte
  writes, and the file call spins a random 0-40 us. That sweeps the worker's `EVFILT_USER` trigger
  across the driver's submit, then `poll()`, then `async_wait` window: a trigger before the
  registration, or EV_CLEAR coalescing.
  - Wake stage (the file call's end to `complete()`): p50 7.3 us, p99 16.1 us, p99.9 30.7 us,
    max 87.9 us.
  - Zero of 20000 wakes took over 900 us, so no wake was lost to the deadline.
- 261202-045811-332f83 (light, 56b18aa), `order 300`. Two operations on one file are spawned in the
  same turn: A writes, and B syncs and then reads. In every round the worker ran A's write before
  B's sync, and B read A's bytes. The queue has one slot, so a primitive is not submitted until
  the previous one is reaped.
- 261202-045807-c2959a and 261202-045809-fea55a (strict), `lost 500` at 56b18aa (deadline) and at
  bdc77ba (steady_timer group). They measure the watchdog's period, as delivered, when every wake
  is lost. Results: see "Watchdog period" below.
- Reading of `bsd_completion.h`, `linux_completion.h`, `asio_completion.h` and task's `deadline`
  and `await_asio` contracts (task:477a7d3, docs/mechanisms/deadlines.md and await-asio.md).

### Answers to the lead's questions

1. Lost or double completion: none found.
   - The worker publishes the result, then `ready_` (release), then triggers.
   - `poll()` drains the kqueue and then reads `ready_` (acquire).
   - The wait is registered right after a `poll()` that found nothing, with no yield on the
     one-thread loop. A trigger after the drain is therefore either seen by the queued wait or
     left as a stale event, which only causes a spurious wake (race probe: 0 of 20000 late).
   - Once read, the single slot moves `pending_` and `result_` out, so a completion cannot be
     delivered twice.
   - The caller's token is read only at admission, and an issued primitive always completes.
     A "cancel racing the finish" therefore exists only as the watchdog's cancel racing the wake.
     await_asio then returns the real result, and the loop polls again either way.
   - The stress test covers cancels: 388 cancelled under TSan. It does not cover close (N5).
2. The deadline still reaps a lost wake. TSan's driver_watchdog shows 2.80 ms slowest, and the lost
   probes give the period as delivered. A stuck primitive (one that never finishes) was never
   surfaced, before or after: the driver polls it forever. The watchdog guards against a lost
   wake, not against a stuck primitive.
3. There is one worker per queue, already created on main for syncs, so no thread was added. There
   is one slot per queue, so a write and then an fsync on the same file stay ordered (order probe).
   Darwin's AIO already ran each request on a kernel thread, so no parallelism was lost.
4. FreeBSD's `submit` is identical after the `#ifdef` reshuffle: native for
   Write/Read/Sync/SyncData on a PosixFile, with `SIGEV_KEVENT`. Linux's queue is untouched. The
   driver's wait (26d754e) changed on every platform; see A6R.
5. Not answerable: no A2 job ran (F1). The only numbers are the journal's light-hold screens. The
   claimed residual p50 gap (about 25-35 us, two thread wakes) is plausible against the race
   probe's 7 us wake stage plus the worker's wake, but it is unmeasured at exclusive.
6. Yes. See 60075f above.

### Watchdog period

261202-045807-c2959a (strict, 56b18aa), with every wake lost:

| Write | Time from the file call's end to the reap |
|---|---|
| p50 | 1.83 ms |
| p99 | 2.43 ms |
| max | 2.47 ms |

295 of the 500 writes took over 900 us. In the rest, the poll that follows the submission
already found the result. The watchdog works, but it reaps at about 1.8-2.5 ms, not at 1 ms
"plus at most one tick". This is task's documented deadline slack (one tick plus the loop's wake
latency).

The baseline at bdc77ba, 261202-045809-fea55a (a 1 ms `steady_timer`), was still waiting for a
strict slot at host load 73 when I wrote this. Its result, when it lands, gives the before
number. Lost wakes did not occur in 20000 racing writes, so this is a latency bound on a rare
path, not a correctness issue. N2 records the doc claim it contradicts.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | gap | A2 has no evidence. Both exclusive A2 jobs failed before measuring: `ninja: error: unknown target 'completion_write_latency_probe'`. The quest slot's `build-job` kept `COMPLETION_ASIO:BOOL=OFF` and `COMPLETION_TASK:BOOL=OFF` in its CMakeCache from the fails-without job 60075f, which configured the same directory with them OFF. As a result, question 5 is unanswered, and PLATFORM_FINDINGS section 10 still carries the light-hold screen. | 261202-042757-550569 and 261202-042822-2a1ba5 logs; `jobs/slots/detent-completion-darwin-aio-wake/build-job/CMakeCache.txt` | Resubmit both with `-DCOMPLETION_ASIO=ON -DCOMPLETION_TASK=ON` passed explicitly, or with their own build directory. Then replace the section 10 table with the exclusive rows, and state whether the driver-vs-inline-loop p50 gap is inside the trials' min-max spread. |
| F2 | no (fixed) | defect | At 16bbe29, macOS CI failed to compile bench/aio_notify_probe.cc: `SIGEV_KEVENT` is undeclared in CI's SDK. 56b18aa guards it, and CI 46882919416 is green on every platform. | CI 46881587122, 46882919416 | Done. |
| A6R | no | (reading check) | 26d754e is safe on io_uring and FreeBSD AIO. Details follow the table. | reading; CI 46882919416 | None needed. A test of the `notification_failed_` path would close N4. |
| N1 | no | gap | driver_watchdog_test checks `slowest < 1000` ms. That is about 300x the period, so a watchdog firing at 500 ms would pass. | test/driver_watchdog_test.cc:157 | Bound it near the contract, for example `< 50` ms (TSan measured 2.8 ms). |
| N2 | no | nit | docs/mechanisms/completion-wake.md says the deadline "fires one wheel tick (1 ms) late at most". As measured, a lost wake is reaped at p50 1.83 ms and max 2.47 ms after the file call ends, which is more than one tick late. task's deadline contract allows this: one tick plus the loop's wake latency. | 261202-045807-c2959a; completion-wake.md:9; task docs/mechanisms/deadlines.md "The contract" | State the measured 1.8-2.5 ms. Alternatively, arm the deadline at 0.5 ms if a 1 ms watchdog is wanted. |
| N3 | no | nit | The CHANGELOG says "FreeBSD (AIO with SIGEV_KEVENT) and Linux are unchanged". However, 26d754e changes the driver's wait on every platform: a deadline replaces the parallel_group and timer, saving about 20 us per wake, and the watchdog may now fire up to a tick late. Xapiand consumes the driver. | CHANGELOG.md 2026-12-02 | Add one line for the driver wait change on all platforms. |
| N4 | no | gap | The `notification_failed_` fallback (`task::sleep_for` polling) has no test, before or after this quest. | asio_completion.h:310-319 | Optional: a queue whose descriptor's wait errors, then check that writes still complete. |
| N5 | no | gap | The stress test covers writes, reads, syncs and admission cancels, but not the Close primitive or a teardown with a primitive in flight. A3 does not ask for these. | test/completion_stress_test.cc | Optional. |
| N6 | no | nit | `needs_native_polling()` is now false on every queue and has no callers. It is dead API, left for a follow-up because linux_completion.h is outside the file set. | bsd_completion.h:81, linux_completion.h:93 | Follow-up quest. |
| N7 | no | nit | README.md:12-13, ARCHITECTURE.md:3 and AGENTS.md:18 still describe macOS as polled AIO. They are in the file set now. | journal "Blocked on" 2 | Fix at landing. |

### A6R: why 26d754e is safe on io_uring and FreeBSD AIO

- **The wake path is unchanged.**
  - Linux: the CQE wakes through the eventfd registered with `IORING_REGISTER_EVENTFD`, and the
    worker writes to the same eventfd.
  - FreeBSD: AIO notifies through `SIGEV_KEVENT` on the queue's kqueue, and the worker triggers
    `EVFILT_USER`.
  - `poll()` drains the descriptor before every wait, so the race analysis in question 1 holds
    for both.
- **The deadline's cancel** reaches the `async_wait` through await_asio's cancellation slot, on the
  loop thread. A cancel that loses to the wake returns the real result, and the loop polls again
  either way.
- **Linux's `kick()` retry is the one place the period matters.** When `io_uring_enter` returns
  EAGAIN or EBUSY, the entry is retried on the next `poll()`, so the resubmission now waits about
  1.8-2.5 ms (measured on macOS, c2959a) instead of about 1 ms. That costs latency under ring pressure only; it is not a correctness issue.
- **`notification_failed_` is sticky.** Once set, the driver polls every 1 ms through
  `task::sleep_for`, as the old steady_timer branch did, minus the old throw on a timer error. It
  is safe.
- **CI exercises the new wait.** Linux (TSan, ASan+UBSan, clang, arm64-gcc) and FreeBSD ran stress
  and driver_watchdog green at 56b18aa.

## Not run

- No A2 measurement of my own; F1 asks for the contributor's jobs to be rerun.
- No Linux or FreeBSD timing (owner's ruling: A6 dropped).
- macOS arm64 is covered by CI only, not probed locally.
- TSan was not rerun at 56b18aa: 525fa4 at 16bbe29 covers identical code.
- My probes are Release builds on x86_64 macOS 15.8.
- The session title was not checked: this reviewer ran as a subagent of the lead's session, not a
  session of its own.

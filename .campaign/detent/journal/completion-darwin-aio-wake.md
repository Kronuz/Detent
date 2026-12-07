# completion-darwin-aio-wake: journal

State: blocked on owner: D184(2), the handoff gap (A2: driver p50 53-59 us vs inline-loop 33-35 us at completion:718aa37); spin task waits on the same call
Quest: .campaign/detent/quests/completion-darwin-aio-wake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 3 (review r2: B1) at completion:753a829. driver_watchdog_test: a HeldFile holds each
write_at until the driver's first poll after submit (poll counted after queue_.poll returns, so
that poll is empty); checks polls >= 2*writes (local: 40 of 40); times the file call's end to
complete(), not the whole write; prints both slowest values and the polls before checking.
Bound 200 ms, not 100: one of 20 local runs on this loaded host reaped 94.7 ms after the file call
(not the pwrite: the loop's wake); the 250 ms mutant reaps >= 250 ms and still fails. N9 fixed
(section 10: 1197-1386 us); completion-wake.md describes the new test. N2 and N8 left as noted
(N2 optional doc wording; N8 the owner's call, in Blocked on). Mutant: branch
mutant/darwin-aio-wake-b1 (244aba0 = 753a829 + deadline 250 ms).

Round 2 (review fold-in) at completion:35250da; round 1 code at completion:56b18aa (harness
bdc77ba, macOS on the worker 342e103, descriptor wait + deadline 26d754e, docs 16bbe29, bench
guard 56b18aa). Completion main (9ca83cc) is already in the branch: merge-base = main, nothing to
merge. Local at 35250da (quiet light): queue_wake, asio_seam, stress, driver_watchdog pass.

Review fold-in (reviews/completion-darwin-aio-wake-correctness.md, verdict CHANGES):
- F1 (blocking, A2 evidence): exclusive pairs exist (lead's list): before aaf8a5, 1b1cec, 7989a1,
  a1db12 at bdc77ba; after c450ab, 7ad8a9, 81166d, c1f664 at 56b18aa. PLATFORM_FINDINGS section 10
  now carries the pooled exclusive rows and states the gap is outside the trials' spread.
- F2: fixed in round 1 (56b18aa).
- N1: driver_watchdog_test bound 1000 -> 100 ms; fails-without at mutant
  completion:3d0e90c (branch mutant/darwin-aio-wake-n1, deadline 250 ms).
- N2: completion-wake.md and PLATFORM_FINDINGS state the 1 ms deadline reaps at 1.8-2.5 ms
  (c2959a). N3: CHANGELOG line for the driver wait on every platform. N7: README, ARCHITECTURE,
  AGENTS no longer say "polled" (the driver waits on the descriptor, bounded by the deadline).
- N4, N5: optional, not done (A3 does not ask for close or the notification-failed path).
- N6: needs_native_polling() removal needs linux_completion.h, outside the file set: follow-up.
- A6R: reading check, nothing to do.

Failed review probes, root-caused (logs read whole):
- 261202-043742-81c832 (watchdog period, lost wakes) and 261202-043803-625e97 (write then
  sync+read ordering) both failed in their build phase, before running: the reviewer's
  .scratch wake_probe.cc:162 passed a `std::unique_ptr<File>&` to `Stamped(std::shared_ptr<File>,
  bool)` ("no matching constructor"). A probe compile error, not a completion defect; no code
  finding, so no fails-without. The reviewer fixed the probe and reran both at the same commit
  56b18aa: 261202-045807-c2959a passed (lost 500: reap p50 1.83 / p99 2.43 / max 2.47 ms, the
  N2 numbers) and 261202-045811-332f83 passed (order 300: write before sync before read every
  round).

## Next

1. When the round's jobs finish: paste `campaign brief`'s Evidence table, accept the review
   (`campaign accept completion-darwin-aio-wake correctness --confirm ...`) is the lead's.

## Handoff breakdown (D184(2): driver p50 vs inline-loop, exclusive)

The light-hold screens that stood here are superseded by the exclusive pairs; see Result.

## Probe: what Darwin supports (macOS 15.8.1, 24H32, x86_64)

~/.scratch/detent/completion-darwin-aio-wake/aio_probe.c: aio_write with SIGEV_KEVENT -> EAGAIN;
SIGEV_THREAD -> EAGAIN; EVFILT_AIO EV_ADD -> ENOTSUP; SIGEV_NONE accepted, no kevent; SIGEV_SIGNAL
accepted and observable by EVFILT_SIGNAL, but only with a process-wide signal disposition
(rejected: a library may not take a signal from its host). So no kernel notification reaches a
kqueue from Darwin AIO; the only prompt wake is EVFILT_USER from a thread that finished the IO.

## Blocked on

Lead, one item (D184(2), owner's call): the driver stays a median 23.4 us above
InlineCompletion on the loop at p50 (24 of 24 paired trials, outside the spread; numbers in
Result). It is the handoff's two thread wakes (floor 15.4 us) plus ~2 us of driver machinery and
~6 us of noise between arms. Removing it means spinning the loop or the worker (a core for
latency). Recommendation: do not spin; at Xapiand's 0.93 ms write it is ~2.5% of p50.
(Round 1's item 2, the "polled" docs, is done: the files are in the set now.)

## Evidence

Round 3 (B1) jobs at completion:753a829 (mutant 244aba0):
- 261207-002325-1a5d51 A1 fails-without: the new watchdog test at the 250 ms deadline mutant.
- 261207-002342-3964f2 A1: watchdog_loop.sh x300 at light (0 failures required).
- 261207-002345-b24ffe A3: TSan stress 200, watchdog, queue_wake, asio_seam.
- 261207-002348-454095 A5: suite. Superseded and cancelled: 261206-220426-17789c.

Round 2 jobs (at completion:35250da or its mutants):
- 261206-220418-c2c0d1 A1 fails-without: queue_wake at mutant/darwin-aio-wake-a1 (bb82330).
  Passed (exit 1 for the right reason: "the finished primitive wakes the descriptor within
  2000 ms (waited 2000.26 ms)").
- 261206-220423-99b317 N1 fails-without (for A3): driver_watchdog at mutant/darwin-aio-wake-n1
  (3d0e90c, deadline 250 ms). Passed (exit 1: "a lost wake costs about the watchdog's period,
  not a stall").
- 261206-220426-17789c A3: TSan stress 200 rounds, driver_watchdog, queue_wake, asio_seam.
- 261206-220431-ef6576 suite (A1, A5): 28/28 at 35250da, queue_wake, stress, driver_watchdog
  included. CI run 47760986756 at 35250da (pushed): queued.
- Pending: 261206-220426-17789c (TSan, queued behind the reviewer's r2 probes in the slot).

| Criterion | Evidence |
|---|---|
| A1 | 261206-220418-c2c0d1 (fails-without at the mutant); suite 261206-220431-ef6576 |
| A2 | at completion:718aa37 (exclusive): 261207-043605-67bbb9 (4 arms + handoff; median p50/p99 us: inline-loop 32.8/59.4, driver 58.6/109.5, worker 59.0/96.1, handoff 55.9/127.5) and 261207-043605-33483c (inline-loop 35.3/114.6, driver 53.0/130.3); the driver path runs the fallback queue on this Intel host (native 0, fallback 550 per arm). Spin rows 261206-224332-470f32, 261206-224338-4276cb, exclusive confirm 261207-031217-c158c5. Earlier rounds: 261202-063629-aaf8a5, 261202-063617-c450ab. docs/PLATFORM_FINDINGS.md section 10; the handoff gap is the owner's (D184(2)) |
| A3 | 261206-220426-17789c (TSan); N1 261206-220423-99b317 |
| A4 | [artifact] docs/PLATFORM_FINDINGS.md section 10; docs/mechanisms/completion-wake.md; CHANGELOG.md 2026-12-02 |
| A5 | suite 261206-220431-ef6576; CI on the pushed branch |

## Result

macOS completions wake the loop as the primitive finishes: BsdCompletionQueue runs every macOS
primitive on its worker (EVFILT_USER), and AsioCompletionDriver waits on the descriptor alone
under a 1 ms task::deadline on every platform. Docs: completion docs/PLATFORM_FINDINGS.md
section 10, docs/mechanisms/completion-wake.md, CHANGELOG.md 2026-12-02.

Pooled A2, exclusive, macOS 15.8 x86_64, 4 KiB appends, 500 us gap, four runs a side x 6 trials
x 500 writes (24 trials per arm), median of the trials' p50 / p99 (range), us. Before at
completion:bdc77ba: 261202-063629-aaf8a5, 110245-1b1cec, 110249-7989a1, 110253-a1db12. After at
completion:56b18aa: 261202-063617-c450ab, 110247-7ad8a9, 110251-81166d, 110255-c1f664.
Script: ~/.scratch/detent/completion-darwin-aio-wake/pool.py.

| arm | p50 before | p50 after | p99 before | p99 after |
|---|---|---|---|---|
| inline-blocking | 41.7 (25.2-56.4) | 41.8 (25.8-59.6) | 111 (50-1471) | 118 (54-126) |
| inline-loop | 35.8 (26.9-52.9) | 38.0 (27.0-51.6) | 101 (47-135) | 94 (49-1187) |
| driver (PosixIO) | 1344 (39-1386) | 64.4 (47.1-76.5) | 1540 (1281-1578) | 152 (77-175) |
| worker (wrapped file) | 79.2 (66.4-104.4) | 56.4 (47.8-80.5) | 180 (113-199) | 123 (78-182) |
| handoff floor | - | 52.7 (41.1-74.8) | - | 120 (65-10286) |

Before, the driver's p50 is bimodal: aaf8a5 reaped most writes at the poll after submit (p50
39-88), the other three runs at the 1 ms timer (1306-1386); p99 1.28-1.58 ms in all.

Handoff gap (D184(2)), paired per trial (same trial, interleaved arms), after:
- driver - inline-loop: p50 +23.4 (9.9 to 35.8; q25 20.9, q75 31.8), 24/24 trials above;
  p99 +49.2 median.
- handoff floor - inline-loop: p50 +15.4 (0.3 to 32.0).
- worker - handoff floor: p50 +6.6 (-17.4 to 29.3), 17/24 above.
- driver - worker (same path, file wrapper only): p50 +1.6 (-11.0 to 21.9), 15/24: noise.

Per stage, after (median of the four runs' stage medians, us; to-io = submitted() to the file
call, io = the call, wake = call end to complete() on the loop):

| arm | admit | to-io | io | wake | resume |
|---|---|---|---|---|---|
| inline-loop | 0.3 | 0.2 | 39.3 | 0.3 | 0.8 |
| worker | 0.8 | 8.6 | 37.0 | 13.9 | 0.6 |
| handoff floor | 0.0 | 8.1 | 33.2 | 12.3 | 0.0 |
| worker, before (timer group) | 1.3 | 9.6 | 41.1 | 33.5 | 0.6 |

Where the 23.4 us goes: the worker's wake from its semaphore (to-io, ~8 us) and the loop's wake
from kevent (wake, ~12 us) are the floor; the driver adds ~0.5 us to-io and ~1.6 us wake over
it; the rest is between-arm noise (io stage spread 33-39 us). The descriptor wait cut the
worker path's wake stage 33.5 -> 13.9 us (~20 us, every platform's driver). A2's "within
noise of inline-loop" is not met at p50 or p99; the lead takes it to the owner (D184(2)).
Watchdog with every wake lost: reap 1.83 / 2.43 / 2.47 ms (p50/p99/max), c2959a.

## Rulings I made

1. Darwin uses the worker for every primitive rather than SIGEV_SIGNAL: the only AIO
   notification Darwin delivers to a kqueue needs a process-wide signal disposition.
2. The driver's wait changed on every platform (asio_completion.h is shared): one descriptor
   async_wait under a task::deadline in place of parallel_group + steady_timer. Semantics kept:
   1 ms watchdog (now up to one wheel tick late), a failed descriptor wait falls back to 1 ms
   polling (task::sleep_for instead of the steady_timer). Linux/FreeBSD gain the same ~20 us.
3. needs_native_polling() stays on BsdCompletionQueue, returning false everywhere (no callers in
   ~/code/Kronuz; linux_completion.h is outside my file set, so removing it from both is a
   follow-up).
4. A1 is queue-level (poll(2) on the descriptor, no timer at all); the driver's watchdog path has
   its own test (driver_watchdog_test, every wake lost).
5. PosixIO in the new tests and probe uses FlushMode::plain: the latency probe syncs nothing; the
   stress test's syncs need not flush the drive cache.
6. The failed review probes 81c832 and 625e97 are a probe compile error (see Doing), not a code
   finding: their evidence is the same-commit reruns c2959a and 332f83; no fails-without applies.
7. N1's bound is 100 ms, not the reviewer's 50: 35x TSan's 2.8 ms leaves room for loaded CI
   runners and sanitizers, and still fails a watchdog firing at 250 ms (mutant n1).
8. A1's fails-without moves to a mutant of the head (mutant/darwin-aio-wake-a1: main's
   bsd_completion.h on the head's tree), since the round's commits changed files the old job
   (60075f at bdc77ba) depends on. Each job builds in its own directory with its flags explicit
   (F1's cause was a shared build-job cache).

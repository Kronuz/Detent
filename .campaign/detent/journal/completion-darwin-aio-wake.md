# completion-darwin-aio-wake: journal

State: waiting on jobs 261202-042757-550569 261202-042822-2a1ba5 261202-042834-60075f 261202-042850-525fa4 261202-042906-7a3df0
Quest: .campaign/detent/quests/completion-darwin-aio-wake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 code done at completion:16bbe29 (branch quest/detent/completion-darwin-aio-wake):
- completion:bdc77ba harness: test/queue_wake_test.cc (A1), test/completion_stress_test.cc (A3),
  bench/write_latency_probe.cc (A2), bench/aio_notify_probe.cc.
- completion:342e103 macOS runs every primitive on the queue's worker (EVFILT_USER wake).
- completion:26d754e the driver waits on the descriptor alone, bounded by a 1 ms task::deadline;
  test/driver_watchdog_test.cc (every wake lost, the deadline still reaps).
- completion:16bbe29 docs/PLATFORM_FINDINGS.md section 10.
Local: 34/34 CTest at 26d754e (quiet light).

## Next

1. When A2 jobs finish: replace the screen table in PLATFORM_FINDINGS section 10 with the
   exclusive before/after rows, rerun verify.

## Handoff breakdown (lead's msg on A2: driver p50 vs inline-loop)

bench/write_latency_probe.cc stamps each write: admit (start to submitted()), to-io (submitted() to
the file call on the worker), io, wake (file call end to complete() on the loop), resume. Screens
at quiet light on a loaded host (not evidence; exclusive jobs follow), 4 KiB appends, 500 us gap,
3 trials x 300, medians in us:

| arm | p50 | to-io | io | wake |
|---|---|---|---|---|
| inline-loop | 46-52 | 0.4 | 44-49 | 0.3 |
| worker, driver as on main (parallel_group + steady_timer) | 99-114 | 12-13 | 45-49 | 39-50 |
| worker, descriptor-only wait (H1, no watchdog) | 84-88 | 12-14 | 49-50 | 19.5-20.3 |
| worker, descriptor wait + task::deadline (H2, adopted) | 86-86 | 13-14 | 47-49 | 20.3-21.0 |
| handoff floor (semaphore to a thread, EVFILT_USER back, no asio) | 71 | 10-11 | 44 | 15 |

Where the gap to inline goes: the worker's wake from its semaphore (~11-13 us) and the loop's wake
from kevent (~15 us floor) are two thread wakes, inherent in handing IO to another thread; the
driver's own wait added ~20-30 us more (the operation group waits for the cancelled timer's
handler to run before resuming), which H2 removes. Remaining driver overhead over the floor:
~5 us. Inline pays none of these, so the driver stays ~25-35 us above inline-loop at p50; at
Xapiand's scale (0.93 ms p50) that is ~3%. Removing the two wakes would need the loop or the
worker to spin (loop CPU for latency); not done, for the lead to take to the owner.

## Probe: what Darwin supports (macOS 15.8.1, 24H32, x86_64)

~/.scratch/detent/completion-darwin-aio-wake/aio_probe.c: aio_write with SIGEV_KEVENT -> EAGAIN;
SIGEV_THREAD -> EAGAIN; EVFILT_AIO EV_ADD -> ENOTSUP; SIGEV_NONE accepted, no kevent; SIGEV_SIGNAL
accepted and observable by EVFILT_SIGNAL, but only with a process-wide signal disposition
(rejected: a library may not take a signal from its host). So no kernel notification reaches a
kqueue from Darwin AIO; the only prompt wake is EVFILT_USER from a thread that finished the IO.

## Blocked on

Lead, two items:
1. The owner's call (lead's A2 note): the driver stays ~25-35 us above InlineCompletion on the
   loop at p50 (two thread wakes; see "Handoff breakdown"). Removing it means spinning the loop
   or the worker (CPU for latency). Recommendation: do not spin; at Xapiand's 0.93 ms p50 the
   residue is ~3%, and the exclusive A2 rows will say whether it is inside the trial spread.
2. Three docs outside my file set still say macOS AIO is "polled": README.md lines 12-13
   ("POSIX AIO on FreeBSD and macOS"), ARCHITECTURE.md line 3 ("macOS (polled)"), AGENTS.md
   line 18 ("macOS polled"). Widen the file set or fix them at landing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261202-042834-60075f (fails-without: queue_wake_test at completion:bdc77ba, before the fix); suite 261202-042906-7a3df0 at the head (completion_queue_wake passes) |
| A2 | 261202-042757-550569 (before, exclusive, completion:bdc77ba); 261202-042822-2a1ba5 (after, exclusive, completion:16bbe29); docs/PLATFORM_FINDINGS.md section 10 |
| A3 | 261202-042850-525fa4 (TSan: completion_stress 200 rounds, driver_watchdog, queue_wake, asio_seam) |
| A4 | [artifact] docs/PLATFORM_FINDINGS.md section 10; docs/mechanisms/completion-wake.md; CHANGELOG.md 2026-12-02 |
| A5 | suite 261202-042906-7a3df0; Linux and FreeBSD in CI on the pushed branch |

Lead's A2 note (sent directly, no msg id): answered under "Handoff breakdown" and "Blocked on" 1.

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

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

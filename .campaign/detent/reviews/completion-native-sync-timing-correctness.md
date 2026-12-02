# completion-native-sync-timing review: correctness

Commit: completion:c81a6014fd5c (code at completion:0100d8f6f864; the merge from main touches only CMakeLists.txt pins)
Verdict: APPROVE
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Scope: completion's side after D183, criteria A1, A3 and A4. Session: a subagent of the lead, not
a session of its own, so it carries no `detent · reviewer ...` title.

## Evidence I relied on

- 261201-162355-825da4 (A1, macOS, sync_* tests at 0100d8f): passed. Covers the caller's thread and
  the queue's fallback worker (the thread pool).
- 261201-162401-d47598 (fails-without, mutant completion:d6f119de, `timed` never tells the timer):
  the suite fails with "one start and one end per sync call on the calling thread". The call-path
  checks bite. It mutates only `SyncCalls::timed`, so it says nothing about the native paths (N2).
- 261201-162420-2f2527 and 261201-162644-e2a09d (A4, macOS suite): passed.
- CI 46778616539 at 0100d8f and 46781145214 / 46787915884 at c81a601: green on linux-x86_64 and
  arm64 (gcc, clang), linux-tsan, linux-asan-ubsan, freebsd-x86_64 and macOS. The ring and
  aio_fsync timing ran there; they were not skipped. The CI workflow (cpp-libraries cmake.yml) sets
  no `COMPLETION_TEST_NO_IO_URING`, and without io_uring the test exits 1. completion_sync_seam
  takes 0.28 s on Linux and 0.21 s on FreeBSD. That matches the 20 ms slow calls (9 call syncs, or
  7 on FreeBSD) plus 4 ring or 2 aio_fsync waits of 20 ms.

## What I checked myself

Code read: posix_sync.h (`SyncSeam`, `intern_sync_seam`, `SyncCalls::timed`, `barrier`,
`files_sync`, `files_sync_devices`), posix.h (`time_syncs`, `replace_sync_calls`, `reseam`,
`sync_files`, `batch_fds`, `sync_directory`, owner lock), posix_file.h, linux_completion.h
(`submit`, `prepare`, `kick`, `poll`, destructor), bsd_completion.h (`submit`, `poll`, destructor),
and test/sync_seam_test.cc. A grep of include/ finds no sync system call outside `SyncSeam`'s calls
except `aio_fsync` and `IORING_OP_FSYNC`. The writeback hint is the one untimed call, and it is
documented.

Probe 261201-173837-edac2d (passed, macOS, at c81a601). Scripts are in
`.scratch/detent/review-completion-native-sync-timing-correctness/`, and
`run_call_paths.sh <checkout> <out>` reruns it. It covers every blocking call path of a timed
`PosixIO` whose fsync and fcntl calls are replaced by recording ones: `sync_files`,
`sync_directory`, `sync_files_and_directory`, `order_files_and_directory`, and a file's `sync` and
`sync_data`, in full and plain mode. The barrier runs real, refused with ENOTSUP (falling back to
F_FULLFSYNC) and interrupted once with EINTR. A failing fsync returns EIO. Then four threads sync
on one IO while a fifth interns new seams through `time_syncs` and `replace_sync_calls` on other
IOs.

The probe ran plain and under TSan, and on every thread the events are exactly (start, enter,
leave, end)*: 400 threaded calls, F_FULLFSYNC, F_BARRIERFSYNC, the ENOTSUP fallback and each EINTR
retry each bounded by their own `call` pair. A failing call reports its end and keeps EIO. TSan
reported nothing.

Answers to the lead's questions:

1. **Blocking syncs report on the blocking thread.** Yes, for fsync, fdatasync, F_FULLFSYNC and the
   barrier, retries and fallback included; `timed` never nests. The Linux pieces are CI's
   timing_calls.

   **Native syncs report start in submit and end in the reaping poll.** On the ring
   (linux_completion.h:135-139), the start is told after every throwing check and before
   `store(sq_tail_)`. Without SQPOLL the kernel cannot see the entry before `io_uring_enter` in
   `kick`. The end is told once, at the `std::exchange` in `poll` (161-165), error or not. FreeBSD
   (bsd_completion.h:134-143, 187) tells the start before `aio_fsync`, the end at `aio_return`, and
   on a refusal a zero-length pair before any fallback runs its own `call` pair.

   **Missed and double ends.** No double end: each end is an `exchange` of the one `timer_`. Cases
   that could miss an end:
   1. A short ring or an exhausted identifier throws before the start.
   2. A `kick` that throws after publication leaves `timer_` held, and the reaping poll ends it.
   3. A teardown with a sync in flight terminates (`pending_`), as before this quest.
   4. The queue has no cancel.
   5. A poll that throws (ring `logic_error`, FreeBSD `aio_error < 0`) leaves the start unended in a
      wedged queue (N6).
2. **Thread safety.** Entries are written once under the mutex before their index is handed out,
   and readers read a different element, so this is race-free. The threaded TSan probe and CI TSan
   agree. `replace_sync_calls` keeps the timer, and `time_syncs` keeps the calls; the test checks
   both orders, and so does the probe. The caveats are N3 and N4.
3. **The `call`/`queued` flag.** It is necessary: a native submit and reap run on the owner's
   thread without blocking it, so thread identity alone would read a `queued` interval on the owner
   as owner blocking. With thread identity it is sufficient: calls never nest on a thread, and a
   queue holds one native sync, so a depth count per (thread, run) pairs every start with its end.
   A refused aio_fsync's `queued` pair is zero-length, so the fallback's `call` is not counted
   twice. The doc does not state that counting rule (N7).
4. **Values and the mutant.** The tests check values. On the call side, the slow replaced call
   records its own entry and exit, so a pair outside them fails; d6f119de proves those checks. On
   the native side, start inside `submit`, no end before the reaping poll, end inside it, and the
   thread and run are checked. The start's order against publication inside `submit` is not checked
   (N1), and no mutant covers the native paths (N2).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| N1 | no | gap | timing_native checks the ring's start only as `submitting <= start <= submitted`. The real claim, "told before the kernel can start it", is unpinned: a mutant that moves `timer(queued, true)` after `store(sq_tail_)` or `kick()` survives. | linux_completion.h:135-139; sync_seam_test.cc timing_native | In timing_native, set `hooks.enter` to record whether the start was told before `io_uring_enter`. Without SQPOLL this is the kernel's first chance. FreeBSD has no seam for aio_fsync and stays code-read. |
| N2 | no | gap | No fails-without covers the native paths. d6f119de mutates only `SyncCalls::timed`. | 261201-162401-d47598's diff | Optional: ring and aio mutants (no start, end at submit) in tools/mutants.py, run by its ubuntu workflow. |
| N3 | no | nit | `time_syncs` and `replace_sync_calls` write `PosixIO::sync_calls_.seam`, a plain byte (posix.h:291). The ring's `submit` reads it (`directory->sync_timer()`), and so do workers in `sync_directory` and `sync_files`. The comment says "before opening the files it should see", but the real precondition is before the IO is shared with any queue or thread. Not run; it is a precondition. | posix.h:153-176, 291 | Reword the `time_syncs` comment and sync-timing.md. |
| N4 | no | nit | The timer runs concurrently on several threads (owner, each queue's worker, any caller); the probe drove five at once. The doc says "on the reporting thread", not that it must be thread-safe. | sync-timing.md "A timer runs on the reporting thread" | Add "concurrently, from any thread". |
| N5 | no | nit | A batch syncs a PosixFile's descriptor through the IO's seam, while the ring's native `Sync` uses the file's seam. A file opened before `time_syncs` is therefore timed on the fallback and untimed natively. This happens only when the precondition is broken. | posix.h:254-257, 294-305; linux_completion.h:293 | Covered by N3's wording. |
| N6 | no | nit | A poll that throws leaves a start with no end in a wedged queue that terminates at teardown. The ring's lifecycle row says "unchanged"; FreeBSD's `aio_error < 0` failure has no row. | bsd_completion.h:178-183 | Add the FreeBSD row. |
| N7 | no | nit | sync-timing.md says what `run` means but not how a consumer counts with it: a `call` on the owner's thread is owner wait; a worker's `call` and any `queued` are job waits. That rule is in the journal's design and the posix_sync.h comment only. Detent's counting rule is D183's other half. | docs/mechanisms/sync-timing.md | One sentence under "What reports, and where". |

## Not run

- Linux io_uring and FreeBSD aio_fsync on this host. Docker Desktop's kernel is 4.19, with no
  io_uring, and there is no FreeBSD host, so the native paths rest on CI's timing_native and the
  code read above.
- The ring's error paths under fault hooks: a `kick` failure after the start, and a `logic_error`
  in poll.
- A TSan run of `time_syncs` racing a live queue (N3 is a precondition, not exercised).
- Detent's consumer (`slot_timer`, AUTHORITY_READINESS.md, A2): D183's other quest.

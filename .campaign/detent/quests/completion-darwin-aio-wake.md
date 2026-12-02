# completion-darwin-aio-wake: A finished Darwin aio write wakes the completion loop at once: no 1 ms poll floor

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status completion-darwin-aio-wake`.

## Outcome

Xapiand's ask (msg-609, cluster ruling B52/B53, Xapiand:88faf020f). On Darwin, BsdCompletionQueue submits a write as aio_write with SIGEV_NONE and reaps it only on the driver's 1 ms poll timer (bsd_completion.h:119-123, asio_completion.h:310-312). Xapiand measured single-write latency, 6 trials x 500 writes, medians in ms (job 261202-024420-73228f): InlineCompletion on a blocking scheduler p50 0.84 / p99 1.26; AsioCompletionDriver p50 1.12 / p99 3.95; writes forced through the fallback worker (EVFILT_USER wake, as syncs) p50 1.09 / p99 1.63; InlineCompletion on the asio loop p50 0.93 / p99 1.50. After this quest a finished Darwin aio write wakes the loop at once (for example SIGEV_KEVENT / EVFILT_AIO, or EVFILT_USER from a completion path), with no poll floor, and a write's round trip through the driver is within noise of inline.

## Acceptance criteria

- A1 A test shows a finished aio write wakes the loop without the poll timer (the timer disabled or set long, the completion still arrives within a bound), checked by value; it fails without the fix.
- A2 A benchmark at named commits, exclusive, before and after: single-write latency p50 and p99 over 6 trials x 500 writes for the four arms above; after, the driver's p50 and p99 are both within noise of InlineCompletion on the asio loop (Xapiand's cluster speed gate bar is the before arm, p50 0.84). If the handoff's p50 cost cannot be removed in completion, the journal shows it with numbers (where the time goes) and the lead takes it to the owner. Honest magnitudes in docs/PLATFORM_FINDINGS.md.
- A3 No lost or double completion: a stress test of concurrent writes, syncs and cancels checks every completion arrives once, under TSan.
- A4 [artifact] docs/PLATFORM_FINDINGS.md and the mechanism doc state how Darwin completions wake the loop; a CHANGELOG line.
- A5 The suite and CI pass (Linux and FreeBSD behavior unchanged).
- A6 The shared driver wait (completion:26d754e: one descriptor wait bounded by a task::deadline, replacing parallel_group plus steady_timer) is measured where it also runs: single-write latency p50 and p99, 6 trials x 500, AsioCompletionDriver against InlineCompletion on the asio loop, before (main) and after, on the local Linux VM (io_uring, ext4) and the local FreeBSD VM (POSIX AIO, SIGEV_KEVENT), each a `QUIET_VM=<pid> quiet strict` job. After is no worse than before on either; the numbers, labeled as VM numbers, go in docs/PLATFORM_FINDINGS.md.

## Contracts

completion's driver wake path; Xapiand consumes it (cluster speed gate).

## Decisions

Lead, 2026-12-02: taken for Xapiand under D182's pattern (their library asks are built by Detent; the owner may reassign).

## May land early

The benchmark harness and the A1 test (before the fix, marked expected to fail) may land early.

## Tasks

One contributor: performance, strong tier, high effort; one correctness review.

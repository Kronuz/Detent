# last-mile-reads: R2: last-mile reads, warm and cold, under 1 ms at p50 and p99 on the release workload

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status last-mile-reads`.

## Outcome

Release item R2 (D193): a last-mile read (the agent or the reader library answering a knob read on
the client's host), warm and cold, completes in under 1 ms at p50 and at p99, or very close, measured
on the release workload. The measured numbers and any gap are recorded in
`docs/perf/last-mile-reads.md`.

## Acceptance criteria

- A1 [artifact] The release workload and the read paths, defined once: what a last-mile read is (each entry point: the C ABI, the bindings, `detent get`, the agent's local socket, as the release ships them), warm and cold as the workload produces them (cold: first read after process start and after a page or image is evicted or replaced), key counts, value sizes and the host: `docs/design/last-mile-reads.md`.
- A2 [artifact] The baseline at main, exclusive: p50, p99 and p99.9 per path, warm and cold, with an A/A, and a profile of where the time goes on each path over 1 ms: `docs/perf/last-mile-reads.md`.
- A3 Each path under 1 ms at p50 and p99, warm and cold, on the release workload: exclusive jobs at the landed code, before and after, with an A/A.
- A4 Any path still over 1 ms: its gap with the measured numbers and the cause, in `docs/perf/last-mile-reads.md`, for the owner.
- A5 The suite passes; a test fails if a cold read's path regresses past a stated bound (a `--fails-without` job at a mutant or the base).

## Contracts

The read API and formats as shipped. A change to bytes on disk or the wire goes to a design review
before code.

## Decisions

- Lead: first the definition and the baseline (A1, A2) as a performance assignment, writing only
  the two docs; the file set widens to the code the profile names. agent-no-tree-builds uses the same
  workload. Measurements are exclusive jobs of at most 10 minutes each.
- reader-s7-s9 and paged-first-touch-one-shape are parked; this quest takes either in if the
  workload reads through it or the profile points there.

## May land early

The two docs and probes that change no behaviour.

## Tasks

T1 The workload definition and baseline (docs; performance, strong, high).

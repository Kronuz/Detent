# rc3-ingestion-calibration: The 500k-key seed on three voters is measured and its phases accounted

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status rc3-ingestion-calibration`.

## Outcome and criteria (from the split plan, RC-3 first step; v1.2 per D284)


**Outcome.** A seed of the 500k-key producer on three voters is measured on main, three times at one commit, with a complete-state verify after each. A phase table separates syscall time from completion-queue and reaping delay and from overlapping requests at each seed boundary. Write-heavy rows and a profile of the leader's append path test Xapiand triage #27 (no spin-locked hand-off queues). The remaining throughput limit is stated. No fix is made in this step.

## Acceptance criteria

- A1 500,000 mixed definitions, four producers, transactions of up to 128 operations, three runs at one main commit, each verified complete-state. Each run reports seed wall time, receipts/s and per-phase sums. Evidence: strict jobs of at most 30 minutes, split per run, tagged `--for A1`, and [artifact] `docs/perf/ingestion-calibration.md`.
- A2 The phase sums (write, sync, directory sync, queue and reaping delay, request overlap) account for the seed interval within a stated residual. The method is seeding-waits' with the final receipt included, the gap that seeding-waits recorded: strict jobs.
- A3 Write-heavy rows (rewrites of 20 hot keys) and a CPU profile of the leader during seeding name the top costs and say whether any hand-off queue spins: a strict job.
- A4 The harness is stable at 10K (a strict A/A pair, then a rerun within its spread) and the doc accounts the gap to seeding-waits' 10.084-10.363 s baseline by counters (syncs and driver time) before the 500k rows count: strict jobs.
- A5 [decision] A PLAN.md row names the limit and opens any fix as its own quest with an attributed cost.

**Files.** `tests/detent_system/run_ingestion_calibration.py`, `docs/perf/ingestion-calibration.md`. It reuses `writers.py`, `authority.py` and `mixed.py` without editing them.
**Overlap with operator-input-doors.** None. set-latency-floor (active) measures `detent set` through `src/detent_agent/producer.cc` and `benchmarks/set_latency/**`, which this step does not touch.
**Risk.** Normal: measurement, but three voters at 500k use the host heavily.
**Checks.** `{"name": "calibrate-500k-r1", "level": "strict", "minutes": 30, "cmd": "/usr/local/bin/python3 -I tests/detent_system/run_ingestion_calibration.py --records 500000 --producers 4 --batch 128 --run 1 --out .scratch/ingestion"}` (r2 and r3 likewise), plus a light build check (`suite`'s configure and build line without ctest). A4's soak later goes strict or exclusive, never light (the "soaks are not light" memory).

**Owner decisions to flag:** none in this step. A9, the published operating envelope, is a product claim that the owner signs. A6, the 10M trial, falls under D16 (no AWS).

## Decisions

Lead, 2027-01-01: A4 changed. Main seeds 10K in 3.030-3.277 s, not the baseline's 10.084-10.363 s: seeding-waits' build is 12,428 commits old and its sync shape (140 file + 70 directory syncs, 5.963 s) no longer exists, and the counters attribute 81% of the gap. Continuity with a gone build is not provable cheaply; stability and the accounted gap are.

Lead, 2027-01-01: the lead reads the diff of the harness and the doc (normal risk, D135); measurements are strict, split per run (30 min each).

## May land early

None.

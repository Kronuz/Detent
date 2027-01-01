# rc2-first-read-repeat: Main's resident-data first read measured for repeatability at 1 and 1,000 namespaces and 5M (RC-2 A1)

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status rc2-first-read-repeat`.

## Outcome

Main's fresh first read with resident data is measured for repeatability, with no code change. Each run is 200 fresh processes under strict, and runs repeat at one main commit for 1 and 1,000 namespaces, publisher stopped and running, plus a 5M cell. Each run records its count below 1 ms, p50, p99 and max, with commit, host and toolchain. A run below 200/200 is a result: its phases are recorded and it is never retried to get a pass.

## Acceptance criteria

- A1 Repeatability in the four 10K cells: at least five runs of 200 per cell at one main commit, each a strict job of at most 30 minutes (D135), reporting count below 1 ms, p50, p99 and max. Evidence: strict jobs tagged `--for A1`, and [artifact] `docs/results/first-read-repeat.md` citing every job id (outside the script directory, so the jobs stay docs-apart).
- A3 A noise floor: two A/A runs at the same commit, and their difference recorded beside every cell: strict jobs.
- A4 Every run that misses 200/200 has the phases of its slowest samples recorded (`first-read-gate.sh profile`): strict jobs.
- A5 The runner's counting rule passes a self-test on fixed numbers: a job at level `none`.
- A6 [decision] A PLAN.md row records the measured limit as RC-2's first-read statement, or names a follow-up quest for the cell that misses.

## Contracts

None.

## Decisions

Lead, 2026-12-29: first step of rc2-client-performance, measurement only. Runs are strict (D135); the M3 row's "exclusive" reads as strict under D135. A miss is a result, never retried to a pass.

Lead, 2026-12-29: the 5M cell (former A2) moves to quest rc2-first-read-5m. Main has no writer of a 5M store the reader core reads: the r12 store is gone, and first_read_export writes the old one-entry table (jobs 261229-193500-f37cf1, 261229-195627-7e0531). Fixing the export here would change code under the 22 queued 10K jobs at Detent:6ce44687.

Owner decisions this step flags, not decided here:
1. A6, the reader metadata capsule (D27 was the owner's). Adopting it changes refusal behavior. Retiring it ends a prototype the owner commissioned (5M acceptance fails three of four rows). The choice belongs to the owner.
2. The milestone wording conflicts with D135. The M3 validation row says "exclusive" and D135 says strict. The lead reconciles this, not the owner.

Lead, 2026-12-30 (converge): extended by 1 rounds: D277.

## May land early

None.

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

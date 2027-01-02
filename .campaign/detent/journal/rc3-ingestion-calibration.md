# rc3-ingestion-calibration: journal

State: waiting on jobs 270101-191546-d522d8 270101-191803-bdd683 270101-191808-bf6c09 270101-191812-1559d0 270101-191817-904380 270101-191822-d6987f 270101-191826-132852 270101-191830-00d9a4 270101-191834-3a1bdd
Quest: .campaign/detent/quests/rc3-ingestion-calibration.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Smokes: 270101-183423-180dea failed (F1); 270101-185355-23b754 failed (/health times only
  primitives through Remove); 270101-185735-64b165 + 270101-185739-8d7257 passed (2000 records,
  seed then restart, hot 3 s, profile). Storage is one job at a time (io_job_settlement_ns);
  syncs run inside jobs, not as primitives, so phases split settlement, not Sync/DirectorySync.
- Harness `tests/detent_system/run_ingestion_calibration.py` (b84caa37): MixedWriters seed on three
  fresh voters (capacity-5000000 profile), /health of every voter at a quiet instant before and at a
  capture after the final receipt (snapshot_age_ms bounds it), phase split of the leader, optional
  hot rewrites of 20 keys, `--profile` (macOS `sample` of the leader in 20 s chunks, 2 ms),
  `--expect-seconds LOW,HIGH` (A4 rule). Syscall time: `storage_wait_ns`, the seam-timed sync
  calls while the owner sleeps on them (service_runtime.cc StorageWait), cross-checked by the
  profile's storage-call samples. Smoke job 270101-183423-180dea (light, 2000 records).

## Next

1. Read the round's jobs (all at 292a650a19bc, the harness over main's source):
   A4 270101-191546-d522d8 (10K A/A pair, strict); 500k seed/verify pairs
   r1 270101-191803-bdd683 / 270101-191808-bf6c09, r2 270101-191812-1559d0 / 270101-191817-904380,
   r3 270101-191822-d6987f / 270101-191826-132852 (seeds strict --for A2, verifies light, untagged);
   A3 r4 270101-191830-00d9a4 (seed profiled) / 270101-191834-3a1bdd (60 s hot, profiled, verify).
   Summaries: `campaign job log ID` prints `summary <path>`; kept voter state in
   /Users/kronuz/code/Kronuz/Detent/.scratch/rc3-ingestion-calibration/500000-rN (verify removes it).
2. If A4 reports NOT REPRODUCED (main is likely faster than seeding-waits' build: smoke 4 seeded
   2,000 in 0.874 s), explain the difference in the doc (R1's shared namespace; code since
   `Detent:1cc2f38`) and bring it to the lead before the 500k rows count.
3. Fill docs/perf/ingestion-calibration.md Results (phase table per run, spread, profile, hot
   rows, the limit), the A5 row proposal for the lead, then State "ready for review".

## Blocked on

Nothing. Lead ruled on the strict cap (message in session): seed and verify run as separate strict
jobs at one commit, the verify `--after` the seed over its kept state; only if a 500k seed alone
exceeds ~9 min, `--long` runs cited by the doc and the lead retags those criteria [artifact].

## Findings for the lead (pre-existing, outside the file set)

- F1 `tests/detent_system/mixed.py` `MixedWriters.submit` rejects every applied receipt whose
  `namespace_revision` differs from `revision` — what D3 per-namespace positions give with more than
  one namespace. Smoke 270101-183423-180dea (main's mixed.py, four producers, four namespaces)
  failed on receipt `{'status': 'applied', 'revision': 3, 'namespace_revision': 1}`. Recommendation:
  a quest that drops the `revision != namespace_revision` clause (or compares the position with
  the namespace's own count) and runs MixedWriters on real voters in a suite test.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- R1 Four producers share one namespace (`load`): F1 makes per-producer namespaces unusable with
  mixed.py unedited. seeding-waits' baseline used four namespaces; A4 says whether it matters.
- R2 Syscall time is `storage_wait_ns` (the journal sync seam times each sync call while the owner
  sleeps on it), cross-checked by the leader profile's storage-call samples; no source change.
- R3 Seed and verify are separate jobs (10-minute strict cap); the verify restarts the voters on
  the kept state, so each 500k run also checks restart recovery of the seeded state.

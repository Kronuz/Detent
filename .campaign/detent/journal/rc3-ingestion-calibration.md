# rc3-ingestion-calibration: journal

State: waiting on jobs 270102-010222-9a9a68 270102-010225-7be032
Quest: .campaign/detent/quests/rc3-ingestion-calibration.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Round at 292a650a (jobs at ddfd154a, all strict seeds): A4 pair 270101-191546-d522d8 exit 1
  NOT REPRODUCED (3.030, 3.277 s vs 10.084-10.363); seeds r1-r3 bdd683 180.2 s, 1559d0 173.4 s,
  d6987f 173.7 s, residual 52.5-54.1%; light verifies bf6c09, 904380, 132852 passed; A3 00d9a4 +
  3a1bdd passed, no spin frames. Merged main (6e91aa15); doc Results 6ad3bfeb from these rows.
- Head round at 6ad3bfeb: same commands, fresh state dirs `head-500000-rN`, verifies strict.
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

1. On 270102-010222-9a9a68 (r2 seed again) and 270102-010225-7be032 (its strict verify) passing:
   swap 270101-231138-ba3f79 for them in A1's row, paste `campaign brief`'s table, State "ready
   to land", push. Head round otherwise passed: seeds 177.8, 175.1, 181.7, 179.6 s (inside the
   doc's 173.4-182.4 s), verifies 500000, hot 38.3 receipts/s; A4 rerun 6a4818 REPRODUCED
   (3.052, 3.517 s; the second 7% above the pair's max, inside the widened interval).

## Blocked on

Nothing. Lead ruled (Detent:26fbc4c3): A4 is option (a), the harness is stable at 10K (strict A/A
pair d522d8, then rerun 270101-224744-6a4818 with `--expect-seconds 3.030,3.277`) and the doc
accounts the gap to seeding-waits by counters; A5 is D286 in PLAN.md (the proposed row). The doc's
rule 1 already says the 500k rows count once the difference is explained, so it stays unchanged
(a doc edit would clear the head round).

## Findings for the lead (pre-existing, outside the file set)

- F2 (inside the file set, not fixed: a harness edit reruns the whole round) The verify phase is
  not retryable: 270101-231138-ba3f79 attempt 1 verified 500000 but quiet voided it (CPU speed
  limit 76%), and the retry on the consumed state got 409 unknown_session. Recommendation: the
  next harness change copies the kept state per attempt, or rc3-round-attribution folds it in.

- F1 `tests/detent_system/mixed.py` `MixedWriters.submit` rejects every applied receipt whose
  `namespace_revision` differs from `revision` — what D3 per-namespace positions give with more than
  one namespace. Smoke 270101-183423-180dea (main's mixed.py, four producers, four namespaces)
  failed on receipt `{'status': 'applied', 'revision': 3, 'namespace_revision': 1}`. Recommendation:
  a quest that drops the `revision != namespace_revision` clause (or compares the position with
  the namespace's own count) and runs MixedWriters on real voters in a suite test.

## Evidence

`campaign brief` table (at the head, before the round's jobs end):

| Criterion | Evidence |
|---|---|
| A1 | [artifact] `docs/perf/ingestion-calibration.md` (A1 and A2 table); runs at the head: seeds 270101-231132-729865, 270101-231136-1dac88, 270101-231141-5910aa, strict verifies 270101-231134-6186e8, 270101-231143-7a22ed, 270101-231138-ba3f79 (pending) |
| A2 | 270101-231132-729865, 270101-231136-1dac88, 270101-231141-5910aa (pending) |
| A3 | 270101-231145-3857d4, 270101-231147-b65264 (pending) |
| A4 | A/A pair 270101-191546-d522d8 (3.030, 3.277 s; its baseline check against seeding-waits failed as the doc explains), rerun 270101-224744-6a4818 (pending); gap accounted in docs/perf/ingestion-calibration.md "A4" |
| A5 | [decision] D286 |

Build check 270101-211211-342f95 passed at 5b240533. The first head round (270101-211105-8ebb9c .. 270101-211027-43027c) failed in argparse: zsh passed the shared arguments as one word; resubmitted with them inline. Examined, superseded by the head round (code moved
by the merge and the doc): 270101-191803-bdd683, 270101-191808-bf6c09, 270101-191812-1559d0,
270101-191817-904380, 270101-191822-d6987f, 270101-191826-132852, 270101-191830-00d9a4,
270101-191834-3a1bdd (all passed; the doc's rows). Smokes 270101-183423-180dea, 270101-184537-ea9641,
270101-185355-23b754 failed (F1, /health fields), fixed by a135e9ba and dfd58057; cancelled
270101-183800-1e3f7d, 270101-184547-c6ed4d, 270101-1916*-* (superseded).

## Result

docs/perf/ingestion-calibration.md: 500k seeds 173.4-182.4 s (2,741-2,883 ops/s, 21.4-22.5
receipts/s), spread 3.9%; leader serial storage 45.6-47.5% (write 22-23 s, F_FULLFSYNC 48-52 s,
listing 4 s, queue and reaping 3.5-3.8 s), residual 52.5-54.4% stated with overlapping counters;
hot rewrites 38.2 receipts/s, 43% F_FULLFSYNC; profile: no spinning hand-off queue (triage #27 not
supported). Limit: closed-loop latency, ~171-180 ms admission to ready. No source change.

## Rulings I made

- R1 Four producers share one namespace (`load`): F1 makes per-producer namespaces unusable with
  mixed.py unedited. seeding-waits' baseline used four namespaces; A4 says whether it matters.
- R2 Syscall time is `storage_wait_ns` (the journal sync seam times each sync call while the owner
  sleeps on it), cross-checked by the leader profile's storage-call samples; no source change.
- R3 Seed and verify are separate jobs (10-minute strict cap); the verify restarts the voters on
  the kept state, so each 500k run also checks restart recovery of the seeded state.
- R4 A1 is [artifact]: `campaign job submit --for A1` is refused ("proven in the journal, not by a
  job"), so the verifies run strict and untagged and A1's row cites them with the doc.

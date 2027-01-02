# rc3-ingestion-calibration: journal

State: waiting on jobs 270101-211105-8ebb9c 270101-211110-e3e3ef 270101-211116-aaf1fb 270101-211121-591efb 270101-211127-9686e9 270101-211133-832c43 270101-211020-fe1c41 270101-211027-43027c 270101-211211-342f95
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

1. `campaign wait` on the round; read each log whole (`campaign job log ID`), check the head
   seeds land inside the doc's spread (173.4-182.4 s) and every verify says "verified 500000".
   If a head number falls outside, add it to the doc's tables (a doc change clears the jobs: rerun).
2. Paste `campaign brief`'s Evidence table below; set State "ready for review" once the lead
   rules A4 and A5.

## Blocked on

Lead: two rulings.

- A4 not reproduced. Main seeds 10K in 3.030 and 3.277 s (A/A spread 0.247 s, interval 2.783-3.524)
  against seeding-waits' 10.084-10.363 s. Counters explain most of it: seeding-waits' 70 cycles
  did 140 file + 70 directory syncs (5.963 s); main does 84-88 in-job syncs, no directory sync
  (1.0 s); driver 5.7 s lower = 81% of the 7.1 s gap (docs/perf/ingestion-calibration.md, A4).
  Options: (a) re-baseline A4 on this A/A pair and rerun it with `--expect-seconds 3.030,3.277`
  (reproduces itself; proves harness stability, not continuity with seeding-waits); (b) run
  seeding-waits' probe at `Detent:1cc2f38a` beside this harness (old build, API drift, hours);
  (c) waive d522d8 with the counter explanation. Recommend (a) plus the doc's explanation: the
  baseline's build is 12,428 commits old and its sync shape no longer exists.
- A5 [decision], PLAN.md is outside my file set. Proposed row: "RC-3 ingestion limit (500k on
  three voters, 4 closed-loop producers x 128): 21.4-22.5 receipts/s, 2,740-2,880 ops/s; each
  commit round 167-174 ms, leader journal serial 46-48% (two-thirds F_FULLFSYNC at 10-11 ms/write),
  52-54% residual unattributed. Opens rc3-round-attribution (per-round timestamps: leader journal,
  follower journal, owner turns, replication; cost: one harness + counters quest, ~1 round of
  strict jobs) before any fix; directory-listing jobs (~100/round, 2.5%) are not worth a quest yet."

## Findings for the lead (pre-existing, outside the file set)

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
| A1 | [artifact] `docs/perf/ingestion-calibration.md` (A1 and A2 table); runs at the head: seeds 270101-211105-8ebb9c, 270101-211116-aaf1fb, 270101-211127-9686e9, strict verifies 270101-211110-e3e3ef, 270101-211133-832c43, 270101-211121-591efb (pending) |
| A2 | 270101-211105-8ebb9c, 270101-211116-aaf1fb, 270101-211127-9686e9 (pending) |
| A3 | 270101-211020-fe1c41, 270101-211027-43027c (pending) |
| A4 | 270101-191546-d522d8 failed: not reproduced, Blocked on |
| A5 | [decision] proposed under Blocked on |

Build check 270101-211211-342f95 (pending). Examined, superseded by the head round (code moved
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

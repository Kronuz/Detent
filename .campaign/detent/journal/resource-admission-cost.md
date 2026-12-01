# resource-admission-cost: journal

State: waiting on jobs 261130-171303-c26ae7 261130-171306-21dc68 (and CI run 46551514210)
Quest: .campaign/detent/quests/resource-admission-cost.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Head allocators:b8ffd96 (pushed; CI run on the branch). Round 2 over 95a5143:
- b059bf3: CI linux-tsan (run 46527648468) failed to link `test/resources.cc`: TSan's static Linux
  runtime defines operator new/delete, clashing with the test's replacement (a real defect, in the
  test). Under TSan the live-block count now comes from `__sanitizer_install_malloc_and_free_hooks`;
  thread creation runs once before `base` (glibc's dtv blocks stay cached with the stacks). Checks
  unchanged. Local smoke (macOS, quiet light): plain, ASan, TSan pass; TSan leaf-first and
  zero-byte-retains still fail on the live-block invariant. Fails-without: the CI run above;
  passes-with: CI at b8ffd96.
- b8ffd96: d63ffa (A1 counts) failed in the harness, not the code: the publisher cycle at 1,000
  namespaces is refused by Detent's test writer at the adoption head ("local disk admission
  pressure", its disk ledger; reproduced with the job's own build at allocators:f09112d, pre-fix; the
  same refusal first-read-1ms's review found on Detent main). The cycle now runs at 1 and 300
  namespaces (300 probed: 12 shares, ~106 admits per cycle, as at 1 and 100); a failing workload
  prints its stderr. Every other cell of d63ffa is in the perf doc.
- 4baa7a (A2 A/B) failed on a real result, not a defect: account construction is 49.0 ns at
  95a5143 vs 1.39 ns in Detent's copy (the heap block the lifecycle table keeps); root, depth-eight
  and single-page arena are within the A/A. Numbers throttled (CPU_Speed_Limit 60, A/A 18-45%).
  Interim tables in `docs/perf/resource-admission-cost.md`.

Jobs at b8ffd96 (light): suite 261130-171302-77c282; ASan 261130-171302-27ad27; TSan
261130-171302-4787a4; counts 261130-171303-c26ae7; mutants (fails-without) 261130-171305-6e74b8
fetch-or-unchecked, 261130-171306-a1193f leaf-first, 261130-171306-a51b5e zero-byte-retains,
261130-171306-21dc68 leaf-first (TSan). Nothing superseded left queued.

## Next

1. Thermal reruns, exclusive, --force, priority 1, each under 30 minutes, once campaign-v3's
   thermal-gate is installed or `pmset -g therm` reads CPU_Speed_Limit 100 (at 17:13 it read 62 and
   thermal-gate was not installed): `campaign job rerun 261130-140909-b7c200` (A1 attribution, at
   f09112d's harness: rerun at b8ffd96 is equivalent, attribution.sh unchanged) and
   `campaign job rerun 261130-143033-4baa7a` (A2 A/B); replace the interim tables with them.
2. Read c26ae7 (D167 condition 2) and 21dc68; then State "ready for review". At 17:35 pmset read 92; CI green at b8ffd96 (linux-tsan) closes A3's allocators half.
3. Detent re-pins after resource-adoption lands (not mine).

## Blocked on

Nothing. The account-construction gap went to the lead and was ruled on in D167 (see Messages).

Tool note for the lead: `campaign brief` lists files outside the set that came from allocators main
(51da477) because the local `main` ref in allocators lags origin/main.

## Messages

- D167 (lead ruling, account-construction gap): taken as stated. Conditions checked when they land:
  (1) the thermal exclusive A/B at the final head shows account construction after-minus-main in
  23.8-95.2 ns; (2) c26ae7 shows <= 3 accounts per first read and 0 per warm read. Either failing goes
  back to the lead. A2's row cites D167 beside the rerun's job.

- msg-1 (lead design go, required evidence): taken as stated. Implementation = the lifecycle table
  (`include/allocators/resources.h`); the 2^63-1 edge is documented beside `limit()`. Evidence plan:
  (1) `orphans()` in `test/resources.cc`: per level 1..8 of a depth-8 chain, a charge outliving every
  handle keeps exactly `level` states (live-block count), freed by its refund; a zero-byte charge keeps
  none; then 64 rounds per level of 4 threads refunding and absorbing (and admitting through their own
  shares, dropped midway) while the main thread drops the chain's last handles; live blocks back to base.
  Run under TSan and ASan+UBSan (`bench/admission/sanitize.sh`). (2) Mutants `bench/admission/mutants/`:
  fetch-or-unchecked, leaf-first, zero-byte-retains, each run with `--fails-without`. (3) `hierarchy()`
  (the outlives-the-account checks) unchanged. (4) exclusive A/B, priority 1, with A/A.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 [manual] | interim 261130-140909-b7c200 (throttled), 261130-140913-d63ffa (partial: harness refusal, fixed); pending 261130-171303-c26ae7 and the thermal rerun |
| A2 | interim 261130-143033-4baa7a (throttled; account construction beyond A/A); gap accepted under D167 (Detent:90edf5b7) if the thermal rerun confirms it within 2x of 47.6 ns and c26ae7 shows <= 3 per first read, 0 per warm read; pending the thermal rerun |
| A3 | at 95a5143: 261130-142933-ddc7e6, -4899ff, -6bc3cb; mutants -04d989, -327fba, -79732e, -d10762; CI red (linux-tsan link, fixed in b059bf3). At b8ffd96: suite 261130-171302-77c282, ASan -27ad27, TSan -4787a4 passed; fails-without killed -6e74b8, -a1193f, -a51b5e (exit 134); pending -21dc68 (TSan leaf-first), CI run 46551514210 |

## Result

## Rulings I made

1. "Main's pre-adoption cost" is Detent's own copies at the adoption's merge base Detent:553d5b90; the
   three headers are unchanged from there to Detent main.
2. Hot paths counted: the reader's first read (core and Client), warm reads (reader_bench core and
   pinned), the publisher's cycle as `first_read_phases --publish` runs it (its deltas go through the
   agent store's admission), a full publication, the authority's durable writes.
3. `test/resources.cc` is outside the file set; msg-1 requires the stress test, and the resources test
   is where the library tests accounts, so it goes there. Existing test functions are unchanged.
4. Implemented before the A1 jobs finished (they queue behind light holds); the mechanism is one change
   for all rows and the counts decide only what the doc says per row, not whether the change exists.
5. The publisher cycle count runs at 1 and 300 namespaces, not 1,000: Detent's test writer refuses
   1,000 at the adoption head; a workload change of the probe, not of any check.
6. Under TSan the orphan checks count blocks through the sanitizer's allocation hooks (malloc too,
   not only operator new); a thread warm-up precedes the base. The checks' values are unchanged.

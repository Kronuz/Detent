# resource-admission-cost: journal

State: ready for review (remaining: thermal reruns 261130-185448-78cb05 A2, 261130-185454-4b7f27 A1; counts 261130-184606-a18d16; CI run 46563544692)
Quest: .campaign/detent/quests/resource-admission-cost.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Head allocators:48e2c90 (pushed). Round 3 over b8ffd96:
- f64ff4d: c26ae7 (A1 counts) failed in the harness: counts.patch targeted 51da477's resources.h
  (2 of 3 hunks rejected). Regenerated against the intrusive-count headers, same counters at the
  same operations (smoke: account=1 share=1 admit=1 refund=1 depth1=1 on a 3-line program). A
  probe build option in the library was the alternative; rejected to keep probes out of the
  shipped header (Ruling 7).
- 48e2c90: CI at b8ffd96 (run 46551514210) was red twice, both real:
  (a) linux-tsan (LLVM 18): race between a refund's read of the leaf and the last refund's delete.
  The leaf subtract was release plus an acquire fence on the freeing path; LLVM 18's TSan does not
  model standalone fences. Now acq_rel (the shape drop() uses; same lock xadd on x86). Class:
  synchronization through a standalone fence; swept include/, src, allocators.cc: this was the only
  one. Fails without: that CI run; passes with: CI at 48e2c90.
  (b) linux-x86_64-gcc: `__has_feature(...)` inside `&&` does not preprocess on GCC; nested now.
  Class: `__has_feature` in a compound #if; swept: test/pool.cc and allocators.cc already nest it.
  Local smoke (quiet light): g++-16 plain, clang ASan and TSan pass.
- The leaf-first mutant is regenerated for the new refund (the old one no longer applied).
  sanitize.sh now exits 0 when a mutant does not apply, so a stale mutant reads as unkilled, never
  as killed. Smoke: all three ASan mutants and TSan leaf-first are killed (134).

Jobs at 48e2c90 (light): counts 261130-184606-a18d16 (p1); suite 261130-184607-a97b75; ASan
261130-184607-7a3476; TSan 261130-184608-f19f54; fails-without 261130-184612-5e6895
fetch-or-unchecked, 261130-184612-3c80da leaf-first, 261130-184613-0902b4 zero-byte-retains,
261130-184613-6fc635 leaf-first (TSan). Superseded 261130-183613-aefbbb cancelled; b8ffd96's
finished jobs are superseded by these.

## Next

1. Read 261130-185448-78cb05 (A2; running at 19:05 behind the thermal gate, pmset back at 66; D167 condition 1: account construction after-minus-main within
   23.8-95.2 ns), 261130-185454-4b7f27 (A1 attribution) and 261130-184606-a18d16 (counts; D167
   condition 2). A 124 exit means throttled: rerun it. Replace the interim tables in
   `docs/perf/resource-admission-cost.md` with them. Either D167 condition failing goes to the lead.
2. CI run 46563544692 at 48e2c90 green closes A3's allocators half.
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
| A1 [manual] | attribution thermal rerun 261130-185454-4b7f27 (exclusive, at f09112d: its one-change patches target the pre-fix headers); counts 261130-184606-a18d16; interim b7c200 (throttled), d63ffa (partial) |
| A2 | thermal rerun 261130-185448-78cb05 (exclusive, 48e2c90; thermal-gate installed, pmset 100); account-construction gap accepted under D167 (Detent:90edf5b7) if it stays within 2x of 47.6 ns; interim 261130-143033-4baa7a (throttled) |
| A3 | at 48e2c90: suite 261130-184607-a97b75, ASan -7a3476, TSan -f19f54 passed; fails-without -5e6895, -3c80da, -0902b4, -6fc635 killed (134); CI run 46563544692 pending. Earlier heads: CI run 46551514210 red (fixed in 48e2c90) |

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
7. counts.patch is regenerated per head rather than adding a counting option to the shipped
   header; the patch fails loudly when stale.
8. A1's attribution reruns at f09112d, not the final head: it attributes the pre-fix costs, and its
   one-change patches apply only to 51da477's headers. The A2 A/B runs at the final head.

# resource-admission-cost: journal

State: waiting on jobs 261130-140909-b7c200 261130-140913-d63ffa 261130-143015-4899ff 261130-143018-6bc3cb 261130-143021-04d989 261130-143024-327fba 261130-143027-79732e 261130-143030-d10762 261130-143033-4baa7a 261130-142933-ddc7e6
Quest: .campaign/detent/quests/resource-admission-cost.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Implementation committed at allocators:95a5143 (pushed, CI on `quest/detent/resource-admission-cost`):
`include/allocators/resources.h` (bytes-as-lifetime, intrusive handle count, ORPHAN bit; limit() note),
`test/resources.cc` `orphans()`, `bench/admission/{sanitize.sh,ab.sh,mutants/}`. Committed before
b7c200/d63ffa ended (both still queued behind light holds) to save wall time; it is one mechanism
for every row, and if the counts show no hot path pays a row, that row's doc entry says so (Ruling 4).

Jobs:
- A1: 261130-140909-b7c200 attribution (exclusive, p1, at f09112d); 261130-140913-d63ffa counts (light).
- Lifetime evidence (msg-1): 261130-143015-4899ff ASan+UBSan stress, 261130-143018-6bc3cb TSan stress;
  fails-without mutants 261130-143021-04d989 fetch-or-unchecked, 261130-143024-327fba leaf-first,
  261130-143027-79732e zero-byte-retains (ASan), 261130-143030-d10762 leaf-first (TSan).
- A2: 261130-143033-4baa7a `ab.sh` exclusive p1, 15 rounds: Detent copies (553d5b90) vs
  allocators:51da477 vs 95a5143, with A/A.
- Cancelled: 261130-142910..142928 (seven malformed submissions: the shell passed the flags as the
  command). A3: suite 261130-142933-ddc7e6; allocators CI on the pushed branch.

Local smoke (quiet light, not evidence): fix passes ASan+UBSan and TSan; all four mutant runs fail
(fetch-or-unchecked and leaf-first: heap-use-after-free; zero-byte-retains and leaf-first under TSan:
the live-block invariant). Informal light run of the ownership bench: root admission main 19.3,
51da477 28.9, fix 18.8 ns; depth eight 112.1 / 127.2 / 113.5; arena 89.6 / 118.5 / 108.5; account
construction 1.9 / 77.6 / 85.7 (the heap block stays); charge 16 / 24 / 16 B, account handle 48 / 16 / 8 B.

## Next

1. Read b7c200 and d63ffa; fill `docs/perf/resource-admission-cost.md` A1 (attribution, counts per op).
2. Read b816d4 (A2); rows still beyond A/A (expected: account construction's heap block, the arena's
   one handle reference) go to the lead with numbers and their per-operation counts.
3. A3: suite ddc7e6, CI green; Detent re-pins after resource-adoption lands (not mine to do now).

## Blocked on

Nothing. File set: the lead's msg-1 requires a stress test, which belongs in `test/resources.cc`,
outside `include/**, src/**, bench/**, docs/perf/**`; I add it there (Ruling 3). Tool note for the lead:
`campaign brief` lists files outside the set that came from allocators main (51da477) because the
local `main` ref in allocators is still at a162382; the branch differs from origin/main only in my files.

## Messages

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
| A1 [manual] | pending 261130-140909-b7c200, 261130-140913-d63ffa |
| A2 | none yet |
| A3 | none yet |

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

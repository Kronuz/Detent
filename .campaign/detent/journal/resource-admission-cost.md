# resource-admission-cost: journal

State: blocked on lead: design check of the lifecycle table; waiting on jobs 261130-140909-b7c200 261130-140913-d63ffa
Quest: .campaign/detent/quests/resource-admission-cost.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

A1. Code worktree fast-forwarded to allocators main (allocators:51da477; it was created at the older
allocators:a162382). Probes committed at allocators:f09112d (`bench/admission/`): `attribution.sh`
(Detent's ownership bench at Detent:940dcffd against Detent's pre-adoption headers at Detent:553d5b90,
this tree, and one-change variants `charge-ref.patch`, `arena-ref.patch`; `account_parts.cc`), and
`counts.sh` (Detent:940dcffd built over allocators with `counts.patch`; per-operation counts for the
reader's first read, warm reads, the publisher's cycle with the store's admission, a full publication,
authority writes). Jobs: 261130-140909-b7c200 (attribution, exclusive, priority 1, 21 rounds) and
261130-140913-d63ffa (counts, light).

Proposed recovery (allocators:18c504f, `docs/perf/resource-admission-cost.md`): a charge's bytes keep
its account's state alive; the top bit of `used` marks "no handles"; handles keep an intrusive count.
Lifecycle table committed; waits on the lead's design check before code.

## Next

1. Read b7c200 and d63ffa; fill the doc's A1 section (attribution table, counts per operation).
2. After the design check: implement in `include/allocators/resources.h` (+ `storage.h`), tests in
   `test/resources.cc` (refund after the last handle frees; concurrent last-handle against last refund),
   each fails-without; A2 exclusive A/B at allocators:51da477 vs the fix with an A/A.
3. A3: allocators ctest + CI on the quest branch; Detent re-pin after resource-adoption lands.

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

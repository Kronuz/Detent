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

Lead: design check of the lifecycle table in `docs/perf/resource-admission-cost.md` (allocators:18c504f).
It adds a mechanism (bytes-as-lifetime with an ORPHAN bit). One edge for the lead: a limit above
2^63 - 1 bytes admits at most 2^63 - 1 (the bit takes the top of `used`); `limit()` is unchanged.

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

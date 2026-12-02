# journal-store-found: journal

State: ready for review (journal:cbb8475)
Quest: .campaign/detent/quests/journal-store-found.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Code at journal:cbb8475 (59f8c95 the found path; cbb8475 narrows the `Host::status` change after
local ctest failed `journal_host_loop_handoff`: a bare `create_group` never held must stay
`stored`). Local Debug: `ctest` 71 of 71 for host, store_found, lost_bound, placement,
shared_store, journal; the full run before cbb8475 passed 121 of 122 (loop_handoff, fixed).
Mutant commit journal:29779bb (`refs/mutants/journal-store-found-stages-first`, `if (!founding_)`
-> `if (true)`).

## Next

1. Jobs for A1-A3 and A5 (ids in State), push; then correctness and durability review.

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | <pending> |
| A2 | <pending> |
| A3 | <pending> |
| A4 | `docs/mechanisms/group-lifetime.md` "Founding: a group whose first record is its first publication" (rules, cut table); `CHANGELOG.md` 2026-12-01 Added and Changed |
| A5 | <pending> |

## Result

None yet.

## Rulings I made

1. API: `Store::found(identity, sequence)` fixes the founding sequence up front, so `publish`'s
   existing contract (`expected_sequence == frontier().sequence`) is unchanged and checks it; the
   frontier stands at `sequence` (and `base_sequence`), version 1, no checkpoint, until the
   publication. `create` is `create_shared(identity, 0, false)`, unchanged for its callers.
2. Refusals while founding live in `Journal` (one place): `start_append` and `close` throw
   `std::logic_error("a founded group's first record is its first publication")` before staging;
   neither fences, so the founding can still publish. The flag clears when `enqueue_turn` stages
   the checkpoint (the only record staged while founding).
3. `Host::status`: a group in `opened_` whose hold ended and that `settle` has not yet taken
   (`Host::released`, under the holds' mutex) does not count. Without it a founding released
   before its publication read `stored` until the loop's next `hold()` settled it, so a status
   check (consensus's "status not none" refusal) refused a retry, and a status-driven opener tried
   `recover`. Only a released group with no record and no manifest changes (to `none`, what a
   reopen reports); a created group never held (`loop_handoff`) still reads `stored`.
4. The cut loop drives the loop's turns between steps (as `run()` would) and puts a neighbor's
   batch turn between the artifacts, so a stages-first mutant's empty record reaches the disk before
   the publication; without that the mutant's two records share one turn and survive.
5. Orphaned artifacts of an absent founding stay until the id's next `create`/`found`
   (`create_group`'s `remove_artifacts`), as for a `create` whose first turn was lost; the cut test
   checks re-founding leaves only the new two.

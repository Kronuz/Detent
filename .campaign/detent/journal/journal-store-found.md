# journal-store-found: journal

State: ready for review at journal:dbd0dc4 (F1 fix)
Quest: .campaign/detent/quests/journal-store-found.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 2: review F1 (durability/correctness CHANGES at journal:cbb8475) fixed at journal:dbd0dc4.
Mutant journal:fb229ae (`refs/mutants/journal-store-found-failed-loop`: the three guards removed).
Local Debug before commit: `store_found_test failed_loop` 30 checks 0 failures; without the guards
18 failures (found and create accepted, reopen ENOENT); with only the create guard 14 (park parks
the neighbor, reopen reads it `lost`). ctest -R host|store|found|shared|idle|close|delete|
placement|seal|driver: 94 of 94.

## Next

1. Jobs at journal:dbd0dc4: A1-A3, failed_loop, the review probe, the suite; fails-without at
   the mutant; CI on the pushed branch. Then `campaign accept` both lenses with F1=<failed_loop job>.

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261201-204049-4146b5 (`store_found_test whole`, journal:cbb8475) |
| A2 | 261201-204056-f09e4b (`store_found_test cut`, journal:cbb8475); fails-without 261201-204107-31cb41 at journal:29779bb (mutant `found-stages-first`) |
| A3 | 261201-204102-ef8707 (`store_found_test refused` and `abandoned`, journal:cbb8475) |
| A4 | `docs/mechanisms/group-lifetime.md` "Founding: a group whose first record is its first publication" (rules, cut table); `CHANGELOG.md` 2026-12-01 Added and Changed |
| A5 | suite 261201-204117-846749 (`campaign verify --for A5`); ASan, TSan and the Linux matrix by CI on the pushed branch (quest/detent/journal-store-found at cbb8475) |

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

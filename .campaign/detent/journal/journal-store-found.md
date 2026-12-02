# journal-store-found: journal

State: working
Quest: .campaign/detent/quests/journal-store-found.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Code at journal:59f8c95 (branch quest/detent/journal-store-found): `Store::found(identity,
sequence)` / `Journal::found`, the `founding_` refusals, `Host::status` change, `store_found_test`
(cases whole, cut, refused, abandoned, trace), mutant `found-stages-first`, docs and CHANGELOG.
Local Debug: whole 9, refused 12, abandoned 5, cut 7,997 checks, 0 failures (6 s); mutant applied
by hand: cut 878 failures. Local full ctest running (status change regression check).

## Next

1. Local ctest passes, then submit A1-A3 jobs, the A2 fails-without at the mutant commit, and
   `campaign verify --for A5`; push.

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
3. `Host::status`: an open entry counts `opened_` only while a Store holds it (`holding`). Without
   it a founding released before its publication read `stored` until the loop's next `hold()`
   settled it, so a status check (consensus's "status not none" refusal) refused a retry, and a
   status-driven opener tried `recover`. Only an entry with no record, no manifest and no holder
   changes (to `none`, what a reopen reports); a bare `create_group` with nothing staged too.
4. The cut loop drives the loop's turns between steps (as `run()` would) and puts a neighbor's
   batch turn between the artifacts, so a stages-first mutant's empty record reaches the disk before
   the publication; without that the mutant's two records share one turn and survive.
5. Orphaned artifacts of an absent founding stay until the id's next `create`/`found`
   (`create_group`'s `remove_artifacts`), as for a `create` whose first turn was lost; the cut test
   checks re-founding leaves only the new two.

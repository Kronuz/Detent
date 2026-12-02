# journal-store-found: journal

State: waiting on jobs 261201-211453-986682 261201-211455-3be56a 261201-211457-10d934 (queued on the shared slot); ready to land once they pass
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

1. Read 986682, 3be56a, 10d934 whole when they finish; then State "ready to land" and
   `campaign accept journal-store-found {durability,correctness} --confirm F1=261201-211453-986682`.

## Blocked on

Nothing.

## Evidence

At journal:dbd0dc4 (round 2, F1). Round 1 at journal:cbb8475: A1 4146b5, A2 f09e4b (fails-without
31cb41 at journal:29779bb), A3 ef8707, A5 846749, all read whole: 9, 7,997 and 12+5 checks with 0
failures; mutant 878 failures; suite 122 of 122.

| Criterion | Evidence |
|---|---|
| A1 | 261201-211447-1e3088 (`store_found_test whole`: 9 checks, 0 failures) |
| A2 | 261201-211450-4d80da (`store_found_test cut`: 1,386 outcomes, 1,306 absent, 80 whole, 7,997 checks, 0 failures); fails-without 261201-204107-31cb41 at journal:29779bb (mutant `found-stages-first`; journal.h unchanged since) |
| A3 | 261201-211453-986682 (`refused`, `abandoned`, `failed_loop`); fails-without 261201-211455-3be56a at journal:fb229ae (mutant `failed-loop`) |
| A4 | `docs/mechanisms/group-lifetime.md` "The rule" item 5 and "Founding" (rules, cut table); `CHANGELOG.md` 2026-12-01 Added and Changed |
| A5 | suite 261201-211504-796dd9 (Release ctest 122 of 122); CI run 46815740679 at dbd0dc4: success (ASan, TSan, Linux matrix) |
| F1 | `failed_loop` in 261201-211453-986682; review probe rerun 261201-211457-10d934 (`run.sh failed_publication`, expect exit 0) |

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
6. F1's class: Host transitions that act on a failed loop's view of a group, whose failed turn's
   records may be durable past `sequence()`. Checked each: `create_group` (create and found) and
   `close_group` now throw EIO before writing, `park` parks nothing, `delete_group` already
   refused. Park's case is pre-existing (park unchanged since main) and in host.h, so fixed here:
   with only the create guard, park closed the neighbor at its checkpoint behind its failed batch
   and the reopen read it `lost`. Left as they are: `commit_closes` (a staged close is its
   group's last record; nothing stages after it, and `hold` withdraws it), `lose` (losing is the
   outcome either way), `reopen_group` and `next_artifact` (in memory, or the table only, with no
   log view), `recover` (reads; its stage throws on the failed driver).
7. The failed-loop test and its mutant count under A3 (a refusal that leaves nothing); one mutant
   removes all three guards; `test/mutants.py` registers `create-on-failed-loop` and
   `park-on-failed-loop` separately.
8. N2 documented in group-lifetime.md Founding rule 3; N4 in the CHANGELOG Changed line. N3, N5:
   nothing; N6: the lead's (out of scope).

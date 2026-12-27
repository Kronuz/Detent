# hunt-authority-state-tests: journal

State: waiting on jobs 261226-235049-ec6ded 261226-235051-03b6f5 261226-235054-caf209 261226-235025-3f236a 261226-235036-100147
Quest: .campaign/detent/quests/hunt-authority-state-tests.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Confirmed on main (fd4f625c) both functions were uncalled (grep: one definition each, no call; main() lists 13 others).
- Neither duplicates another test: `producers`/`namespaces` limits are set nowhere else in test_state.cc, and the other Conflict/Exhausted asserts (semantics, unique_generations) do not cover a stale multi-key CAS or the emptied-namespace slot. Kept both; called from main() of test_authority_state (registered as ctest `test_authority_state`; CMakeLists untouched).
- Mutants (new patch files beside the existing ones; outside the one-file set, ruling below): namespace limit `>=` to `>`; stale expected revision `!=` to `<`.
- Baselines at 0de14b82 (patches, no calls): mutants must survive there.

## Next

1. Jobs: baselines survive at 0de14b82, fails-without at head, verify A1.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | suite 261226-235054-caf209 |
| A2 | fails-without 261226-235049-ec6ded (namespace limit), 261226-235051-03b6f5 (stale CAS); survivors at 0de14b82 (no calls): 261226-235025-3f236a, 261226-235036-100147 |

## Rulings I made

- Two new mutant patch files in tests/detent_authority/ (the convention for fails-without); the file set names only test_state.cc.

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

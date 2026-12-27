# hunt-authority-state-tests: journal

State: ready for review
Quest: .campaign/detent/quests/hunt-authority-state-tests.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Confirmed on main (fd4f625c) both functions were uncalled.
- Neither duplicates another test: `limits.producers`/`limits.namespaces` are set nowhere else in test_state.cc, and no other test has the stale two-key CAS, the emptied-namespace slot or the max-index refusal.
- Round 1 found both had rotted: called from main(), the suite job caf209 failed (`invalid producer generation`; the image now holds a global generation counter before the producers, and the second producer holds generation 2). The first mutant kills (ec6ded, 03b6f5) were that abort, not the mutant: not evidence. Fixed both functions (registry: spend the counter, refused rotation leaves generation 1; cas: second producer's generation 2); the test passes locally.
- Round 2: mutant 8dc919 survived: the namespace limit and the expected-revision check exist twice (state.cc State::apply, state_application.cc stepped path) and the test drives State::apply. Mutants now edit state.cc. The survivor baselines at 0de14b82 are void (old patches); new baselines: 1997cc, 7e2416 (the calls deleted, mutant applied; exit 0 = survives).
- Round 2 results: suite 917e67 passed; namespace mutant killed by registry_and_generation_limits (7d3708, assertion line 932) and survives without it (1997cc). The stale-CAS mutant was also killed by `semantics` line 718 (7e2416): not proof for concurrent_cas. Replaced by an apply-index-maximum mutant (`index < maximum` to `<=` in State::apply), which only concurrent_cas's max-index throw can catch.
- Mutants (new patch files beside the existing ones): namespace limit `>=` to `>`; stale expected revision `!=` to `<`. Survivors without the calls at 0de14b82: 3f236a, 100147 (exit 0 = survived; those still hold).

## Next

1. Round 2 jobs: fails-without per mutant, verify A1.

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
| A1 | suite 261227-011654-445760 passed (596ef4 failed only test_set, an agent http-deadline timing test under load, 207 s; unrelated, passed in 917e67 and on rerun) |
| A2 | fails-without 261227-005242-130509 (namespace limit; killed earlier by 7d3708 at registry_and_generation_limits line 932), 261227-005245-6f39fc (apply index maximum); survivors without the calls: 261227-003308-1997cc, 261227-005229-bf0495. Examined: 7e2416 (stale-CAS mutant also killed by `semantics`, mutant dropped), 8dc919 and caf209 (round 1, void) |

## Rulings I made

- Two new mutant patch files in tests/detent_authority/ (the convention for fails-without); the file set names only test_state.cc.

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

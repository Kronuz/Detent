# hunt-mutant-leader-sync: journal

State: waiting on jobs 261227-145318-e4bd20 261227-145334-381819 261227-145338-d2fd56 261227-145342-d5a648 261227-145346-ca6b05 261227-145351-59788b 261227-145355-d1a6f8 261227-145359-6df356 261227-145403-b4d704 261227-145407-0a2d54 261227-145415-64e6f8 261227-145423-458539 261227-145430-87a117
Quest: .campaign/detent/quests/hunt-mutant-leader-sync.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Code at consensus:29b6c48 (branch quest/detent/hunt-mutant-leader-sync): ten stale mutants repaired,
  test/mutants_apply_test.py + ctest consensus_mutants_apply. Mutant commits are under
  refs/mutants/hunt-mutant-leader-sync/<name> (parent consensus:29b6c48). Submitting A1-A4 evidence.

## Next

1. Read each job's log whole when done: a fails-without must fail on an assertion, not a build error.
2. Paste `campaign brief`'s Evidence table below; write the Result.

## Blocked on

<What, and who decides. "Nothing" when nothing.>

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

# hunt-journal-mutants: journal

State: waiting on jobs 261229-191517-151da8 (A2), 261229-191559-c3a3aa (A1), 261229-191618-06d46c (A4 broken-search probe), suite 261229-191714-0e53a1 (A5), and the 16 A3 fails-without/head pairs (campaign wait --quest hunt-journal-mutants)
Quest: .campaign/detent/quests/hunt-journal-mutants.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- journal:b36a8c4/5e0b74d: mutants.py exits 1 on kill, 0 survive, 2 hang, 126 no-apply/build-fail; test/mutants_apply_test.py + ctest journal_mutants_apply; 16 mutants repaired (see Rulings). Mutant commits at refs/mutants/hunt-journal-mutants/<name> (made by .scratch/mk.py from head).

## Next

1. campaign wait --quest hunt-journal-mutants; a mutant whose fails-without job does not fail: it survives its named test, repair or pick a killing test.
2. Fill Evidence from campaign brief; list each repaired mutant (file:line, why) in Result.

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

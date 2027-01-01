# hunt-journal-lost-once: journal

State: waiting on jobs 270101-105034-82fe69 270101-105039-415c3c 270101-105043-30eeda 270101-105047-b08e79
Quest: .campaign/detent/quests/hunt-journal-lost-once.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- journal:7fe4d0e drops the open's second mark: include/journal/host.h open() keeps only the bound collection + mark_bounds + driver keep(); settle_damage is the one mark. Mutant open-skips-mark returns in test/mutants.py aimed at settle_damage's mark_lost (test lost_retention). mutants_apply_test passes locally (every mutant applies). A1: 270101-105034-82fe69 (lost_retention passes at head), 270101-105039-415c3c (fails-without at mutant open-skips-mark), 270101-105043-30eeda (mutants_apply_test). A2: suite 270101-105047-b08e79; test files untouched (git diff main -- test/*.cc empty).

## Next

1. Wait for A1/A2 jobs; then ready for review (durability review is the lead's).

## Blocked on

Nothing. One note for the lead: docs/mechanisms/lost-bound.md line 44 says "its second pass finds the verdict stored"; it is now stale (docs/ is outside my file set), drop that clause.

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

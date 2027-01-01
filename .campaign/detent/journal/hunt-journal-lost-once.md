# hunt-journal-lost-once: journal

State: ready for review
Quest: .campaign/detent/quests/hunt-journal-lost-once.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- journal:7fe4d0e drops the open's second mark: include/journal/host.h open() keeps only the bound collection + mark_bounds + driver keep(); settle_damage is the one mark. Mutant open-skips-mark returns in test/mutants.py aimed at settle_damage's mark_lost (test lost_retention). mutants_apply_test passes locally (every mutant applies). A1: 270101-105034-82fe69 (lost_retention passes at head), 270101-105039-415c3c (fails-without at mutant open-skips-mark), 270101-105043-30eeda (mutants_apply_test). A2: suite 270101-105047-b08e79; test files untouched (git diff main -- test/*.cc empty).

## Next

1. Lead: durability review (questions in the quest's Decisions), then land; A3 CI run on journal:7fe4d0e pending.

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
| A1 | 270101-105034-82fe69 (lost_retention passes at head), 270101-105043-30eeda (mutants_apply_test: every mutant applies); fails without: 270101-105039-415c3c (mutant open-skips-mark, FAIL: the table still holds the group lost) |
| A2 | 270101-105047-b08e79 (suite); power-cut, lost-bound and reopen tests unchanged (diff vs 52adec5 touches only host.h and test/mutants.py) |
| A3 | CI on the pushed branch at 7fe4d0e4644e (running when written) |

## Result

The open's second pass (mark_lost over the union of the drivers' lost ids) is gone: journal:7fe4d0e, include/journal/host.h. settle_damage (run by each driver's start, before its open record) is the one mark on the open path; open() keeps only mark_bounds plus driver keep(), which need the started drivers (mark_bounds also clears a bound a kept checkpoint supersedes). repartition keeps its own mark. Mutant open-skips-mark is back in test/mutants.py, aimed at settle_damage's mark_lost, killed by placement_test lost_retention (by value: the table still holds the group lost after retention recycled the segment). No path found where only the dropped pass marked: settle runs in every driver's start in both the plain and re-partition paths, on the same recovered().lost and bounded the open's pass read. Docs/mechanisms/lost-bound.md line 44 is now stale (outside my file set; see Blocked on).

## Rulings I made

Followed the quest's Decision: kept the mark in settle_damage, dropped the open's. The mutant's search text is the tail of settle_damage (mark_bounds loop plus mark_lost), unique in host.h.

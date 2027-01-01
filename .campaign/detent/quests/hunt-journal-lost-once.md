# hunt-journal-lost-once: A journal host marks lost ids in one place

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-journal-lost-once`.

## Outcome

`Host`'s open marks the lost ids of a log in one place. Today every driver `start()` runs
`settle_damage` (include/journal/host.h:799-804 at journal:52adec5), which stores each bounded
group's bound and marks the lost ids before the driver writes its open record, and the open's own
pass once every driver runs (:718-725) marks the same ids again, so that pass is dead: mutant
open-skips-mark was equivalent and dropped (journal:52adec5; probe 261229-211413-06ab2a,
hunt-journal-mutants). The repartition path (:893-898) keeps its own mark. After this quest one
mark covers each path and a mutant that skips it is killed.

## Acceptance criteria

- A1 A mutant that skips the one remaining mark on the open path is killed by the suite (by a
  test that checks a lost id reads as lost after reopen, by value), both at head (passing) and as
  a `--fails-without --commit` job at the mutant; `test/mutants.py` gains that mutant and its
  anchors match (`tools`/`mutants.py --check` or the suite's anchor test passes).
- A2 No durability change (D152): the suite passes with its power-cut and lost-bound tests
  (turn_log_power_test, lost_bound_test, journal_reopen_test) unchanged.
- A3 [ci] CI is green at the head.

## Contracts

No format or API change: the table's lost marks and bounds are written as before, at the same
point relative to each driver's open record.

## Decisions

Lead, 2027-01-01: keep the mark in `settle_damage` (it is durable before the driver's open
record, which rule 5 needs) and drop the open's second pass, unless the contributor shows a path
where only the second pass marks; then keep that one and say why in the journal. One durability
review, whose questions: is every lost id still marked durably before any driver writes; does the
re-partition path still mark; is there a path (a driver with no settle, a loop not started) that
only the dropped pass covered.

## May land early

None.

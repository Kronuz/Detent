# journal-running-cut: A plain two-disk power cut during a write racing a checkpoint keeps the group

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status journal-running-cut`.

Release (D193): no lost data. Found by strata-close-flush-both-devices' round-2 correctness review
(F2, reviews/strata-close-flush-both-devices-correctness.md): a running strata group, plain mode,
two disks, a write racing an ordinary checkpoint (k 0) and a trailing write, then a coin power cut,
reopens with "the turn log lost this group" in 3 of 8 seeds. The base strata:941e2e7a (journal
804b671) fails the same 3 (261208-102151-27eeac), so the loss is in the journal's plain-mode
ordering, not strata's close or checkpoint flushes. The probe is the reviewer's
`review-running-cut` in /Users/kronuz/code/Kronuz/Detent/.scratch/detent/review-strata-close-flush-both-devices-correctness-r2/.

## Outcome

After a power cut at any point while a write races a checkpoint in plain mode on two disks, the
turn log reopens with the group it acknowledged, or refuses with a named reason; it never reports
the group lost when the group was durable before the cut. The mechanism (which ordering point was
missing and why) is written down where journal-record-order's ordering points are.

## Acceptance criteria

- A1 [artifact] The diagnosis: which write, rename or sync the cut lands between, why the turn log then cannot find the group, and the ordering point that fixes it, in `docs/mechanisms/record-order.md` (or a new mechanism note it links).
- A2 The running cut passes with this journal: the reviewer's running-cut probe (strata at the quest's base, journal by `--ref`) over at least 64 seeds, k 0 and the other ks it covers, prints 0 "lost this group" and 0 FAIL lines; the same command at journal 804b671 fails (a fails-without job).
- A3 A journal-side test reproduces it without strata (a fault-position or power-cut case in journal's own suite) and fails at the mutant that removes the fix (a fails-without job at the mutant, judged by its FAIL lines, not mutants.py's exit code).
- A4 The suite, and strata's crash seeds 1-41 (plain) with this journal, pass.

## Contracts

Consumes journal's on-disk format and its ordering points (journal-record-order). Changes no
format; if the fix needs one, stop and tell the lead (a format change is the owner's).

## Decisions

- Classified release (D193: no lost data), by the lead.
- Starts after journal-recovery-sync lands (same file set).

## May land early

None.

## Tasks

- T1 Reproduce with the reviewer's probe, read the turn log at each cut point, find the gap (implementation, strong, high).

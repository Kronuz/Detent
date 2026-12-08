# consensus-journal-pin: journal

State: blocked on lead: journal main to take 804b671 (journal:10168c3 + faultlab 86f9ce0); then pin it and submit A1, A3
Quest: .campaign/detent/quests/consensus-journal-pin.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

A2 code done at consensus:7f54ad5 (test/driver_leave_test.cc only): each past_commit case now checks the
leave's state when its fault fires (artifacts left, renames, file syncs) against the step it names.
Positions at journal:10168c3: unlink = remove 2 (the first artifact; remove 1 is the first commit's),
unlinks' directory sync = sync_directory 4 (was 2: the first commit's ordering point now holds 2 and 3),
second commit's sync = sync 2, rename = replace 2. Mutants (branches in this repo, worktrees under
~/.scratch/detent/consensus-journal-pin): mutant/detent/consensus-journal-pin-sd (sd 4->3), -rm (remove 2->3).
Jobs use journal via --ref journal=../journal@10168c3 and -DFETCHCONTENT_SOURCE_DIR_JOURNAL (CMakeLists.txt is
not in my file set until consensus-transport-budgets lands). Untagged run 261208-025831-ea1d75 passed all cases
(3468 checks) at 7f54ad5.

## Next

1. Merged consensus main (b5c70f2) and pinned journal at 10168c3 (consensus:1073b54; CMakeLists.txt one line, as the lead's quest A1 requires although the file set lists the test only).
2. Submit A1 (grep job) and A3 (campaign verify: suite at the pin, plain, no --ref), then push the branch.

## Blocked on

The lead's message that journal main has 804b671 (full sha 804b671bed1e70bdd5b331c71c75c195f1e4b27a). Jobs 261208-080838-521835 and 261208-080840-6e0be1 (pin 10168c3) cancelled as superseded.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | <no evidence yet: pin moves to journal:804b671> |
| A2 | 261208-025831-ea1d75; fails without: 261208-030352-e8d889, 261208-030355-37419b |
| A3 | <no evidence yet> |

Mutants read whole (grep FAIL): sd (sync_directory 4 to 3) fails "the unlinks' directory sync: ... artifacts left 4 of 4, expected 0 left"; rm (remove 2 to 3) fails "an artifact's unlink: ... artifacts left 3 of 4, expected 4 left". Each fails on the value its mutant moves.

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

Lead's ruling: file set widened to test/driver_leave_test.cc and CMakeLists.txt (the journal pin is A1); the `after` on consensus-lazy-learner-rest is removed (parked after release, D193). The pin is the one-line CMakeLists change at consensus:1073b54.

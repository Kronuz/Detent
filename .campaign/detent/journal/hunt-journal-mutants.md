# hunt-journal-mutants: journal

State: waiting on jobs 261229-211413-06ab2a, 261229-211414-484284 (probes of the two surviving A3 mutants, queued)
Quest: .campaign/detent/quests/hunt-journal-mutants.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- journal:b36a8c4/5e0b74d: mutants.py exits 1 on kill, 0 survive, 2 hang, 126 no-apply/build-fail; test/mutants_apply_test.py + ctest journal_mutants_apply; 16 mutants repaired (see Rulings). Mutant commits at refs/mutants/hunt-journal-mutants/<name> (made by .scratch/mk.py from head).

## Next

1. Read probes 261229-211413-06ab2a and 261229-211414-484284 (see Survivors); retarget or report as above; resubmit only the changed A3 pair.
2. Fill Evidence from campaign brief; list each repaired mutant (file:line, why) in Result.

## Survivors (lead's msg: baf69c, 0c4d41)

- open-skips-mark (host.h open: `mark_lost(lost)` dropped), named test placement retention: SURVIVES. Probe 261229-205953-ff169d ran every journal_placement_test case (map, repartition_lost, repartition_damaged, damaged_absent, retention) at the mutant: all 0 failures. retention now tests a bounded group (the table keeps its bound); no placement case reads a lost id's table state after a retention. Probe 261229-211413-06ab2a runs the whole ctest at the mutant to find any test that kills it. If one does, retarget the mutant to it (test/mutants.py target+args) and resubmit its fails-without; if none, it is a real survivor: a test is owed (lost group's table entry must be `lost` after open, then survive retention), the lead decides. The mutant text is not weakened.
- update-keeps-change (host.h update(): failed-write restore dropped), named test host failed_close: SURVIVES because a close now goes through close_into_table (its own swap-back), not update(). Probe 261229-210004-3bcc1d: full host_test passes at the mutant; host_delete_test case `refused` FAILS at it ("only a closed or released group is deleted": delete_group's failed update leaves the deleted entry in memory). Probe 261229-211414-484284 runs `refused` at head: if it passes there, retarget the mutant to journal_host_delete_test refused (update test/mutants.py target+args, remake the ref with .scratch/mk.py, submit fails-without + head pair).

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

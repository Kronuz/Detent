# hunt-journal-mutants: journal

State: ready for review (open-skips-mark awaits the lead: see Blocked on)
Quest: .campaign/detent/quests/hunt-journal-mutants.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- journal:b36a8c4/5e0b74d: mutants.py exits 1 on kill, 0 survive, 2 hang, 126 no-apply/build-fail; test/mutants_apply_test.py + ctest journal_mutants_apply; 16 mutants repaired (see Rulings). Mutant commits at refs/mutants/hunt-journal-mutants/<name> (made by .scratch/mk.py from head).

## Next

Probe results: 261229-211413-06ab2a: at open-skips-mark only journal_mutants_apply fails (its own search text is gone); the other 178 tests pass, so ruling 1 applies: write the value test. 261229-211414-484284: `journal_host_delete_test refused` passes at head (45 checks, 0 failures), so ruling 2 applies: retarget update-keeps-change.

Lead's rulings (2026-12-29):
1. open-skips-mark: if probe 261229-211413-06ab2a (whole ctest at refs/mutants/hunt-journal-mutants/open-skips-mark) shows no test kills it, add a value test to test/placement_test.cc (in the file set): open a host over a log with a lost id and check by value that the table marks it lost (entry state lost) and that it stays so after retention; register it in the cases list; point the mutant's target+args in test/mutants.py at it. Never weaken the mutant.
2. update-keeps-change: if probe 261229-211414-484284 (`journal_host_delete_test refused` at head) passes, retarget the mutant to journal_host_delete_test / ["refused"] in test/mutants.py (the mutant fails it per probe 261229-210004-3bcc1d).
3. Remake the mutant refs with .scratch/mk.py (regenerate from the new head; the script lists the 16 names/targets, edit it for the changed targets), submit for each changed mutant a head job and a --fails-without --commit refs/mutants/hunt-journal-mutants/<name> job (--for A3; build dir .scratch/b-<target>), cancel superseded jobs, re-verify A5 (`campaign verify hunt-journal-mutants --for A5`) and the A1 job after the code commit.
4. Then paste `campaign brief`'s Evidence table, write the Result (each of the 16 repaired mutants with file:line and why, see test/mutants.py; the moves to host_table.h, the rewrites where the fault now lives), commit State ready to land, push both branches.

## Survivors (lead's msg: baf69c, 0c4d41)

- open-skips-mark (host.h open: `mark_lost(lost)` dropped), named test placement retention: SURVIVES. Probe 261229-205953-ff169d ran every journal_placement_test case (map, repartition_lost, repartition_damaged, damaged_absent, retention) at the mutant: all 0 failures. retention now tests a bounded group (the table keeps its bound); no placement case reads a lost id's table state after a retention. Probe 261229-211413-06ab2a runs the whole ctest at the mutant to find any test that kills it. If one does, retarget the mutant to it (test/mutants.py target+args) and resubmit its fails-without; if none, it is a real survivor: a test is owed (lost group's table entry must be `lost` after open, then survive retention), the lead decides. The mutant text is not weakened.
- update-keeps-change (host.h update(): failed-write restore dropped), named test host failed_close: SURVIVES because a close now goes through close_into_table (its own swap-back), not update(). Probe 261229-210004-3bcc1d: full host_test passes at the mutant; host_delete_test case `refused` FAILS at it ("only a closed or released group is deleted": delete_group's failed update leaves the deleted entry in memory). Probe 261229-211414-484284 runs `refused` at head: if it passes there, retarget the mutant to journal_host_delete_test refused (update test/mutants.py target+args, remake the ref with .scratch/mk.py, submit fails-without + head pair).

## Blocked on

Lead: open-skips-mark (host.h open: `mark_lost(lost)` dropped) is an EQUIVALENT mutant. Probe 261229-211413-06ab2a: no test in the whole ctest kills it. A value test (placement_test lost_retention, journal:db24b8a: a lost group stays lost and refused after retention) passes at the mutant too. Reason: every driver's start() calls settle_damage, which already marks recovered().lost before the open's own pass; replacing that pass's mark_lost with an abort-if-any-entry-not-lost left the whole ctest (247 tests, less remap/shared_store_tasks/mutants_apply) green. Options: (a) delete the redundant `mark_lost(lost)` at host.h open (outside my file set) and drop the mutant; (b) drop the mutant from test/mutants.py only. Recommend (a)+(b). lost_retention stays as coverage.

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

- update-keeps-change retargeted to journal_host_delete_test refused (probe 261229-211414-484284 passes at head); ref remade at d75c93f. mutants.cpython-315.pyc removed from the index (journal:5bc2e3f).

<Decisions inside the quest's scope, so the reviewer can check them.>

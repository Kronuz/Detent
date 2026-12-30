# hunt-journal-mutants: journal

State: ready to land (head 52adec5)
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

Nothing.

- open-skips-mark dropped: equivalent, settle_damage in every driver's start() marks the lost ids first (probe 261229-211413-06ab2a, the abort-if-not-lost run). The redundant host.h pass is the lead's hunt row. lost_retention stays.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261229-215612-73de71 |
| A2 | 261229-220735-77f416 |
| A3 | head 261229-215608-93752b; fails without: 261229-190807-f49648, 261229-190822-7e77f6, 261229-190832-5cd805, 261229-190840-23248c, 261229-190848-765a0e, 261229-190903-9fae6b, 261229-190911-c1543c, 261229-190919-e4779e, 261229-190926-4f35e9, 261229-190933-748fee, 261229-190940-076e8c, 261229-190947-662bf5, 261229-190954-427833, 261229-191003-987c68, 261229-215404-572ded (15 mutants plus the dropped open-skips-mark) |
| A4 | `test/mutants_apply_test.py` (ctest journal_mutants_apply; its failing run at a broken search text is in Result) |
| A5 | 261229-215612-73de71 |

Also examined: probes 261229-205953-ff169d, 261229-210004-3bcc1d, 261229-211413-06ab2a, 261229-211414-484284; 261229-191414-747384 and 261229-215425-89dc89 cancelled (superseded).

## Result

A4's failing run: at b4b6b4a (one search text broken) journal_mutants_apply fails naming it: job 261229-191618-06d46c.

Every mutant in test/mutants.py applies (ctest journal_mutants_apply) and is killed by its named test. Repaired, with where the fault now lives:
- wake-ignores-claim: include/journal/turn_driver.h:510, journal_driver_test cancel_races_barrier
- group-blind-names: include/journal/host_table.h:148 (moved from host.h), host_test reclaim_isolation
- reopen-from-log: include/journal/journal.h:703, host_test closed_reopen
- damaged-keeps-absent: include/journal/turn_log.h:801, placement_test damaged_absent
- close-forgets-first: include/journal/host.h:497, host_test failed_close
- update-keeps-change: include/journal/host.h:530 (failed update restore; a close no longer goes through update()), host_delete_test refused
- close-restores-open: include/journal/host.h:503, host_test close_in_doubt
- recover-twice-from-table: include/journal/journal.h:700, host_test second_recovery
- create-with-block: include/journal/host.h:289, host_test recreate
- split-keeps-parent: include/journal/host_table.h:291 (moved), host_test split_stale_node
- split-removes-early: include/journal/host.h:588, host_test split_crash
- missing-shard-stale: include/journal/host_table.h:298 (moved), host_test missing_shard
- close-keeps-opened: include/journal/host.h:507, host_test park_unheld
- open-record-before-table: include/journal/turn_log.h:67, lost_bound_test first_open
- shared-admit-after-reopen: include/journal/journal.h:705, host_test compat_shared_admit
Dropped: open-skips-mark, equivalent (settle_damage marks the lost ids first); placement_test lost_retention stays as coverage. The redundant host.h pass is the lead's hunt row.

## Rulings I made

- update-keeps-change retargeted to journal_host_delete_test refused (probe 261229-211414-484284 passes at head); ref remade at d75c93f. mutants.cpython-315.pyc removed from the index (journal:5bc2e3f).

<Decisions inside the quest's scope, so the reviewer can check them.>

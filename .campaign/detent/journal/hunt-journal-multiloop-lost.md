# hunt-journal-multiloop-lost: journal

State: waiting on jobs 270101-145920-cd7b75 270101-145923-056c3d 270101-145927-6b570d 270101-145931-2025d4
Quest: .campaign/detent/quests/hunt-journal-multiloop-lost.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- journal:4c7d35c adds placement_test case multi_loop_lost (4 loops, one victim group per loop, every segment holding a victim zeroed past 1 KiB, a fresh group per loop written 400 turns so retention recycles the damage, then two reopens checking by value that each id lost at the first open stays status lost and refused; 1084 checks) and mutant settle-skips-last-loop in test/mutants.py (settle_damage marks no id of the last loop when loops_ > 1, so the one-loop lost_retention cannot see it). First draft wrote through the tail groups of each loop; retention had forwarded a victim into the active segment, making a tail group lost, so the writers are fresh groups created after the first open. Head pass probe 270101-144957-a0f2fd.
- The new case is not in ctest: CMakeLists.txt line 90's case list is outside test/**; see Blocked on.

## Next

1. Lead: read the diff; decide the CMakeLists.txt registration (Blocked on); A3 CI run pending.

## Blocked on

CMakeLists.txt (outside the file set test/**): the suite only runs placement cases listed in its `foreach(c map repartition_lost ... lost_retention)` (line 90), so multi_loop_lost runs only by `journal_placement_test multi_loop_lost`, not in ctest. Recommendation: add `multi_loop_lost` to that list (one word), as a lead edit or by widening my file set; until then the proof is the named jobs.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 270101-144957-a0f2fd (multi_loop_lost passes at 4c7d35c, 1084 checks), 270101-145118-9bbd19 (mutants_apply_test: every mutant applies); fails without: 270101-145114-7f1803 (mutant settle-skips-last-loop: FAIL group 2 on loop 3 stays lost at restart 0; FAIL group 200002 on loop 3 stays lost; FAIL group 2 stays refused; only loop 3 fails) |
| A2 | 270101-145122-a1b548 (suite, 257/257 pass); diff vs main touches only test/placement_test.cc (one added function and list entry) and test/mutants.py (one added mutant) |
| A3 | CI on the pushed branch at 4c7d35c41564 (running when written) |

## Result

journal:4c7d35c adds placement_test case multi_loop_lost and mutant settle-skips-last-loop (test/placement_test.cc, test/mutants.py only). A 4-loop host where every loop loses a victim group (and the fillers sharing its zeroed segments): each id the first open finds lost stays lost and refused through two reopens after retention recycles the damage, ~1,000 value checks. The mutant marks no lost id of the last loop only when loops_ > 1; lost_retention (one loop) cannot kill it, multi_loop_lost does, by value, on loop 3 only. Left open: ctest does not run the case until CMakeLists.txt lists it (Blocked on).

## Rulings I made

One victim per loop (not the probe's two of four) so a mutant aimed at any single loop is killed. Writers after the first open are fresh groups created then, not the tail fillers: retention forwarded a victim's record into the active segment of loop 3, and zeroing it lost the tail group. The mutant is aimed at the last loop and gated on loops_ > 1, so it is the one the one-loop test cannot see.

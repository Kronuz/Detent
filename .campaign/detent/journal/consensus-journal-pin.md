# consensus-journal-pin: journal

State: waiting on jobs 261208-104814-c49dd9 261208-104816-651b5f 261208-104855-577d85 261208-104858-28dca5 261208-105909-dbcf0c 261208-105915-dfb1a4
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

## Diagnosis (A3 suite 261208-083023-654916 at consensus:bc31b81)

Both failures are tests that fault the journal's steps by position, same class as driver_leave_test; no consensus code changes.
- consensus_driver_close failed_close and second_driver: `add_fault({sync_directory})` meant "the close's directory sync after its renames". The close's table commit now makes ordering point 1 (sd), renames, ordering point 2 (sd), sync_directory (record-order.md "The delete's ordering points", T3), so "the next" hit ordering point 1, before the rename: the group was not closed after the power cut. Fixed: `{sync_directory, 3}` (consensus:07025a9).
- consensus_worker snapshot_publication_faults: FaultIO counts sync_directory; the install's calls were artifacts, generation, manifest publication (3; fault 2 = after the rename). The manifest's PublicationSteps now orders the pending manifest before its rename (O1: OrderFiles replaces Sync, one more sync_directory), so 4 calls: artifacts, generation, ordering point, publication (after the rename). Probed by printing the directory at each call: fault 0-2 old frontier, fault 3 renamed, fault 4 never fires. Fixed: loop to 4, new frontier at fault 3.
- Class (tests faulting by position/next directory sync): grepped add_fault, syncs_until_failure, fail_sync in test/: driver_leave_test (done, A2), the two above, worker_test checkpoint_faults (accepts both frontiers; passed at the pin), worker_test:2153 (next sync; passed). Worker test ran whole at the pin with this one failure.

## Diagnosis (consensus_completion_asio, suite 261208-091350-35ff52 and every CI platform at 07025a9)

The third condition fails: `reaped != native_completed + fallback_completed`. Values printed in-job
(patch ~/.scratch/detent/consensus-journal-pin/diag/print-timings.patch):
- at 07025a9 (journal 804b671), 261208-104339-ba4c46: original_drive count 1, max 165.8 ms; reaped 7,
  extension_reaped 1, failed 0; native_completed 3 + fallback_completed 5 = 8; fallback_extensions[12] = 1
  (kind 24, OrderFiles).
- at main b5c70f2 (journal a2f10bf), fresh checkout 261208-104558-0604e3: count 1, max 166.6 ms; reaped 8,
  extension_reaped 0; 3 + 5 = 8; passes.
Cause: journal 804b671's PublicationSteps replaces the manifest's Sync with OrderFiles (record-order.md O1).
OrderFiles is an additive kind (> Remove), which AsioCompletionDriver times in extension_submitted_to_reaped
by design (completion.h: legacy arrays keep their indices). The test sums only submitted_to_reaped, so the one
OrderFiles is timed but not counted. Totals reconcile (7 + 1 = 3 + 5): no completion or journal accounting bug;
the test's expectation. Fix (test/completion_asio_test.cc:316-319, outside my file set): also sum
extension_submitted_to_reaped into reaped; the check stays exact (every completed primitive timed once).
Job 261208-104342-d43ab2 (main, shared slot) is void: it rebuilt one object and printed 804b671's values, so the
slot did not run main's journal (possible tool issue: a --commit job in a quest slot; lead to judge).

consensus_mutant_a-follower-ignores-leadergone (macos-x86_64 CI only, run 48115782166): "build failed" in
43 s (others ~140 s; build.log not printed by tools/mutants.sh). Same mutant passed at 07025a9 on linux gcc,
clang, arm64 in that run, on this Intel macOS host in suite 261208-091350-35ff52 (144 s), and on every
platform at 7f54ad5 (run 48046038715). The mutant only edits core.h, which this quest does not touch: a CI
runner flake (compiler killed or out of resources), not the hunt list's transport flake; not new code.
Lead's ruling: recorded as a runner flake. Void job 261208-104342-d43ab2: the lead reported it to campaign-v3 as a slot bug (slot-pins); until it lands, jobs at other pins go --fresh. 261208-091354-2c5a9e (bc31b81, slot) is no longer credited; replaced by the two in-job reverts above.

## Next

1. Wait on the jobs at consensus:8b10980 (pushed; CI run 48134596059 queued); read the suite log whole; watch CI (gh run watch -i 120).

## Blocked on

None. The lead widened the set to test/completion_asio_test.cc; fix at consensus:8b10980 (sum
extension_submitted_to_reaped into reaped). Earlier: journal main took 804b671, pinned at consensus:bc31b81. Jobs 261208-080838-521835 and 261208-080840-6e0be1 (pin 10168c3) cancelled as superseded.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261208-105909-dbcf0c (pin grep at consensus:8b10980) |
| A2 | 261208-105915-dfb1a4 (plain leave test at 8b10980, real pin); fails without, mutated in-job by sed (sd 4 to 3, remove 2 to 3): 261208-091516-2a957b, 261208-091519-5795f3 |
| A3 | 261208-104814-c49dd9 (suite at consensus:8b10980, 60 min); fails without, each --fresh: 261208-104816-651b5f (asio test unfixed at 07025a9), 261208-104855-577d85 (close tests fault the next directory sync, reverted in-job at 8b10980), 261208-104858-28dca5 (worker install expects the new frontier at fault 2, reverted in-job). TSan and CI: run on the push of 8b10980 |

Mutants read whole (grep FAIL): sd (sync_directory 4 to 3) fails "the unlinks' directory sync: ... artifacts left 4 of 4, expected 0 left"; rm (remove 2 to 3) fails "an artifact's unlink: ... artifacts left 3 of 4, expected 4 left". Each fails on the value its mutant moves.

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

File set widened by the lead to driver_close_test.cc, worker_test.cc. A1/A2 evidence resubmitted fresh at consensus:07025a9 (the earlier jobs ran other code; `campaign job rerun` was denied to me and not worked around).

The first A3 suite 261208-083023-654916 (30 min, `campaign verify`) timed out at 102/207 and failed the two tests above; examined, superseded by the 60-minute plain suite. Positions only, no consensus code changed.

Lead's ruling: file set widened to test/driver_leave_test.cc and CMakeLists.txt (the journal pin is A1); the `after` on consensus-lazy-learner-rest is removed (parked after release, D193). The pin is the one-line CMakeLists change at consensus:1073b54.

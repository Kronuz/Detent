# authority-restart-wake-timeout review: correctness

Commit: 896e442e38e33d5ceb43d7ee1f151f020df85c3c
Verdict: CHANGES
Date: 2026-12-26

## Evidence I relied on

- 261226-003845-365631 (x52, 4 ways beside the authority suite, at 4d46a8cd, same test code as
  896e442e): 52 of 52 passed. Accepted for "the head passes on this host"; its log has no round lines
  (ctest without -V), so it says nothing about stalls.
- 261226-003825-2dc665 (mutant 53adf5f6, the old lower check): failed only on round 3's lower check,
  hook 262 ms, storage 106 ms, 156 ms stalled. That is a failure for the stall, not some other reason.
  By construction it is the complement of the head's round-3 precondition
  (`hook_ms < stop_storage_ms + 50`, test_restart_wake.cc:602), so it fails whenever that
  precondition holds.
- CI run 51910398953 on the branch: every job green (A3). Its logs carry no round lines either.

## What I checked myself

Scripts are in `.scratch/detent/review-authority-restart-wake-timeout-correctness/`. `probe.sh`
builds a copy of `$JOB_SRC` and leaves the slot untouched. `edit.py` adds a `REVIEW` line per round:
the owner's own syncs, stalls, and margin = storage - reached.

- 261226-030618-96d9a6, variant I: the head instrumented, 4 ways x 8 beside the authority suite.
  - 32 of 32 passed.
  - Round 3 margin was -1 to +2 ms with one stall each (125-160 ms).
  - Round 0 margin was +6 to +23 ms; that over-exclusion comes from the two blocks and predates this
    branch.
  - The owner's own syncs were 0 ms in all 128 stop windows, so a stall never hid storage the runtime
    counts in full.
  - Under load, no stall other than the blocks and the injection reached 5 ms.
- 261226-030618-96d9a6, variant S: round 3's posted 150 ms handler swapped for a 150 ms SIGSTOP of
  the whole process, a host-style stall.
  - 6 of 6 failed the new lower check, e.g. "published 86 ms of storage for 235 ms of syncs in its
    stop (0 ms more with the owner stalled)".
  - The probe recorded 0 stalls in every run.
- 261226-030620-428b7f, runtime mutants:
  - R1 (no sleep counted): fails rounds 0 and 3, 3 of 3.
  - R2 (the owner's own syncs not counted): caught by the start checks, 3 of 3.
  - R3 (each sleep counted to its due time minus 5 ms, a 50-70% undercount): passes run 2. That run
    had round 3 storage 20 ms against 65 ms reached (190 ms of syncs) and round 0 margin -47.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | The probe misses a stall of the whole process, such as a VM pause or the process descheduled with its threads. Its one post is pending for microseconds per 2 ms cycle (test_restart_wake.cc:212-224), and a stall that also stops the probe thread leaves no post late. A 150 ms SIGSTOP gives CI's shape (deficit about 150 ms) with 0 ms stalled, 6 of 6. The posted-handler injection is seen by construction, so it does not show the probe sees what CI saw. Whether the 53 and 55 ms deficits on macOS were per-thread stalls is unknown. | 261226-030618-96d9a6 S-1..6 | Measure the owner's lateness the way the runtime does. Use a self-rearming 2 ms `steady_timer` on the owner's io that records [expiry, ran] when it runs 5 ms or more late; a whole-process stall delays the owner's timer too. Test: round 3's stall as a 150 ms SIGSTOP of the process (probe S's edit) passes at the fix, and fails-without at 896e442e's posted probe. | stall accounting matches the runtime's slice rule | "" |
| F2 | yes | gap | this branch | D152: the injection weakens round 3's lower check. The 150 ms stall covers the 100 ms delayed journal sync before the stop, which round 3 was written to check. Round 3 now checks only 62-193 ms of its 187-347 ms of syncs, so the 50 ms tolerance spans most of it. Runtime mutant R3, with sleeps undercounted by more than half, passes 1 of 3 runs. Round 0's margin at R3 is -43 to -48, also inside 50 (round 0 is unchanged). | 261226-030620-428b7f R3-2; test_restart_wake.cc:315-319, 512-520 | Inject the stall where it does not take over storage a check already relies on. Either give it a sync of its own after round 3's delayed sync, or a round of its own, so that round 3 again checks its full delayed journal sync. Test: the R3 mutant (`std::min(now, due + slack)` changed to `due - 5ms`) as a fails-without that fails every run. | lower check sensitivity (D152) | "" |
| N1 | no | nit | this branch | With the old check, the lower check's message prints `reached_ms` as "of syncs" while it compares `hook_ms` ("106 ms of storage for 106 ms of syncs"). That is correct at the head, but the mutant's log reads as a non-failure. | 261226-003825-2dc665 log; test_restart_wake.cc:628-631 | Print both figures. | message | "" |
| N2 | no | gap | main | Nothing records stall figures on CI: ctest runs without -V, so a passing run's round lines are lost. CI's stall kind cannot be checked after the fact. | CI 51910398953 logs | Optional: print the round lines on failure only. Today they go to stdout and ctest drops them for passing tests. | observability | "" |

Notes, not blocking:

- Risk 2: the accounting is the runtime's rule to within -1..+2 ms for the injected stall (32 runs).
  A stall that starts while the owner sleeps is over-excluded by up to slice + slack = 12 ms each,
  the same as the blocks already were. Stalls inside the owner's own syncs would be over-excluded,
  but the run shows none in the stop window (own_sync 0, 128 windows). The over-exclusion is
  bounded per stall but has no cap on the number of stalls. On this host, under load, none reached
  5 ms.
- Risk 3, rest of it: the upper check, the cap and the wall check are unchanged (diff). The stop's
  own time now adds back storage before the stop less stalls (test_restart_wake.cc:586), which is
  correct but looser by the stall time measured before the stop.
- The start's lower check (test_restart_wake.cc:614) has no stall allowance. The start's syncs are
  the owner's own, counted in full, so it is likely not exposed; I did not probe it.

## Not run

- The old test from main against mutant R3. I argue it fails, since round 3 checked 187-347 ms of
  syncs without the stall, but no run shows it.
- A per-thread host stall (only the owner thread descheduled) measured on macOS CI hardware.
- The probe under Linux and FreeBSD, and under the io_uring pass.

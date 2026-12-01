# authority-restart-wake review: correctness

Commit: Detent:752f93973ee6 (code identical to 05c66182/05d23920; later commits are journal only)
Verdict: CHANGES
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- A2 261201-072459-23b5cb (20 of 20 at 05c66182) and its fails-without 261201-072503-e4543b (20 of 20
  failed at mutant 9cb5750f): the stop subtraction and round 2's delayed start work as built.
- A1 261201-073356-0c4dbc; suite 261201-073418-b24d0f (passed); CI 46678907416 at 05d23920
  (completed, success, every Linux job and macOS).
- Read whole: the quest file, the journal, `git diff main...752f9397` for service_runtime.cc, the
  test and docs/AUTHORITY_READINESS.md, and commit 05c66182.

## What I checked myself

Scripts: `.scratch/detent/review-authority-restart-wake-correctness/` (`patch.py` holds the named
mutants and test variants, `probe.sh RUNS "EDITS" ...` builds and runs each configuration). Rerun
on a fix with the same command lines as the jobs below.

- Q1, 261201-074442-7b08a9, config `S_START_SLEEP`: a 1500 ms owner sleep with no sync inside the
  `start_sync` window around `node.service(); node.start();` (service_runtime.cc:901-904). The test
  passed 5 of 5. The start published 1786-2259 ms of storage for 254-618 ms of journal syncs, and
  rounds 1 and 3 reported 1-7 ms of the start's own time.
- Q1, measured at the fix: the published start figure is 13-37 ms above the journal syncs on an
  idle host (23b5cb), and 30-144 ms above them under load (261201-074450-b4de0b, `T_HISTORY_LAG`
  config, which the start leaves alone: e.g. round 3 published 494 ms for 350 ms of syncs).
- Q2, 261201-074450-b4de0b: `T_HISTORY_LAG` delays history's first 5 syncs in each start of rounds
  1-3. At the fix, no history sync began inside any of 15 starts, and the test passed 5 of 5, with
  starts' own time between 2 and 13 ms. Mutant `S_START_WAITS_HISTORY` makes the start wait for
  history's write before it completes. Under the variant it failed 4 of 5 (starts of 1328-1784 ms
  of their own time). Under the shipped test it passed 3 of 5; its 2 failures came from the
  cross-check (445 ms published for 526 ms of syncs), not from the bound.
- Q3, by code: `original_drive` is timed by the driver around submit and poll
  (completion `asio_completion.h:284-340`), which is the same code for io_uring and fallback, so
  the published drive is backend-independent. The test pins fallback on Linux
  (test_restart_wake.cc:67-69).
- Q4, 261201-075724-f37a99: `T_SPANS` prints each stop's journal and history syncs, their union and
  the published deltas. In 20 runs (configs `T_SPANS` and `T_SPANS T_HISTORY_SLOW_STOP`), macOS
  stops issued 0 history syncs and published a history delta of 0, so there was no overlap, and the
  test passed 10 of 10. `S_STOP_SLEEP` adds a 230 ms owner sleep after the drain; the test caught
  it in 10 of 10 runs (0 of 5 passed in each config, stops 206-246 ms).
- 7b08a9's `T_SPANS` configs did not build. The fault was in my probe (a declaration order error)
  and is fixed and rerun as f37a99; it is not a finding.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | `start_io_drive_ns` is not storage time. It is the wall time of whole owner steps: node construction, history attach, create, every ready-loop `node.service(); dispatch(); take_network_actions()`, and `node.service(); node.start()` (service_runtime.cc:28-33, 857-904), plus the jobs' drive. It absorbs any CPU, blocking or sleep inside those steps. The test bounds the figure from below by the syncs and from above only by the wall (test_restart_wake.cc:320-325), so any owner time in a window is subtracted. A 1500 ms sleep passes 5 of 5. At main, the start subtracted only the jobs' drive (main's test, `start_ms = elapsed_ms - io_ms`), so the same sleep failed the 1 s bound. This narrows what the bound catches (D152). The accepted ruling covers recover()'s decode only. | 261201-074442-7b08a9 (`S_START_SLEEP`); 23b5cb and b4de0b show 13-144 ms of non-sync time in the figure at the fix | Publish only storage. Time the owner thread's sync calls where they are issued (or the narrow storage calls), plus recover's decode under its ruling, never `node.service`, `dispatch`, `take_network_actions` or `node.start` wholesale. In the test, bound the figure from above by the hook's syncs (plus the ruled decode and the 50 ms tolerance). Fails-without: `probe.sh 5 S_START_SLEEP` must fail at the fix. |
| F2 | yes | gap | On Linux the test now runs only `storage_backend = "fallback"` (test:67-69). At main, restart_wake ran the shipped default there, which is io_uring in CI: 280c275b's CI failure shows io_uring syncs bypassing the seam. The owner's start and stop wakes on io_uring completions now have no restart_wake bound, so the check is narrowed on the shipped Linux path. The io_uring figures are correct by construction (Q3), but nothing verifies them. | test:67-69; journal (CI 46667983789 at 280c275b) | Also run restart_wake on Linux with the default backend: check the start and stop bounds against the published figures, and keep the hook cross-check and the forced delays on fallback only (a second ctest entry, or a backend loop). CI's Linux jobs passing it is the test. |
| F3 | no | gap | Q2: excluding history from the start's figure and cross-check is a correct definition, not a loosening. A start that waited on history would count that wait as its own time, which makes the bound stricter. The probes confirm the start does not wait: 0 history syncs inside 15 starts, and the start stayed fast with history delayed. The shipped test does not pin this, though: it catches the start-waits-history mutant only 2 of 5, incidentally. Inside a `start_sync` window such a wait would also be absorbed (F1). | 261201-074450-b4de0b | Optional: delay history's syncs in one start round, as `T_HISTORY_LAG` does. |
| F4 | no | nit | Q4: the stop's figure sums the two queues' drives (service_runtime.cc:672-673; test `drive_ms`). Overlapping journal and history jobs would count twice and hide their overlap of owner time. No run reached it: macOS stops issue no history syncs (f37a99), and the `stop_io <= wall + 50` check turns any overlap above 50 ms red, not green. Separately, the journal drive alone exceeds the stop's wall by up to 29 ms (f37a99, 7b08a9). | 261201-075724-f37a99 | Optional: publish the time either queue had a job in flight during the drain (their union) instead of the sum. |
| F5 | no | nit | docs/AUTHORITY_READINESS.md says the owner steps counted are "before replay", then lists the format stamp, which is written after replay (service_runtime.cc:928-929). | doc diff | Reword. |

## Not run

- No Linux run of any probe, so F2's io_uring figures and Linux history overlap in stops (Q4)
  were not exercised. On Linux CI, 280c275b's round 0 stop did wait on a history job.
- I did not check what the post-drain snapshot reports for `ready` to an external health reader
  during shutdown (service_runtime.cc:2325-2326).
- No TSan or ASan; CI covers them.
- No 100-run soak; A2's 20 of 20 and CI stand for it.
- I ran as a subagent, not a session of my own, so no `claude -n` title applies.

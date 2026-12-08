# relay-pages-tsan-flake review: correctness

Commit: Detent:32d49124
Verdict: CHANGES
Date: 2026-12-07

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261207-144500-18ebd6 (contributor probe, 8 local TSan runs at Detent:9647ba98, 8 of 8 pass): at
  base 25 and head 39 the D6 choice is pages, 15,036 bytes sent against records 38,077 to 40,399.
  The data is deterministic, so CI has the same sizes, and that rules out "sizes chose records". The
  failure never reproduced. The runs were macOS AppleClang TSan, not linux-tsan.
- 261207-161029-dc8942: the new test prints `FAIL a delta waits for the build in flight at an
  older head` at Detent:1b9b79ed (fix missing).
- 261207-160415-aa32d0 and 261207-161055-395ba5 (check suite at Detent:32d49124): both FAIL at the
  fix, `test_relay_pages: check failed at line 504` (F1).

## What I checked myself

- The CI failures (linux-tsan jobs 142722917175 and 142838915269) and their failure-linux-tsan
  artifacts (events.jsonl), under `.scratch/detent/review-relay-pages-tsan-flake-correctness/`.
  Both show the same counters: cold boot at 25, builds 2, incremental 1, deltas 0, delta_records 1,
  agent page transfers unchanged at 1, final position 39. The 2,397,540 figure is the agent's
  "bytes to build" for the records it took, not the size of the answer. In run 46702316579 the agent
  built twice: 2,397,540 bytes, then 176,780 more, 194 ms later. So the relay answered records at an
  intermediate head and then at 39. That proves the relay passed through intermediate heads after
  SIGCONT, the precondition of the named cause. In run 46670171796 the records went straight to 39.
  The named cause fits both: a build in flight at an older head, records at the newer head, and the
  older build landing as the one incremental build.
- first-read-1ms's change to run_relay_pages.py: the `root()` parser was swapped for
  `table_entries`. No timing or semantic change. Confirmed, not the cause.
- The wake path: a landing sets `built`, `run()` collects and `revisit(now, landed)` re-answers
  parked polls (mirror_service.cc:473 and 337-373). A failed older build clears `building`
  (namespace_relay.cc:538), and the next poll builds at the head. Stop answers parked polls with 503
  and `relay.reset()` cancels the build. The fix also makes `delta()` wait the way `copy()` already
  does (`held.building.has_value()`, :585): one rule.
- Probe `probe.sh` with `probe_fn.cc` (same directory): it adds
  `review_head_moves_during_builds` to test_relay_pages, with a held runner and no timing. The head
  moves while every build is in flight, and the poll is revisited after each sync and each landing.
  Jobs 261207-161417-5c312c (fix) and 261207-161419-1a9030 (parent):

  | Writes per head move | Parent Detent:1b9b79ed | Fix Detent:32d49124 |
  |---|---|---|
  | 3000 keys (all) | records at the 1st move, builds 1 | records at the 2nd move, builds 3, base evicted (delta_records 0) |
  | 300 keys | records at the 1st move, builds 1 | records at the 7th move, builds 8, base evicted |
  | 30 keys | records at once (D6 rule 1) | records at once (D6 rule 1) |
  | 300 keys, build never lands | records at the 1st move | no answer in 80 moves |

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | `delta_waits_for_older_build` fails at the fix every run. Both builds rewrite all 3000 keys, so once the builds at h1 and h2 land, the cold base has left the page window (D7.3's byte bound) and the poll gets a Blocks records frame, not Pages (test_relay_pages.cc:504). The suite is red at Detent:32d49124, and dc8942's fails-without proves nothing while the test fails with the fix too. | 261207-160415-aa32d0, 261207-161055-395ba5, 261207-161417-5c312c (3000-key row) | A test that passes at the fix and still fails at Detent:1b9b79ed, with writes that keep the base in the window. Rerun the fails-without on it. |
| F2 | yes | gap | It is not shown that the fix makes the system run send pages when the race hits. In the unit model of the race, the extra build at the older head evicts the base, and the delta still goes as records, just later. The A2 x30 run does not force the race: 0 of 8 hits in 18ebd6. | F1; probe table rows 1-2 | A deterministic test in the system shape (a clustered partial rewrite, a build at an intermediate head, then the head): it must end in a pages delta at the fix and fail at the parent. Or show the window keeps base 25 after builds at an intermediate head and at 39. |
| F3 | no | defect (owner's call) | Latency for an agent behind. Before, a head move past the build in flight answered records at once. Now the delta waits a build per head move until the base leaves the window (2 builds for full rewrites, 8 for 10%, up to 64 for small ones), and it still answers records. A build that never lands holds every behind delta: each poll idles at its deadline. Today a build always lands or is cancelled at stop, so that case is not reached. | 261207-161417-5c312c vs 261207-161419-1a9030 | Options: (a) keep it; (b) wait for an older build only once per poll, then records; (c) keep the old rule and make the system test tolerate an intermediate head. |
| F4 | no | gap | A1 asks for a reproducing run. The cause rests on a unit reproduction plus the CI artifacts, which corroborate it (two-step records in run 46702316579, sizes ruled out). The lead should cite them in A1's row or accept the unit reproduction. | the artifacts above | Cite the artifacts in the A1 evidence row. |
| F5 | no | nit | The final check pins the frame's kind and `after` but not `to`. That `sent[0].to` is h2's head is shown only by `queued.size() == 1`. | test_relay_pages.cc:504 | Check `sent[0].to` against h2. |
| F6 | no | nit | `test_authority_restart_wake` timed out (60 s) in the same suite job. It is unrelated to this diff and has its own quest (authority-restart-wake-timeout). | 261207-161055-395ba5 | None here. |

## Not run

- linux-tsan or any Linux run. A2's 30 TSan system runs (603cf0, 178d28, d2c311) are still queued.
- Cancellation while a build is in flight at an older head, beyond reading the code (stop answers
  parked polls with 503 and `relay.reset()` cancels the build).
- Incarnation change while a build is in flight. I only read the code.

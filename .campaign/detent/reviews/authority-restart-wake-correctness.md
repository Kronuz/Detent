# authority-restart-wake review: correctness

Commit: Detent:6d3fdb8a21373e88c18461e9b846509df2eecf9c (later branch commits, to f6b96ff6, are journal only)
Verdict: APPROVE
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Round 3. This round re-reviews the whole storage-wait mechanism at 6d3fdb8a: `StorageWait`, its
events (owner sync, worker sync, sleep slice, resume, `await_history` and the snapshot), the sync
slots, the stop's baseline window (1f305e7b) and the pre-`started` selection (6d3fdb8a). R1 from
round 2 is closed: the 2 s owner block is the stop's own time (910011 below). R2 and R3 were
accepted by ruling. R4 is in the test (`io_native_submitted`). R5 is closed: the 4 x 25 exclusive
jobs passed 100 of 100 at 6d3fdb8a.

## Evidence I relied on

- A2 at 6d3fdb8a: x24 light 261201-191217-61691b passed 24 of 24, and the 4 x 25 exclusive jobs
  a04534, 0d1faa, 3f6c41 and b51e6c passed 25 each, 100 of 100.
- The fails-without for 6d3fdb8a's selection: 261201-191221-c34315 (mutant 9e77fd1a) failed 5 of 5.
  Each run failed round 3's lower check and stop bound, for example "published 378 ms of storage
  for 726 ms of syncs" and "stopped in 348 ms" for a 0 ms stop.
- The fails-without for 1f305e7b: e83ecb (mutant 6d174692, checks from `started`) failed 5 of 5.
- At 92e78ffb (the runtime is unchanged since): ffd191, fe45bc and ec0443 failed, and so did the
  reruns of (a), (b) and (c): 6cf1dc, 1e9670 and 640d15.
- Read whole: the quest file, the journal at f6b96ff6, the diffs of 92e78ffb, 1f305e7b and 6d3fdb8a,
  the runtime's `StorageWait`, `SyncSlot`, `time_sync`, `Runtime::sleep` and members, the whole test
  at 6d3fdb8a, and the lifecycle table in docs/AUTHORITY_READINESS.md.

## What I checked myself

Scripts are in `.scratch/detent/review-authority-restart-wake-correctness-r3/`. `patch_r3.py` holds
this round's runtime mutants. `run.sh PATCH RUNS EDIT` runs the shipped test at a mutant, and
`caught.sh` inverts it. `drive_block.sh` with `probe/` is round 2's probe with the test anchor
adapted to 6d3fdb8a. All jobs ran at 6d3fdb8a, light, 5 runs each.

- Q1, the accounting. A counted interval needs a sync in progress: `open_ns` is nonzero only while
  `syncing`, or while `asleep` with an awaited worker sync running, up to the slice's due time plus
  2 ms. So the figure never exceeds the union of the owner's syncs and the awaited syncs. The
  stop's own time is `wall - F_total + H_before`. With the cross-check `|F_total - H_total| <= 50`,
  that equals `wall - H_stop`, with any error up to 50 ms. Pre-stop syncs the figure missed (owner
  not asleep) are charged to the stop, never credited to it. Moving the window can credit the stop
  only when the runtime counts a pre-stop sync that the selection leaves out. That is history before
  `await_history`, and round 3 forces exactly that case:
  - 261201-193045-e77383, H_EARLY (`await_history()` at the start's completion): caught 5 of 5.
    Round 3 "published 707 ms of storage over 370 ms of syncs", own time -337 ms, over the cap.
    1f305e7b's all-syncs selection would add that history back and pass, so 6d3fdb8a's selection
    has a runtime-side purpose.
  - The runtime mutants against the moved windows of 6d3fdb8a's test, each caught 5 of 5:
    - 261201-193047-b2de74, S_STOP_SLEEP (230 ms after the drain): every round over the stop bound.
    - 261201-193049-b1124a, S_STOP_SLEEP_IN_FLIGHT (230 ms owner block in the drain): round 0 over
      the stop bound and the lower check.
    - 261201-193051-3ec805, S_SLEEP_PAST_JOB: rounds 0 and 3 over the bounds and the lower checks.
  - A regression the test misses: 261201-193029-0d4dcc, X_STOP_SYNCS (4 extra owner fsyncs of the
    journal directory at the stop's start). It passed 5 of 5, while every stop grew by about 1 s:
    rounds 1-3 took 1011-1019 ms of wall against about 1 ms at the head, and round 0 took
    1984-2743 ms. Storage that the stop should not need is published as storage. See R6.
- Q2, the fails-without jobs. c34315 and e83ecb each revert only the test's own window or selection,
  on the same runtime. They show that round 3's scenarios reach the changed lines, so neither check
  is vacuous: the history before the stop was 337-537 ms in every run, and the case is asserted to
  be at least 250 ms. They do not show that the new check catches a runtime regression. H_EARLY
  (e77383) does. See R7.
- Q3, 997b83 and its rerun at 6d3fdb8a, 261201-202854-910011. Lead job d13252 at 6d3fdb8a failed
  with exit 125 before any run: its test anchor `Service service(options(directory, backend));` no
  longer exists. With the anchor adapted, 910011 counted the 2 s block as the stop's own time in 5
  of 5 runs (own 2443-2494 ms, test blocks 451-464 ms). The shipped test then failed on the stop
  bound and the lower check. That is the behavior R1 asked for: a handler that holds the owner past
  a slice's allowance is its own time. The lower check fires because the syncs overlapped by the
  block go uncounted, which is the ruled attribution ("never storage").
- Q4, the slots. `SyncSlot` is a `Runtime` member declared before the queues and drivers, so it is
  released after their workers join. A throwing constructor unwinds through `Service::run` into
  `ready.set_exception`, so the 65th `Service` constructor throws the exact message, which
  `slot_limit` asserts. It also asserts that a destroyed service's slot serves the next start. Only
  the authority daemon builds one `authority::Service` per process (`main.cc:172`; the relay's
  `Service` is another type), so the limit binds only in tests. See R9 and R10.
- Whole mechanism: one event can make the slicing predicate and the counting predicate disagree.
  A journal-slot sync on a non-owner thread with `active == false` would count against an
  unsliced sleep, without the 12 ms per-slice bound. Every journal-slot sync runs inside a
  driven job (`active`) or on the owner (counted whole), so this is not reachable today. I did not
  probe it.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| R6 | no | gap | The test cannot see storage the stop should not need. Four extra awaited fsyncs added about 1 s to every stop and the test passed, so the stop's total storage has no bound at all. This follows from D152 (exclude the authority's own writes) and is not a window artifact. | 0d4dcc | Owner's call. (1) Keep it as ruled. (2) In hooked rounds 1-3, whose stops begin with storage idle and write nothing, bound the stop's sync count or its storage (for example, at most the group close's syncs). X_STOP_SYNCS is then the fails-without. |
| R7 | no | gap | The round's fails-without jobs (c34315 for 6d3fdb8a, e83ecb for 1f305e7b) are tests of the test: each reverts the test's own change on an unchanged runtime. The runtime-side guard for the pre-stop selection is H_EARLY, which no evidence job names. | c34315, e83ecb, e77383 | Name e77383 (or its equivalent, tagged `--for A2 --fails-without`) as the selection's runtime fails-without in the journal. |
| R8 | no | gap | The stop's own time absorbs the figure's pre-stop undercount, which is owner work during awaited pre-stop syncs. Round 3's stop takes 0-1 ms of wall and shows 6-16 ms of own time, all of it from before the stop. The error is conservative and, at 50 ms, the lower check trips first. Under load it is exposure to flakes, not a hidden regression. | 61691b round 3 lines; the 100 of 100 exclusive runs | None needed. Record it in the journal beside the round 3 scenario. |
| R9 | no | nit | The lifecycle row "Runtime destroyed ... a late sync through the slot is untimed" holds only while the slot is free. A reacquired slot would time a late sync into another service's wait. Nothing makes a sync after destruction today. | `service_runtime.cc` `SyncSlot`, doc table | Change it to "untimed, or timed into the slot's next holder", or leave it. |
| R10 | no | nit | The 65th service's refusal fails a start over a measurement facility. The alternative is degrading to an untimed (lower-bound) figure, as io_uring already does. It is clear, tested, and unreachable in the daemon. | `slot_limit`; `main.cc:172` | Owner's call: keep the refusal (as the design check ruled), or degrade with a health flag. |
| R11 | no | nit | Lead job d13252 (drive_block at 6d3fdb8a) failed with exit 125 on a stale test anchor and ran no test. It is root-caused, and 910011 (adapted anchor) replaces it. | d13252 log; 910011 | Cite 910011 in the journal; cancel or ignore d13252. |

Not findings, for the lead: verify 261201-191300-4cc875 failed 1 of 227 on `test_relay_service:784`
("relay C failed a sync on a source that refused", after a `/v2/history/file` 404). That is
quest relay-service-refused-sync-flake's known failure, and `test_authority_restart_wake` passed
in the same run. A3 still needs a green suite and CI at the landed commit. No Linux CI has run
since 92e78ffb (slots, io_uring lower bound, `slot_limit` under TSan and ASan).

## Not run

- Linux: every probe ran on macOS. The fallback and io_uring passes are CI's, and CI has not run
  at 92e78ffb or later.
- The 1f305e7b selection against H_EARLY (to show it passes) was argued from the arithmetic, not
  run.
- No probe of a sync through a released or reacquired slot (R9), or of the slicing and counting
  predicates disagreeing.
- No sanitizer runs locally.
- I ran as a subagent, not as a session of my own, so no `claude -n` title applies.

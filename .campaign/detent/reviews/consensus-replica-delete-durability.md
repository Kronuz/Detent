# consensus-replica-delete review: durability

Commit: consensus:026a97212eff27b6e33d25ac1fad0fc005fdb2ce
Verdict: CHANGES
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- A1 261201-051633-83e402 (log, snapshot, released, not_open, busy, in_doubt pass at 026a972) and
  its fails-without 261201-051643-43ea99 (leave-no-retry fails `busy`).
- A2 261201-051636-910a0f: one crash draw (seed 1) per cut, every mutation of the closed leave (21)
  and released leave (15), directory syncs included (faultfs counts them as mutations).
- A3 261201-052208-56278e and 261201-051639-3d0641 (leave-skips-delete fails `log`).
- journal:cf2bebb docs/mechanisms/host-delete.md and its own host_delete_test matrix for the host
  layer (floor `F`, finish-on-open); I did not rerun it.

## What I checked myself

Scripts in `.scratch/detent/review-consensus-replica-delete-durability/`: `run_probe.sh SET` builds
`probe.cc` (a copy of test/driver_leave_test.cc with its crash draw and main opened up, plus
`probe_cases.inc`) with the quest build's own compile and link lines and runs a probe set.

- Job 261201-053056-25a0b4 (`all`):
  - Crash matrix (risk 1): `crash` and `crash_released` under sector seeds 0..11, coin seeds 0..5,
    and the fixed picks names-all, names-durable, names-additions, epochs-none (durable sizes),
    epochs-all with current sizes: 46 sweeps, every cut whole-old or gone, 0 failures.
  - `rejoin_restart` (risk 2): leave of a closed and of a released group, rejoin under incarnation
    4, three more commits, then a clean restart and a power cut: recover restores no image of the
    old incarnation, applies exactly the leader's log, is a learner as 4 with 3 absent, never
    fences. 4 of 4 pass.
  - `waiting joiners` (risk 3): during a leave's EWOULDBLOCK wait, `open` throws logic_error,
    `create` fails `closed`, a `close` and a second `leave` join the wait and complete with it;
    the group is then deleted. Pass.
  - `waiting shutdown`: the waiting leave completes `task::cancelled`, nothing is deleted, the
    group stays whole across the turn and a restart, a later leave deletes it. One check failed:
    the stopped Driver still holds the row (F3).
  - `failed_driver`: a turn driver failing while leave waits gives `close_in_doubt`, a second
    leave the same with no disk mutation; the restart finds the group whole, it recovers every
    record and leaves. Pass.
  - `first_commit`: write ENOSPC, rename EIO before and after its effect, sync ENOSPC on step 2:
    the group is in doubt, restart finds it whole and it leaves. Pass (see F2 for the error type).
- Job 261201-054426-7c4b55 (`after_point`, after correcting my probe's assumption that every
  unlink fault lands in step 3: the first unlink and first rename belong to step 2's commit, and
  those two cases pass as in-doubt-then-whole): F1.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | `remove` maps every EIO to `close_in_doubt`, including failures after step 2's first commit (artifact unlink, step 3's directory sync, step 4's file sync, rename and directory sync). The group is then already deleted (`status` none), a repeated leave completes and `create` works, while `close_in_doubt` tells the host that every leave fails until it reopens (DRIVER.md:315) and DRIVER.md:318 says such a failure "fails with the IO error". 8 of 8 post-commit fault points reproduce it. | Job 261201-054426-7c4b55 (sync_directory #2, #3; sync #2; remove #2..#5; replace #2): `close_in_doubt`, status 0, repeated leave passes; driver.h:1174 | Classify by the host's state after the throw, not by errno: the group gone (`status(id) == none`) passes the IO error through (or completes, if the docs change to say so); only a group the host still keeps maps EIO to `close_in_doubt`. Test: a `driver_leave_test` case faulting `sync_directory` #2 (and one unlink in step 3) of a leave, asserting not `close_in_doubt`, status none, a repeated leave completes; it fails at 026a972. |
| F2 | no | gap | A first-commit failure with an errno other than EIO (ENOSPC at the shard write or sync) fails the leave with the raw `system_error` though the host now holds the group in doubt; only the next leave says `close_in_doubt`. The docs leave the first call's error unstated. | Job 261201-053056-25a0b4, `first_commit shard write ENOSPC` and `shard sync ENOSPC` | Fold into F1's state-based classification (the entry in doubt maps to `close_in_doubt` whatever the errno), or state the first call's error in DRIVER.md's Refusals. |
| F3 | no | nit | A shutdown while leave waits leaves a Worker-less row on the stopped Driver (`groups()` is 1, `open(id)` throws): the cancelled watch readies the row, but `loop()` returns at `if (!in_flight_) co_return;` before the next pump. Nothing is deleted and the next blocking entry's pump erases it, so no durability effect. Not checked whether `close` shares it. | Job 261201-053056-25a0b4, `waiting shutdown` ("no row is left: 1"); driver.h:641 | Pump once more before returning (or erase Worker-less closing rows in `shutdown`); the `waiting shutdown` probe is its test. |
| F4 | no | nit | A2 in the suite takes one crash draw per cut (`++n.crashes` from a fresh Node is always seed 1). The matrix above passes under 23 more draws and the fixed namespace and epoch extremes, so the claim holds; the suite would keep that only with a fixed-pick sweep. | `crash` in test/driver_leave_test.cc; job 261201-053056-25a0b4 | Optional: run `crash` once more under `name_pick::all` and `name_pick::durable`. |

Non-blocking notes, one line each:

- Rejoin safety rests on the leader refusing a reused incarnation (membership.h:128, `validate_change`) and on the host never creating under the left incarnation; the Driver cannot check the latter, and DRIVER.md says so (a premature leave "as a lost disk would").
- close and leave share `closing`/`close_step`; `close` never reaches `remove` (leaving is false for every close waiter), and leave runs the same drain and Store close or release before step 2; a close joined by a leave deletes, as the docs state.
- EWOULDBLOCK retry cannot spin: `watch` waits for `max(sequence, retired) + 1`, which is above every durable record and at or below the staged one; a failed turn ends it with EIO (`failed_driver`).

## Not run

- Sanitizers and Linux (CI 46654970160's).
- The journal's host_delete_test matrix, and a cut during the reopen that finishes a recorded delete (journal's `crash_finish`).
- A real fenced Worker leaving records staged (the suite's `busy` and my probes stage a record by hand).
- Two Drivers or Stores sharing a host loop (the EWOULDBLOCK hold path).
- Whether `close` leaves the same row after a shutdown (F3).

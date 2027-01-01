# hunt-restart-wake-timing review: correctness

Commit: ae4397ac
Verdict: CHANGES
Date: 2026-12-31

## Evidence I relied on

- A2 261231-185824-6281e7 (40 of 40 at Detent:4cf8e351, same test code as the head): the soak passes with the new windows.
- A1 261231-213124-2bb964 (head code plus `old-window-probe.patch`): 6 of 160 hooked rounds fail the replaced window's upper/cap at slack 64-99 ms while the union reads the storage (e.g. storage 113, old 26, union 113). This and E2 (261231-180659-d35e7a) show the upper and cap windows were wrong.
- A3 261231-212535-ac754f (mutant Detent:50efc776, owner's sync counted twice, plain build): every hooked round fails the start's upper (union window), cap (union window) and wall checks, e.g. round 0 270 ms of storage over 144-145 ms of syncs. The inflation classes are killed through the changed windows, not only through the unchanged wall check.
- The pre-fix soaks' logs (E1 261231-170407-2260d6, E2, 261231-185828-3ff2c8): no start lower-check failure ("N ms of storage for M ms of syncs in its start") in any of them; every failure was the upper or the cap.

## What I checked myself

Scripts under `.scratch/detent/review-hunt-restart-wake-timing-correctness/` (rerun: `build.sh PATCH DIR tsan|plain`, then `placement.sh` or `deflate.sh`).

- Placement, by code. Both clocks are `steady_clock` (tests/detent_authority/test_restart_wake.cc:78, src/detent_authority/service_internal.hh:15). `started` precedes the constructor (test_restart_wake.cc:545), `elapsed_ms` follows it, truncated down (test_restart_wake.cc:547). `run_began` is read on the owner (service_runtime.cc:704), after the spawn (service.cc:145); the start ends at the last `publish_health` before `ready.set_value()` (service_runtime.cc:1075-1076), which `future.get()` (service.cc:147) waits for. So `[run_began, run_began + start_ns]` lies in `[started, started + elapsed]` up to the 1 ms truncation of `elapsed_ms`. The start's first I/O (the parent fsync, the format check and stamp, the journal's open) is at service_runtime.cc:934-952, after `run_began`; the Service constructor syncs nothing before the spawn.
- P1, 261231-230226-469306 (`placement-probe.patch`: the runtime publishes `run_began`; the test prints, per start, how late the start began, the gap from its end to the constructor's return, awaited syncs before `run_began`, syncs over the exact start, the replaced lower window and the overlap; TSan beside 24 burners, 40 runs): built, still waiting for a strict slot when this review was written (CPU speed limit 56-60%). It measures what the code reading above says; it fails (a `restart wake: probe start:` line) if a start began before `started`, ended after `started + elapsed`, or an awaited sync preceded `run_began`. If it fails on a pre-run sync, F1 falls and the overlap is the correction.
- P2, 261231-230227-9d263a (`deflate-mutant.patch`: the owner's own syncs never count in StorageWait, the class "storage missing a sync the owner did"; plain build): the head's lower check (overlap window) fires in all 4 hooked rounds, e.g. round 0 20 ms of storage for 165 ms of syncs, round 2 0 ms for 1170 ms. The lower check still kills a full deflation at low slack.
- The lower windows compared over the probe logs (old `[started, started + start_wall]` against the overlap `[started + slack, started + start_wall]`): the overlap reads at most 7 ms less (A1 head probe, 160 rounds), 23 ms (E2) and 19 ms (3ff2c8). It is empty in 33, 21 and 37 of 160 rounds, all rounds 1 and 3 with `start_ns` 23-31 ms, where no window can fire a 50 ms lower check; no round with `start_ns` > 50 ms had an empty overlap.

Answers to the named risks:

1. Upper and cap: a correction. The old window `[started, started + start_wall]` left out syncs of a start that began late (E2, A1); the union is the smallest window that holds every placement, and the A3 mutant still fails both through it. Lower: a loosening. The old lower window was already sound: it ends at `started + start_wall <= run_began + start_ns`, the start's end, and the only time it adds outside the start is `[started, run_began)`, where no awaited sync runs (code above; P1 measures it). The overlap is a strict subset of it, so the check accepts figures the old one refused (up to 23 ms more missing syncs in the measured soaks), with no measured lower-check failure behind the change. See F1.
2. Empty overlap: 13-23% of hooked rounds, only short starts where the lower check cannot fire under any window; measured cost nil there, but the sound bound that keeps it meaningful is the replaced window itself (F1's fix).
3. Yes, by code (same clock, `started` before and `elapsed` after the constructor, the start's end before `ready`); P1 measures it.
4. The double-count mutant kills through the union (upper, cap). The storage-without-sync mutant (261231-185913-d8c9ac) moves no start figure and exercises no start check. No quest job exercised the lower check at all; P2 does (F2).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | The start's lower check moved from `[started, started + start_wall]` to the overlap `[started + slack, started + start_wall]` (test_restart_wake.cc:564-567, 745). The replaced window was not wrong: it holds only the start's syncs, since it ends no later than the start and no awaited sync precedes `run_began`. The overlap is a strict subset, so the check is weaker (D152), by up to 23 ms of syncs in the measured soaks and wholly when empty, and no lower-check failure motivated it. | code at service_runtime.cc:704, 934-952, 1075; probe logs of 261231-213124-2bb964, 261231-180659-d35e7a, 261231-185828-3ff2c8 (max old minus overlap 7, 23, 19 ms; 0 old lower failures) | Keep the upper and cap over the union; read the lower check over `[started, started + start_wall]` as before, and say in the comment why it is sound. Test: P2's mutant (owner syncs never counted) as a `--for A3 --fails-without` job. Option for the owner: keep the overlap for independence from where the runtime's first I/O sits, accepting the weaker check. | start figure vs syncs: windows | "" |
| F2 | no | gap | this branch | The lower check (the class "storage missing a sync the owner did") had no fails-without job: A3's mutant inflates, and d8c9ac's moves no start figure. | P2 261231-230227-9d263a kills it at head through the overlap | Tag P2's mutant as F1's fails-without. | start figure vs syncs: windows | "" |
| F3 | no | nit | this branch | docs/mechanisms/restart-wake.md says the lower check reads the overlap "that cannot blame the figure for the placement"; with F1 the doc's lower row and that paragraph change with it. | docs/mechanisms/restart-wake.md:13, 18, 29 | Update with F1. | docs | "" |

## Not run

- P1 261231-230226-469306 had not run when this was written: the lead reads its `P1:` lines (`placement.sh` prints the late/gap ranges and the count of placement or pre-run failures). A pass confirms F1; a pre-run-sync failure withdraws it.
- Linux (io_uring) placement: P1 is macOS TSan only; CI's linux legs cover the suite, not the placement probe.
- CI at the head (run 53066010119 for Detent:da8582fa; the status tool could not read GitHub at ae4397ac).

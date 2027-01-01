# hunt-journal-lost-once review: durability

Commit: journal:a7560c0c2d11e1444acc5a0f140a25a89adedb2c
Verdict: APPROVE
Date: 2027-01-01

## Evidence I relied on

- 270101-105047-b08e79: suite at journal:7fe4d0e, passed. a7560c0 only changes
  docs/mechanisms/lost-bound.md (`git diff 7fe4d0e a7560c0`), so it stands for the head's code.
- 270101-105034-82fe69 (lost_retention passes at head), 270101-105039-415c3c (fails-without at
  mutant open-skips-mark: "FAIL: the table still holds the group lost", exit 1, a value check at
  test/placement_test.cc:337), 270101-105043-30eeda (mutants_apply_test: every mutant applies).
- `git diff origin/main...a7560c0 -- test/` touches only test/mutants.py: the power-cut,
  lost-bound and reopen tests are unchanged (A2).

## What I checked myself

Scripts in `.scratch/detent/review-hunt-journal-lost-once-durability/`.

1. Risks 1 to 3 by reading. `TurnLog::start` calls `known.settle` first, unconditionally when set
   (include/journal/turn_log.h:67), before it writes the open record (:80). Both open paths set
   `settle = settle_damage` on every loop before starting drivers (include/journal/host.h:703,
   :711); `drivers_` is filled only in `start_drivers` (:773) and started only at :715, with the
   same `groups` that carry `settle`. So every driver, including one whose log recovers no group,
   runs `settle_damage` (mark_bounds, then mark_lost, then the artifact sweep) before its open
   record. A driver whose start throws fails the open before `started_`, where the dropped pass
   never ran either. The re-partition keeps its own `mark_lost` before its layout commit (:897)
   and then runs `settle_damage` per new driver. The dropped pass read the same `recovered()` and
   `bounded` after the settles had already run, so it could only re-mark ids already lost; the
   open's final `mark_bounds` + `keep` (:724) is unchanged and still runs after `started_`, where
   it clears superseded bounds. Damaged-shard ids are skipped by both `mark_bounds` and `mark_lost`
   (:810, :833), as before; orphans are forgotten, not marked, as before.
2. `dropped_pass_probe.py` + `run_probe.sh`, job 270101-111539-2fdf0e at a7560c0, passed: the whole
   suite (257 of 257) with the dropped pass re-derived after the final `mark_bounds`, aborting if
   it would mark any id or sweep any artifact. 139,383 opens checked, 1,163 with lost ids, 1,080
   with stored bounds; no abort.
3. `probe_is_live.sh`, job 270101-111556-9e9a20, passed: with settle_damage's `mark_lost` removed
   (the mutant's edit), the probe aborts in lost_retention ("dropped pass would mark 7"), so item
   2's probe is live.
4. The suite has no multi-loop open with lost ids (0 of item 2's opens).
   `multi_loop_probe.sh` + `multi_loop_case.cc`, job 270101-114742-e527ab, passed: a 4-loop host,
   victims in loops 1 and 3, every segment copy of their records zeroed past 1 KiB; two opens with
   162 lost ids and 5 stored bounds, no abort, both victims lost or bounded and refused at both
   opens (10 checks, 0 failures).
   Earlier runs of this probe failed: 270101-113551-931ac2 (my compile error),
   270101-114334-2fbcc3 (the flip made the victims bounded, not lost, so the case checked no lost
   id), and 270101-114449-d82dd7 (victims still stored). Root cause of the last one, with
   `multi_loop_diag.sh`: retention had forwarded each victim's record to segment 0xb, so zeroing
   only the first copy left the group whole. Job 270101-114603-9662c1 at head and job
   270101-114605-71bcbe at main 52adec5 give the same output (status stored, 1 record). That is a
   test artifact at both commits, not a defect.
5. Risk 4: the mutant's search text (test/mutants.py:55) occurs once in host.h, at
   settle_damage's tail (:801-803). That `mark_lost` is the one remaining mark on the open path.
   Repartition's `lost.erase(id);` stands on its own line and does not match.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| N1 | no | nit | this branch | docs/mechanisms/lost-bound.md:44 "the host marks nothing again" reads as if no table write follows the drivers' starts; the open's final `mark_bounds` still commits when it clears a bound a kept checkpoint supersedes (host.h:817-822). | host.h:724 | "the host marks no id lost again" | doc precision | "" |
| N2 | no | gap | main | No suite test opens a multi-loop host with lost ids (0 of 139,383 opens in 270101-111539-2fdf0e). The per-driver settle is covered only at one loop. This branch changes nothing there: 270101-114742-e527ab shows a 4-loop lost open correct at head. Hunt candidate: adopt `multi_loop_case.cc` (minus the probe) as a placement case. | 270101-111539-2fdf0e, 270101-114742-e527ab | a placement_test multi-loop lost case | lost marks per loop | "" |

## Not run

- CI (A3) at a7560c0: running when written; not re-checked here.
- No crash-cut run of my own: lost_bound_test first_open's cuts in the suite job cover the
  open's mutations, and the dropped pass made no mutation in any of item 2's opens, so removing it
  removes no cut point.
- The mutant not rerun at a7560c0: host.h and the test are unchanged since 7fe4d0e.

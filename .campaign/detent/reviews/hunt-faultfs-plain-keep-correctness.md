# hunt-faultfs-plain-keep review: correctness

Commit: 22bcb28
Verdict: CHANGES
Date: 2026-12-27

## Evidence I relied on

- 261227-000105-9e4853: faultlab suite at 22bcb28, 18 of 18 ctest pass (A3).
- 261227-000436-4b99ea: fails-without at mutant 2ecf8f3 (both halves reverted), the new test
  fails 24 of 24 at `model_test.cc:561`.

## What I checked myself

Scripts in `.scratch/detent/review-hunt-faultfs-plain-keep-correctness/` (`model.sh` + `probe.cc`,
`journal.sh`).

- 261227-002055-30c3aa: `probe.cc` built against faultlab 22bcb28 and main 0159c48. It records
  every crash outcome (per-sector bytes, 64 seeds x 5 policies) per path, then runs `model_test` at
  two half-mutants. Head is GREEN. Main is RED with 5 failures, all on the ordering-point path (F1).
  - Unchanged from main, as expected: keep with nothing staged in Linux full, macOS full and macOS
    plain (`o16` only); the non-keep fault after an ordering point (Linux full) and after
    `sync_data` (macOS plain). Each has an identical outcome set at both commits.
  - Risk 2, after a plain keep, with each later event before the crash: none, a successful sync
    (push), a successful sync_data (barrier), a second keep, a drop fault, kill, an ordering point,
    flush_device, a sync then flush_device, a rewrite of page 1 then a sync. No outcome holds `b`.
    flush_device collapses to the single outcome `a16`, so the dirty flag clears, and no stale or
    doubled staged entry shows. In the rewrite case, main produced `o8c8` (bytes written after the
    point survived without the point's own); head never does.
  - Risk 3, half-mutants: with only file.h reverted (`dirty = false`), the new test fails 24 of
    24. With only types.h reverted (no `base()`), it also fails 24 of 24, at `model_test.cc:561`.
    Each part of the fix has its own fails-without. The test checks bytes: the view before the
    crash, the size, each sector `a` or `o`, never `b`, and `v == a` when every epoch is whole.
- 261227-001251-24eaea / 261227-001252-4ddd68: journal d24d2f7's whole ctest (254 tests, including
  the record_order keep-fault cases in plain and full) with `FETCHCONTENT_SOURCE_DIR_FAULTLAB` at
  22bcb28 and at 0159c48. Both pass 254 of 254, so no journal verdict changes (risk 4).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | gap | this branch | The change is not limited to macOS plain mode. `order_files_and_directory` stages in every mode and platform (`file.h:182-197` via `io.h:153-166`), so `base()` and the new dirty rule also change Linux (full and plain) and macOS full whenever a keep fault follows an ordering point. At main, the ordered bytes `a` never survive there (`o16` only), even after a later successful fsync, which writes `o` durably. At head, `a16` and the a/o mixes are reachable, which is the correct outcome. But the CHANGELOG says "In macOS plain mode … Full mode is unchanged", which is false, and no test covers this path. | probe 261227-002055-30c3aa: 5 rows `linux full/linux plain/macos full: order, write, keep[, sync ok], crash` FAIL at main, pass at head | Correct the CHANGELOG entry: an ordering point's staged bytes in any mode and platform. Add a model_test case per path: Linux full keeps `a16` reachable after order, write b, keep, crash, and gives exactly `a16` after a later successful sync. It must fail at 0159c48, as the probe shows. | keep's baseline is the newest ordered bytes | "" |
| F2 | no | defect | main | A staged entry that differs from durable, behind a newest entry equal to durable, becomes unreachable after a failed sync. Sequence (macOS plain): x, sync_data, o, sync_data, failed sync, crash. Without the fault, `x` is reachable (epoch 0 whole, epoch 1 lost). After a keep or a drop fault it is not, because `dirty = staged.back() != durable` (`file.h:233`) and `drop_unstaged`'s `current != durable` (`types.h:212`) both test only the newest entry. Keep at main was worse (`dirty = false`). Hunt candidate. | probe 261227-002055-30c3aa, last three rows: x reachable yes / no / no, at both commits | `dirty = !staged.empty() \|\| current != durable` in both places, with a test that `x` stays reachable after each fault | a failed sync keeps every ordered epoch | "" |
| F3 | no | gap | this branch | A1 has no passing job tagged `--for A1` at 22bcb28; status shows A1 "pending" with only the fails-without. | `campaign status hunt-faultfs-plain-keep` | Tag a model_test (or suite) job at the head `--for A1` | evidence | "" |

## Not run

- consensus's crash suites against faultlab 22bcb28; only journal was A/B'd.
- Sanitizers and Linux (CI's). The probe models Linux through `sync_platform::linux_kernel` on
  macOS.
- Mapped-store (`unmapped`) sectors combined with a keep after a staged point.

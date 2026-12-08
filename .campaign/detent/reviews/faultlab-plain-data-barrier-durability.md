# faultlab-plain-data-barrier review: durability

Commit: 1e9cf69a58ba311347f85c0f9b6e309f480bfe9e
Verdict: APPROVE
Date: 2026-12-08

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261208-115708-9890b9 (model_test at 1e9cf69): "call_for and persists by value" and "macOS plain
  sync_data (F_BARRIERFSYNC)" both `ok`, log ends GREEN (0 failures).
- 261208-115710-0dff75 (A1 fails-without at mutant faultlab:52a288b1, call_for's data row back to
  fsync): FAIL lines at model_test.cc:455/456 (table) and :496/:497 (`!b || a`, `!c || (a && b)`),
  so the power-cut case fails because of the ordering, not just the table. The mutant changes only
  types.h; the barrier code stays but cannot be reached.
- 261208-115712-6dc76d (suite at 1e9cf69): 100% of 18 tests passed.

## What I checked myself

The scripts are in `.scratch/detent/review-faultlab-plain-data-barrier-durability/` (`run.sh`, `probe.cc`,
`consumer.sh`).

- Job 261208-120257-6f8720 (`run.sh`, passed): `probe.cc` is built three ways: against the head,
  against base faultlab:0d1d33d with every plain macOS `sync_data` followed by
  `order_files_and_directory({})` (the order site's mark), and against the unchanged base. Each build
  runs 400 random workloads (writes, sync, sync_data, order points, renames, directory syncs) in
  5 configurations, crashing each at 48 seeds. That gives 96,000 crash states, compared by hashing
  each file's names and bytes.
  1. The head matches base plus the order-site mark in 0 differing states. A plain `sync_data`
     closes an epoch exactly as `SyncSite::order` does, names included.
  2. The head matches the unchanged base in 0 differing states for macOS full, Linux full, Linux
     plain and other. This answers risk 4 by value. For macOS plain, 11,309 states differ, so the
     probe is sensitive.
  3. Property oracle on the head, in macOS plain mode, with append-only writes that each fill one
     sector with a unique letter. Across 38,400 crashes there are 0 cases where a later write
     survives without every write the barrier ordered. "Ordered" covers the barrier file's own
     earlier turns and every write another file pushed before the barrier. The test is not
     vacuous: in 7,071 barrier cases a later write survived. The same oracle on the base finds
     5,896 violations.
- Risk 2, `call_for` against completion's `sync_call` (completion:2d5217a,
  `include/completion/posix_sync.h:79-97`), compared value by value:
  1. macOS full: `full_fsync` at every site.
  2. macOS plain: `fsync` / `barrier_fsync` / `fsync` / `barrier_fsync` at file / data / directory /
     order.
  3. Linux: `fdatasync` at data, `fsync` at every other site.
  4. Other platforms: `fsync` at every site.

  All rows match. completion's `device` site has no row in faultlab, which models it as
  `io::flush_device`.
- Risk 4, code: strata never calls `set_flush_mode`, so it runs in full mode and is unchanged. The
  only new branch in the model (`file.h:212`) is taken only when the call is `barrier_fsync`, which
  happens only for macOS plain data. journal's plain-mode tests (store_found, host_delete,
  record_order, turn_log_power plain, sync_mode) are the only consumers whose behavior changes, as
  D198 intends.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| N1 | no | gap | A plain `sync_data` barrier orders the whole namespace log written before it, including renames whose directory was never synced. completion issues F_BARRIERFSYNC on the file alone, with no directory fsync. The model is right only if APFS's fsync commits pending metadata. This is the order site's existing behavior and D198 asks for "exactly as order"; journal orders its reclaim rename itself (D198). | `filesystem.h:321-326`; probe 6f8720 point 1 | Owner's call: keep it, or order only the names a plain directory sync pushed |
| N2 | no | gap | No test fails if `barrier()` drops its `order_pushed(epoch)` call. A pushed file written after its push and before the barrier would then lose a crash state that real hardware can reach. The order site shares this mechanism. | `filesystem.h:325`; model_test's power-cut case writes nothing between a push and a barrier | A case with a write between a push and a barrier |
| N3 | no | nit | `faultfs.h`'s header comment ("Plain and full syncs") still describes plain macOS syncs only as pushes and does not mention the `sync_data` barrier. | `include/faultlab/faultfs.h:27-31` | One clause |
| N4 | no | nit | Older bug, made easier to hit: when a fault fails `order_files_and_directory` before its effect and it staged no faultfs files, `drop_last_mark` pops the newest mark. A concurrent `sync_data` barrier may have taken that mark. | `io.h:153-176` | Pop its own epoch |
| N5 | no | nit | When a filesystem has no F_BARRIERFSYNC, completion falls back to F_FULLFSYNC. The model always models a barrier, which is the conservative choice. | `posix_sync.h:181-190` | None |

## Not run

- The journal consumer jobs at journal:125047b, built against faultlab head (261208-120318-eb4e6b)
  and against faultlab base (261208-120320-237ee1), were still queued when I wrote this, and I have
  not read them. They show whether journal's plain-mode tests still pass after the pin bump. The
  differential above already shows that full, Linux and other modes are unchanged by value.
- CI, sanitizers and Linux are left to CI. No hardware crash test of F_BARRIERFSYNC.
- This was a subagent, not a session of its own titled `detent · reviewer faultlab-plain-data-barrier durability`.

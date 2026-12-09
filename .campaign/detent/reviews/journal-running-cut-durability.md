# journal-running-cut review: durability

Commit: 811d0ceca984a292393db3eb291103f6b98f2b43
Verdict: APPROVE
Date: 2026-12-08

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Scope: only the delta journal:6aa7ec3..811d0ce (ca9d559, 811d0ce): CMakeLists.txt (completion
9289796, faultlab 1704d84), test/sync_mode_test.cc, test/completion_test.cc, plus CHANGELOG.md and
record-order.md text. `git diff 6aa7ec3 811d0ce -- include src` is empty. The earlier approval of
journal:6aa7ec3 stands for turn_log.h and the rest of include/ and src/, which this delta does
not touch.

## Evidence I relied on

- 261208-131816-6df97f: the suite at 811d0ce, 187 of 187, journal_completion and
  journal_sync_mode_{host,refusal,table} among them. I grepped the log: no FAIL line. The slot was
  stamped at ca9d559, so the build used the new pins.
- 261208-131818-42e0e8: journal_completion at the mutant journal:656a5b5 (an artifact read done
  with `read_at` outside the queue, artifact.h:371). I read the log whole: 2 FAIL, "actual payload
  verification uses exact reaped native read bytes without fallback" and then "invalid IO operation
  submission" (the exception that ends the run at 72 checks).
- 261208-131540-95db1a (completion 718aa37) and 261208-131528-34b23d (completion 2d5217a), both
  at journal ca9d559: the same 6 FAIL lines, `native=0 fallback=10`.
- 261208-134106-8409be (A2, strata running cut 64 seeds with journal 811d0ce and both pins: 0 FAIL
  lines, 0 lost), 261208-134101-a85219 (A3 at 811d0ce: 15,644 checks, 0 failures), and
  261208-125725-0099ec (A4, strata seeds 1-41 plain at journal ca9d559, whose include/src equal
  811d0ce's: 820 cases ok, 0 FAIL lines). I read each log whole.

## What I checked myself

Scripts in `.scratch/detent/review-journal-running-cut-durability/` (logs kept beside them):
`completion_attrib.sh` (completion_test with completion at `--ref completion=...`),
`counts_idle.sh` (patches `counts()` to require an idle queue and print its inputs) and
`kind_swap.sh` (mutant: run()'s turn barrier issues Sync in place of SyncData).

Q1, whether a check got weaker:
- Linux and FreeBSD: `kernel_file_io` is true off `__APPLE__`, and `counts()` returns the four raw
  fields. Every changed check reads the same fields as before (the byte counters now through `raw`
  or `metadata_stats`, which are the same `queue.stats()` values). The checks are unchanged there.
- sync_mode_test: `follows` returns before the plain branch off macOS (sync_mode_test.cc:216), so
  only macOS changes. A plain turn used to need `has(fsync)`, which completion 2d5217a (D198) makes
  false. It now needs exactly `{F_BARRIERFSYNC}`, independent of completion's own `sync_call` table,
  which the first check (line 214) already pins. A publication keeps `has(fsync)`. This is stronger.
- completion_test on macOS: completion:342e103 makes every primitive fallback, so the old checks
  cannot hold. `counts()` adds `native_submitted == 0` and reads Read, Write, Sync and SyncData
  (FreeBSD's native set, bsd_completion.h at 9289796) as native, so macOS now checks what FreeBSD
  checks. The by-kind counters are bumped at submission (completion.h:41-50), and SyncData's
  extension index (25 - 12 = 13 of 14) is mapped right in `issued()`.
- Queue bypass: the mutant job fails, and the byte checks (`file_read_bytes == 56`,
  `file_write_bytes == 150000 + 24 + 56`, the payload's read bytes) are raw on every platform. They
  catch a bypass of reads or writes on any path, whatever the relabel does. The mutant only
  exercises the artifact read path. The write paths rely on those raw byte checks, which the delta
  leaves as they were.
- The pending guess in `counts()`: 261208-135707-cf90d6 requires `pending == 0` at every call
  site. It passes, 384 checks and 0 failures, and every site prints `pending 0`, so the guess is
  never exercised.
- A different primitive: 261208-135711-b3383e (turn_driver.h:93, SyncData to Sync) passes
  completion_test (378 checks, 0 failures) and fails sync_mode host with 3 FAIL: "full turn barrier
  (run, native queue) [fsync F_FULLFSYNC]" and plain "[fsync]" twice. completion_test never told
  Sync from SyncData. On macOS before 342e103 both were fallback (only Read and Write were AIO), and
  on Linux both are native. The guard for this class is sync_mode_test, and it fires.

Q2, the pins: completion 70f2742..9289796 changes README, flush-mode.md and the cost probe
(test/sync_data_cost*), no header. faultlab 1e9cf69..1704d84 changes only CMakeLists.txt, behind
`FAULTLAB_REGENERATE_MEMORY_IO` (off). Both are ancestors of the new pins. The earlier review's
D198 probes ran at completion 70f2742 and faultlab 1e9cf69, so every header it relied on is
byte-identical at the pins. turn_log.h is unchanged.

Q3, attribution: 9ca83cc..718aa37 is 10 commits, and only 342e103 (bsd_completion.h) and 26d754e
(asio_completion.h, off: `COMPLETION_ASIO OFF`, and journal includes it nowhere) change a header.
I checked by run:
- 261208-135721-f92273: completion bdc77ba (342e103's parent, a child of 9ca83cc) at journal
  ca9d559 passes, 372 checks, 0 failures, `native=5 fallback=5`.
- 261208-135702-748e84: completion 342e103 itself shows the same 6 FAIL lines, `native=0
  fallback=10`.
The cause is 342e103, before D198. D198 (2d5217a) adds nothing to it.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| N1 | no | nit | On macOS the relabel moves one sync from fallback to native, so `actual_backend`'s `native_submitted >= 5` gains slack: bdc77ba counted 5 native (writes), and 811d0ce counts 6 (writes and a sync). This matches FreeBSD's meaning and loosens no check's text, but the lower bound now has one sync's slack on macOS. | 261208-135721-f92273, 261208-135707-cf90d6; completion_test.cc:174 | Optional: an exact per-kind count of Write in `actual_backend` |
| N2 | no | nit | `counts()` assumes that a primitive pending at a read is a file primitive. The probe shows that no site reads while busy, so `check(pending == 0)` would state the fact in place of the guess. | 261208-135707-cf90d6; completion_test.cc:73-77 | Optional: one line |

## Not run

- Linux and FreeBSD: completion_test and sync_mode_test there are CI's. I checked by reading that
  their expressions are unchanged, not by running them.
- I did not re-run the D198 power sweeps at 811d0ce: include/src and every pinned header equal what
  the earlier review and A2/A3/A4 ran.
- sync_mode_test's `recorded()`/`model()` switches leave SyncCall::syncfs and SyncSite::device
  unhandled (-Wswitch). Both enums are the same at 9ca83cc, so this predates the delta and is out of
  scope.

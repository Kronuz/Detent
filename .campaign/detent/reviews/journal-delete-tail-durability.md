# journal-delete-tail review: durability

Commit: journal:57dcb850090ee50dca1218d2996b36f424f3c38d
Verdict: APPROVE
Date: 2026-12-27

## Evidence I relied on

- Suite 261226-234645-1172eb at journal:57dcb85 (254/254, macOS, faultfs default model macOS full):
  every crash sweep (host_delete crash*, store_found power*, record_order *_full and *_plain,
  host split/close-in-doubt) passes at the head.
- CI run 52064709627 at 57dcb85, green: linux-x86_64 gcc and clang, linux-arm64-gcc, ASan/UBSan,
  TSan, FreeBSD, macOS x86_64 and arm64. On Linux faultfs's `host_platform` is `linux_kernel`
  (faultfs/types.h:68 at faultlab:0159c48), so the whole crash suite ran in the Linux model there.
- fails-without 261226-232350-fa0306 at mutant journal:07d39ae (the old double call restored):
  10 FAIL lines, all `flush_by_mode` count checks in the five non-flushing models; I read the log.
- Syscall trace 261226-224715-3739a8: in full mode the dropped ordering point and the remaining
  `sync_directory()` issue the same two syscalls on the same descriptor (`fsync(dir)`,
  `F_FULLFSYNC(dir)`), back to back.

## What I checked myself

Scripts in `.scratch/detent/review-journal-delete-tail-durability/` (`mutant.sh NAME`, run from
the journal checkout at 57dcb85; it patches, builds, runs the whole ctest and restores).

1. Risk 1, per platform (completion:202429c posix.h:270-301, posix_sync.h:101, ARCHITECTURE.md
   table). `syncs_need_device_flush()` is false everywhere but macOS plain. macOS full:
   `order_files_and_directory({})` = `fsync(dir)` + `F_FULLFSYNC` on the directory's device;
   `sync_directory()` = `fsync(dir)` + `F_FULLFSYNC` through `owner.lock` or the directory. Linux
   and FreeBSD: both are one `fsync(dir)` (the default `order_files_and_directory` is
   `sync_files_and_directory`, an empty batch plus `fsync(dir)`); neither issues `syncfs`, which
   only `flush_device` does. So where the call is dropped it was the same call as the
   `sync_directory()` right after it. That sync is the durability point the commit already
   claimed (the IO contract, io.h:305-310, promises the ordering point order only; durability
   comes from the next `sync_directory`). It returns only once the renames are durable, so
   nothing the caller issues later (removals, `flush_device` on founding, the next commit's
   writes) can overtake them. macOS plain keeps both calls (host.h:585, host_table.h:190).
2. Risk 2, Linux: the dropped call was one redundant `fsync(dir)`; no behavior changes there
   but one syscall. Its crash model is CI's run above, green at the head.
3. Risk 3, `replace_file` callers: only `Host::open` (host.h:705, founding the layout) and
   `repartition` (host.h:897). Neither needs the dropped call for file data: the dropped call
   had an empty file span, and the pre-rename `order_files_and_directory(files)` (host_table.h:188)
   still orders `layout.pending` and every earlier write, the new logs included, ahead of the
   rename. Checkpoints do not call `replace_file`.
4. Risk 4, can faultfs see the difference? Yes, in the direction that matters:
   - 261227-000607-d90000, mutant `no-dirsync` (the remaining `sync_directory()` dropped where
     `syncs_need_device_flush()` is false): 20 tests fail, 1256 FAIL lines. They include crash
     verdicts, not only counts: record_order close/commit_closes/park/layout_new/open_killed _full,
     host_delete_crash, store_found_power/_one/_cut, host_split_crash, host_close_in_doubt,
     placement remaps, and flush_by_mode's own power-cut read of `replace_file` (it throws "faultfs
     open: No such file or directory").
   - 261227-000608-e619d4, mutant `no-order` (the post-rename point dropped in plain mode too):
     7 tests fail, 587 FAIL lines, among them host_delete_crash_plain, crash_split_plain and
     record_order layout_new/layout_repartition/open_killed _plain.
   - The old double call (07d39ae) changes no crash verdict, as expected for a call that repeats
     the next one: faultfs's `order_files_and_directory` only stages marks, and its durable
     `sync_directory` settles them (faultfs/io.h:152-194). The count checks pin it instead.
5. Risk 5: the new checks pin values per mode. `flush_by_mode` expects exactly 3 or 2 directory
   calls per commit plus one for the artifacts, and 3 or 2 for `replace_file`, in all six models,
   and a durable-only power cut that keeps the replaced bytes. journal_sync_seam's failure at
   fa03f5b (3db59f) was the old pin of two ordering points per commit in faultfs's default (full)
   model, the behavior this quest changes on purpose; 57dcb85 is test-only and replaces it with
   exact per-mode values (host_table: 1 in macOS full, 2 in macOS plain). `CountingIO` forwards
   `syncs_need_device_flush()` (sync_seam_test.cc:87), so the counts follow the inner model. No
   check was loosened.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| D1 | no | nit | this branch | `commit_closes` derives its expected count from `io->syncs_need_device_flush()`, the condition the code itself tests, so on its own it cannot catch a wrong answer; host_table and flush_by_mode pin the per-mode values, so nothing is unpinned. | test/sync_seam_test.cc:149 | Optional: run commit_closes in both macOS models with literal 1 and 2, as host_table does. | commit ordering-point counts | "" |
| D2 | no | gap | main | In macOS full mode the commit's durability now rests on `sync_directory()` alone, which issues `F_FULLFSYNC` through `owner.lock` when one is held, not the directory descriptor. That `fsync(dir)` plus a device flush on another inode persists an APFS rename is completion's documented contract (ARCHITECTURE.md, posix.h:281-283) and every other durable step already relies on it; no run here can prove it without a power cut on real hardware. Not introduced: the old code claimed durability from the same call. | completion:202429c include/completion/posix.h:278-289 | None for this quest; a hunt row if the lead wants a hardware power-cut check of completion's directory sync. | full-mode directory durability | "" |

## Not run

- No power-cut test on real hardware; the crash claims rest on faultfs's models.
- Characterization probe 261227-000728-523b2d (strict, back-to-back `F_FULLFSYNC` of a
  directory with no write before them and after a rename, to see whether the second flush's
  cost is other writers on the shared device or work APFS leaves after the first). It informs D2
  only and decides nothing here; read it if D2 becomes a hunt row.
- The correctness lens and the A/B measurements (9a705b, f094d7) are not re-examined here.

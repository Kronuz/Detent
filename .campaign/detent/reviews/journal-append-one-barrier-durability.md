# journal-append-one-barrier review: durability

Commit: journal:8ceaeac6d5a22755b1acce84e429f0ad007c3942
Verdict: CHANGES
Date: 2026-12-14

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

This is a whole-mechanism re-review (V5, round 7) at D218: the append, the fence, the recovery and
the session's first append, every state and event. It supersedes the review at journal:3f38098.

The mechanism holds under every probe I ran; the one failing probe is faultfs's model (R14). The
commit cannot land because its own gate fails (R17): the owned recovery now calls
`IO::flush_device`, the test `MemoryIO` throws there, and `journal_journal` stops after 48 of its
167,123 checks, here and on all 7 CI legs that finished.

The earlier review's findings:

- R12 is closed. The first append after a reported tail syncs its cut before it writes
  (`journal.h:448-450`). R12's probe, unchanged, now returns the torn batch X in 0 of 600 power
  losses per row (at 3f38098: 62 full, 18 plain). Its cut point now falls before t-3's payload,
  though, so the real test is my sweep over every point of that append: X in 0 of 14,400.
- R13 is closed. The owned recovery ends on a device flush in every mode (`journal.h:356-363`).
  Without it, `owned_failed_barrier` plain fails 554 checks (0d9e95). 532 lose a batch the reopen
  returned. 22 bring the failed barrier's t-2 back, 18 of them in place of the acknowledged t-3.
  Every image R1 recovers comes back exactly after a power cut, in both modes (78b9b6).
- R15 is closed: `append.md:61-63` and `CHANGELOG.md:28` say "until the session's first append
  starts".
- R16 is documented (`append.md:146-150`, ruling 29), but not at the two statements it qualifies
  (R18).
- R14 stays open in faultlab (its hunt row). At this commit it fires on every draw of its
  10,000-byte plain rows, for a reason in the model (below).

The five risks:

1. **R12: no crash point returns the torn batch, whole or in part, in either mode.**
   `review5_reported_batch_sweep` cuts power before the first append and after each of its 5
   mutations (the truncate, its sync, the header, the payload, the barrier). It draws 600 crashes
   per point under the twelve draws in turn, with t-3 extending X's payload and not, in both
   modes. Of 14,400 power losses: X whole 0, any batch set other than {t-1, t-2} or
   {t-1, t-2, t-3} 0, a throw 0. t-3 appears only once both its writes are issued, and full mode
   keeps it in 600 of 600 once acknowledged. The reports match `append.md:131-138` row by row:
   - X's whole tail before the cut;
   - X's sectors or nothing, at sizes between, once the cut is made;
   - once its sync returned, {0, 0} in 600 of 600 in full mode, and in plain mode X's tail or
     nothing (the cut ordered, not persisted);
   - once t-3's writes began, t-3's header and sectors or zeros, and in plain mode also X's tail
     with nothing of t-3.

   The suite's `owned_first_append` (75,328 checks, 4,800 power cuts per mode, aa9403) fails
   1,408 checks at mutant `cut-skips-sync` (6fe99c). Among them, X comes back whole 26 times in
   full mode and 34 in plain, all with t-3 extending X. That is R12's fails-without.
2. **R13: a failed barrier's batch no longer comes back in place of later acknowledged ones, and
   every batch a recovery returns survives a later power cut, in both modes.** At head (aa9403),
   `owned_failed_barrier` passes 62,716 checks and `owned_returned_durable` 4,508.
   `recover-skips-flush` fails 554 checks of `owned_failed_barrier` plain (0d9e95), split as
   above. My round-6 probes, narrowed to D218 (plain mode must now keep exactly what the reopen
   returned), pass with 0 failures (495f9c):
   - `review3_first_append_fails`: 14,862 checks, 74 kill points, 2,664 cuts per mode;
   - `review2_recovery_barrier_fails`: 444;
   - `review2_fence_fails`: 280;
   - `review_recrash`: 328,322.

   `review6_returned_exact` (78b9b6) reruns `owned_returned_durable`'s 88 images per mode with 36
   cuts each, and requires R2 to equal R1, not merely to extend it. Of 3,168 cuts per mode, 0
   differ, and the report never changes. So a batch R1 did not return, such as one a fence cut,
   does not come back either (R19).
3. **The V5 table is complete for the question it answers.** `owned_first_append`
   (`record_order_test.cc:863-995`) crosses:
   - R1's outcome: X reported, or no tail;
   - t-3's relation: extends X's payload, or not;
   - every mutation of the first append;
   - killed, a full-mode power cut, a plain-mode power cut.

   The killed cells check batches and report by value. The power cells check by value the
   batches (R1's, or with t-3 once written, never X), the bytes past R1's batches sector by sector,
   full mode's acknowledged t-3, and an append after. Two cells are looser (R20): the report is
   checked only before the cut, and at kill 2 (cut synced, t-3 unwritten) the bytes check also
   admits t-3's sectors, which cannot exist yet. The rows the table leaves out cannot resurrect a
   batch:
   - a tail with no verifying header has nothing to complete;
   - damage confined to the last batch reads as X (D213), the same mechanism;
   - R16's kept-clean tail changes only the report.
4. **Both failures fail closed, and the report survives wherever the file still holds the tail.**
   - The recovery's flush or directory sync failing (`journal.h:366`):
     `review5_recovery_flush_fails`, 1,126 checks, 0 failures. Each of `flush_device` and
     `sync_directory` fails before or after its effect, on the torn image and on a kept-clean t-2.
     The open throws EIO, returns nothing, fences, truncates nothing and leaves the bytes as they
     were. A power loss then recovers {t-1, t-2} and the same {1024, 1} from the torn image. From
     the kept-clean image it recovers {t-1, t-2} in full mode, and {t-1} or {t-1, t-2} in plain
     mode (the failed open returned nothing). The same-boot recovery returns and reports by value,
     and what it returns survives a further cut.
   - The cut or its sync failing (`journal.h:449`): `review5_cut_fails_paths`, 1,102 checks, 0
     failures. Four paths (`Store::append`, `Store::begin_append`, `Journal::append_batch`,
     `Journal::begin_append`) each take five rules: the truncate fails before or after its effect;
     its sync drops the bytes, keeps the pages clean, or runs and then fails. Each throws EIO and
     fences before any write. A later append is refused without a mutation. A power loss right
     after recovers {t-1, t-2}. The same-boot recovery reports the tail when the cut was undone
     and nothing when it took effect (D216 accepts that loss once the first append made its cut).
     A power loss after that recovery's append keeps the append, or in plain mode exactly that
     recovery's batches.
5. **The docs state what the code guarantees, except R18.** `append.md:95`, `ARCHITECTURE.md:22-23`
   and `CHANGELOG.md:12-14` now scope plain mode to "what the session's recovery returned and a
   prefix of the batches acknowledged since", which D218 makes true (risk 2). No unscoped "prefix
   survives" claim is left. Of the other hits in `docs/`, `ARCHITECTURE.md` and `CHANGELOG.md`,
   `append.md:199` is scoped the same way, `append.md:238` describes `owned_append`'s own sweep,
   and the rest are the turn log's statements about groups (`sync-mode.md`, `record-order.md`,
   `recovery-sync.md`, `lost-bound.md`, `turn-seal.md`). `append.md:131-138` matches the sweep
   cell by cell.

## Evidence I relied on

I read each log whole and grepped FAIL.

- 261214-133659-aa9403, the sweeps at head: exit 0, 0 FAIL lines. Checks per case:
  - `owned_append` 1,926;
  - `owned_tail` 228;
  - `owned_killed_report` 752;
  - `owned_first_append` 75,328 (4,800 power cuts per mode);
  - `owned_failed_barrier` 62,716;
  - `owned_recovery_fails` 700;
  - `owned_returned_durable` 4,508 (88 images, 1,056 cuts per mode);
  - `owned_fence_paths` 346;
  - `served_owned` 2,880.
- The fails-without jobs fail at the code they claim:
  - 6fe99c (R12, `cut-skips-sync`): 1,408, X whole among them;
  - 0d9e95 (R13, `recover-skips-flush`): 554;
  - 0015f2 (D217): 48;
  - 8cfb3e (D216): 69;
  - d786c2 (R6): 336;
  - d9bc56 (R1): 27;
  - 99286c (A3, `append-second-barrier`): 34.
- All 13 mutants are KILLED:
  - the 11 of round 6: c36283, adb50c, adbde7, 902645, a590a1, 79db07, 86285f, 1a3c65, a8321d,
    0b3a2f, 18bc6b;
  - the two new ones: 763c46, `cut-skips-sync`, with 814 failures; 327dc2,
    `recover-skips-flush`, with 554.
- A3, 261214-133700-edcf33: 118 checks, 0 failures.
- The gate 261214-133747-dbc632 and the suite 261214-133742-43f1c3 fail (R17).
- CI run 49399182575: R17. All 7 finished legs fail `journal_journal` alone, with
  "FAIL: unused": asan-ubsan, tsan, freebsd-x86_64, linux-x86_64-clang, linux-x86_64-gcc,
  linux-arm64-gcc and macos-x86_64. Every other test passes there.

## What I checked myself

The scripts are in `.scratch/detent/review-journal-append-one-barrier-durability-r4/`:

- `probe.sh` splices four files into a Release copy of `test/record_order_test.cc`:
  - `carried.inc`: my earlier rounds' probes (`review_recrash`, `review2_*`), narrowed to D218;
  - `review3.inc`: round 6's, adapted (the cut's sync is now sync 1);
  - `review4.inc`: R12's probe, unchanged;
  - `review5.inc`: new.

  It then rebuilds against a faultlab copy with R14's correction and runs
  `review3_plain_staged_keep` there.
- `probe6.sh` splices `review6.inc`.
- `memoryio.sh` builds `journal_journal_test` three times: as is, with `MemoryIO::flush_device` as
  a crash point that changes nothing, and with it empty.

The jobs:

- 261214-141205-495f9c (`probe.sh`) exited 1 with 48 FAIL lines, all in
  `review3_plain_staged_keep`'s plain 10,000-byte rows. That is R14: with the corrected model, in
  the same job, it passes 416 checks with 0 failures. Every other case has 0 failures:
  - `review_recrash` 328,322;
  - `review2_killed_report` 170. Killed after 0 to 4 of the first append's 5 mutations, the next
    recovery reports {1024, 1}, {0, 0}, {0, 0}, {24, 1}, {0, 0}: D216's accepted loss once the
    cut is made;
  - `review2_recovery_barrier_fails` 444;
  - `review2_fence_fails` 280;
  - `review3_first_append_fails` 14,862;
  - `review3_enospc` 218;
  - `review3_report_lost_pages` 58. This is R16: R2 reports {24, 1}, and after a power cut the next
    reports {24, 0}, in 24 of 24 draws, both modes;
  - `review4_reported_batch_returns` 3,616;
  - `review5_reported_batch_sweep` 3,386;
  - `review5_recovery_flush_fails` 1,126;
  - `review5_cut_fails_paths` 1,102.
- 261214-141720-78b9b6 (`probe6.sh`): exit 0, 12,956 checks, 0 failures.
- 261214-141914-83e4d5 (`memoryio.sh`): exit 0.
  - As is: 48 checks, 1 failure ("unused").
  - As a crash point: 167,123 checks, 0 failures.
  - Empty: 167,083 checks, 0 failures.

  Its first run, 261214-141206-13c698, failed both fixes in `store_posix` with "create_directory:
  No such file or directory". That was my harness. It ran the binary where no `.scratch` exists,
  and `journal_store_test.cc:368` creates its directory there non-recursively.
  `journal_test.cc:689` runs `store_posix()` before `posix()`, which would create `.scratch`. The
  rerun gives each run a `.scratch`. This is not a code finding.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| R17 | yes | defect | **The gate fails: `journal_journal` runs 48 of its 167,123 checks.** The owned recovery calls `IO::flush_device` (`journal.h:363`), and the harness's `MemoryIO::flush_device` throws `std::logic_error("unused")` (`test/journal_support.h:183`). `journal_test.cc:689-690` runs every case in one try block. The first owned recovery on `MemoryIO` throws, and the block records 1 failure and skips the rest. So the append, recovery, corruption, store and POSIX cases there did not run at this commit. | dbc632: 48 journal checks, 1 failure. 43f1c3: 1 of 203 tests failed. CI 49399182575: 7 of 7 finished legs fail `journal_journal` alone ("FAIL: unused"). 83e4d5: as is, 48 checks and 1 failure; with the fix, 167,123 checks and 0 failures. | Make `MemoryIO::flush_device` a crash point that changes nothing (`model_.before(); model_.after();`; 83e4d5 passes it). An empty override passes too (167,083 checks). The gate at 8ceaeac is the fails-without. Rerun the gate and CI. |
| R14 | no | defect | **faultfs's `keep` in macOS plain mode loses pages earlier barriers sent** (faultlab b3f1388; carried from round 6). At this commit `review3_plain_staged_keep` fails 24 of 24 power losses per 10,000-byte plain row (at 3f38098, 9 of 24). Even the crash that keeps every ordering point reads A's header as zeros, consistent with the recovery's device flush now settling the bytes `keep` substituted. Not a journal defect. | 495f9c: 48 FAIL lines; with `keep` measured against the newest staged bytes, 416 checks and 0 failures in the same job. | In faultlab, as in round 6; `review3_plain_staged_keep` is the fails-without. Then add the case to the suite. |
| R18 | no | nit | **Step 4 (`append.md:61-63`) and `CHANGELOG.md:28` still say every recovery until the first append starts reports the same tail.** Two exceptions are missing. R16 (a power cut, the tail on pages kept clean) is stated only at `append.md:146-150`. A checkpoint published before any append ends the report with the old generation; `append.md:123` says only that nothing is left to cut. | 495f9c, `review3_report_lost_pages`: {24, 1}, then {24, 0}; `journal.h:483`. | Name both exceptions at those two lines, or point to "The first append". |
| R19 | no | gap | **`owned_returned_durable` checks only that R1's batches are a prefix of R2's** (`record_order_test.cc:1230`). Equality holds, and it would also catch a batch R1 did not return coming back. | 78b9b6: 3,168 cuts per mode; R2 equals R1 in every one, and so does the report. | Check `kept == returned` and the report. |
| R20 | no | gap | **`owned_first_append`'s power cells check the report only before the cut** (`record_order_test.cc:945`). At kill 2 (cut synced, t-3 unwritten), the bytes check also admits t-3's sectors. | 495f9c: the per-point report histogram; full mode at kill 2 is {0, 0} in 600 of 600. | Pin the report per point, or derive it from the bytes past R1's batches. Expect nothing past them at kill 2 in full mode. |
| R21 | no | gap | **The suite fails the cut only through `Journal::append_batch`, and never fails the truncate after its effect** (`record_order_test.cc:964-968`). | 495f9c, `review5_cut_fails_paths`: four paths, five rules, 1,102 checks, 0 failures. | Move the paths and the rule into the suite. |
| R22 | no | nit | **The recovery's device flush runs in every mode** (ruling 26). Full mode pays a second `F_FULLFSYNC` per open. Linux pays a `syncfs`, which writes back the whole filesystem on each owned open. From Linux 5.8 it also returns the filesystem's writeback errors recorded since its descriptor opened, so another file's error fails the open closed. Durability is unaffected: `SyncData` already persists there. Neither cost is measured (ruling 26; A4 not rerun, ruling 28). | `journal.h:363`; ruling 26. | The lead's call: keep it (`Store::found` does the same), or add a mode query to completion so that only macOS plain flushes. Measure an open of many groups first. |

## Not run

- CI's macos-arm64 leg was still pending when I wrote this.
- Real devices. The whole-sector assumption and every barrier outcome are faultfs's.
- Linux's `syncfs` error path (R22). It is from `syncfs`'s documented semantics and ruling 26, not
  completion's code or a run that injects an unrelated writeback error.
- faultlab's R14 correction, upstream or in the suite. It ran only as a patched copy in 495f9c.
- The cost of the extra flush, and A4 (cost is not this lens).
- This review ran as a subagent, not in a session titled `detent · reviewer
  journal-append-one-barrier durability`.

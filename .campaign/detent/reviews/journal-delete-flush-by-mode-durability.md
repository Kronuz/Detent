# journal-delete-flush-by-mode review: durability

Commit: 3b56cc735caf
Verdict: CHANGES
Date: 2026-12-26

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

The durability of the change is sound (risks 1-3 answered, no defect). The one blocking row is A1's
cost claim (risk 4), which holds at the median only; a lead ruling on the metric closes it.

## Evidence I relied on

- 261226-192624-131730 (A2): 10/10 journal_host_delete cases at the head, including `crash` (full,
  late kinds from cut 0), `crash_plain`, `crash_split_plain`, `crash_finish*`, `flush_by_mode`.
- 261226-192627-962cb4 (A2 fails-without): mutant `delete-no-plain-flush` killed; read whole, the
  failures are "plain, closed, mate closed late" cuts 1-21 (c's shard torn), as claimed.
- 261226-192632-fff70f: suite, 254/254 passed.
- CI run 52037952720 at the head: every Linux, FreeBSD and macos-x86_64 job green; macos-arm64
  still running when I read it.
- 261226-194312-68574e (exclusive A1 row) and 261226-194959-609f73 (tail probe, head against head
  with the flush), read round by round.

## What I checked myself

Scripts under `.scratch/detent/review-journal-delete-flush-by-mode-durability/`.

- Probe 261226-195609-9505bb (`sweep.sh`): host_delete_test patched by env to sweep faultfs's
  Linux plain (`crash`, `crash_finish`, every kind, late kinds from cut 0), macOS full explicitly,
  and `crash_split_plain` in macOS full and Linux plain (with the macOS plain control): 0 failures
  in every variant (3304, 23919, 3304, 414, 414, 434 checks). The split's full and Linux runs
  have 25 mutations against plain's 26: the no-flush path is the one swept. (261226-195532-37efd2
  is the same probe with a broken patch-count guard: it exited at "probe: unpatched" before any
  test ran.)
- Risk 1, by reading: completion posix_sync.h:82 makes every macOS full site F_FULLFSYNC, and
  sync-mode.md's table makes a full `sync_directory` a directory fsync then F_FULLFSYNC on
  owner.lock, the same device-level call as `flush_device` (F_FULLFSYNC through owner.lock or the
  directory). In full mode the late close's commit (and a mate's) has already ended in that call
  before `delete_group` starts. The flush was a duplicate of it. On Linux (posix_sync.h:92) every
  file, directory and order site is fsync or fdatasync. `delete_group` refuses staged or in-flight
  records (host.h:360), so nothing it depends on is unsynced. The failed-flush path cannot occur
  where no flush is made, and `failed_flush` now runs in plain (host_delete_test.cc:693).
- Risk 2: every `flush_device` override in journal, completion:202429c and faultlab:0159c48.
  Forwarding: PrefixIO host.h:83, host_support.h:101, sync_seam_test.cc:87,
  turn_log_power_test.cc:214, completion create_into_test.cc:93 and image_close_test.cc:109,
  faultlab io.h:210 and recorder.h:205. The rest either throw or are no-ops (completion's
  allocation, dir_lock, dir_trust, map, owner_lock, seam_support and sync_seam tests, and journal
  inventory_test.cc:51 and journal_support.h:183), or wrap without forwarding and answer the
  default true (journal_reopen_test.cc:126). No override answers false except by forwarding a
  PosixIO or faultfs answer.
- Risk 3: faultlab filesystem.h:200 `!persists(call_at(file))` against completion posix_sync.h:101
  `macos && plain`. Both are checked for all six mode and platform pairs, in faultlab's
  model_test and in journal sync_mode_test.cc:359-367, and `flush_by_mode` counts zero flushes on
  the same `fl::io` Node the crash sweeps use (host_delete_test.cc:63, :126).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| D1 | yes | gap | this branch | A1 "full-mode deletes cost what they did before" holds at the median only. Exclusive row: head median of run medians 109.4 vs pre 108.0 (A/A band 2.0 ms) is inside the band. Head means 115.9-121.5 (median 118.8) vs pre 107.8-109.5 (band 1.7) are +10.1 ms (+9%), outside it. Head p90 is 130.9-153.1 vs pre 110.1-112.8, +20 to +40 ms. Measured by the mean, the head removes about 10 ms of power-atomic's 20 (pa means 128.4-128.8), not the 93% the journal states. The tail is bimodal (about one delete in five at about 150 ms). The flush did not trade it away: in 609f73 the head's mean beats the head with the flush in all 6 paired rounds, by 17-37 ms. pa's own tail is tight (p90 about 4 ms over its median), so the source is unexplained. | 261226-194312-68574e; 261226-194959-609f73 | Either (a) the lead rules A1 is measured at the median and host-delete.md "Cost" records the mean and p90 beside it with 68574e, or (b) root-cause the tail (per-delete timings, head against pre, which syscall carries the extra ~40 ms) | A1 cost claim | "" |
| N1 | no | nit | this branch | The strict-level A1 numbers are a measurement defect, not the code. The 150.2 and 160.2 ms medians of 150ee9 do not recur: under exclusive the same binary gives 107.3-114.9 (68574e). 609f73, strict too, logs "strict drains: no core split here", and the same binary's medians swing from 105.2 to 145.0 within one job. The bench is IO-bound, and a strict hold does not keep the disk to itself. Cite 68574e, not 150ee9, as A1's row. | 261226-193554-150ee9, 261226-194959-609f73 log | Evidence row names only the exclusive job | measurement level | "" |
| N2 | no | gap | this branch | `crash_split_plain` sweeps only macOS plain. The full-mode and Linux split, which now make no flush, are not suite cases. My probe ran them clean. | 261226-195609-9505bb; host_delete_test.cc:526 | Optional: run the split in full mode too (about 0.4 s) | sweep coverage | "" |
| N3 | no | nit | main | faultfs's Linux `flush_device` makes durable only what was pushed (nothing on Linux). It does not model syncfs writing back never-synced dirty pages, so no crash test could catch a reliance on that writeback. That Linux is sound rests on every write the delete depends on being synced at its own site, which holds by reading (host.h:360 refuses unsettled records; commits are ordered). | faultlab crash-model.md "Device flush" | None needed now; a hunt row if a later caller leans on `flush_device` for unsynced bytes | model fidelity | "" |
| N4 | no | nit | this branch | Wrappers that answer the default true are safe and only keep the cost. Journal's journal_reopen_test.cc:126 MeteredIO does not forward, and nothing deletes through it. strata's production wrappers include/strata/core/counted_io.hh:203 and include/strata/group/install.hh:222 do not forward either, so a full-mode host behind them keeps the ~18 ms flush. | file:line | Forwarding in strata is that repository's follow-up, not this quest's | wrapper forwarding | "" |
| N5 | no | nit | this branch | faultlab recorder.h:205 answers with real_'s mode while the shadow's mode is set apart: recorder_test.cc:168 makes it macOS plain whenever the real IO is plain. On a Linux host, real plain answers false, so the shadow sees a macOS-plain delete without its flush. That errs pessimistic (false crash failures, never a missed one). | faultlab recorder.h:205, recorder_test.cc:168 | Optional: answer `real || shadow` | wrapper forwarding | "" |

## Not run

- No probe of the tail's cause (D1): no per-delete histogram, no syscall timing.
- macos-arm64 CI was still running when I read the run; I did not wait for it.
- No real power-loss test on hardware; the soundness claims rest on faultfs and on reading
  completion's call table.
- Store::found's founding flush (host.h:576, :585) is outside the quest; the journal records it
  as a follow-up.

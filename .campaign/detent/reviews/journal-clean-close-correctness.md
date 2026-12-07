# journal-clean-close review: correctness

Commit: journal:881e0c187182f04b0fee885fa9fd2981435ab69f
Verdict: CHANGES
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- Suite 261201-144905-56cdaa, ASan+UBSan 261201-144857-b98fe5, TSan 261201-144901-064539, targeted
  Debug 261201-144950-b66f9f (28/28): all pass at 881e0c1.
- The 11 mutants (c79dde, 84807b, 507301, c50f14, 72bfad, 500c7c, 7e3f51, 264792, cef08e, b399f3,
  614c44): I read each log. Each fails on the check its mutants.py entry names
  (restore-refuses-superseded through the mutant's own "unaligned sequence" Corruption in
  closed_recovery, which is the refusal it reinstates). park-takes-staged and delete-keeps-staged
  also end in `map::at: key not found`, the same root as F2.
- CRC fixture: journal_fixture compares every manifest, generation, batch and artifact CRC with
  the bitwise reference (crc_fixture_test.cc:206-231), and journal-0000000000000001 (the byte-table
  file) is byte-identical to main. The regenerated files therefore still prove CRC-32C
  compatibility; the manifest now ends `00000000` + CRC (closed length 0, KRNZJMC2).

## What I checked myself

Scripts: `.scratch/detent/review-journal-clean-close-correctness/` (run.sh, run2.sh; each builds
its probe in Debug in a --fresh checkout).

- 261201-150307-e5ccb1 (passes, 0 failures):
  - crash_matrix: every op of commit_closes (write, sync incl. Linux `keep`, sync_directory,
    create, replace, remove), occurrences 1-6, before and after, 4 seeds, 4 staged groups over 3
    slots (two share one), with and without a later commit of the slot after a failure, then a
    power cut: 672 runs, 304 failed commits, every group recovers whole (closed with the record's
    hard state, or open with its ballot); a commit_closes that returned recovers all closed;
    36 runs mixed across shards, never within a group. Q1 holds for faults in the commit itself.
  - limits: 64 opaque bytes with NUL and 0xff round-trip through the table, a deferred close, and
    the log's restaged record after a kill; 65 bytes is `std::invalid_argument` now and deferred,
    nothing staged, the Store usable; an empty closed state over a batch is refused deferred.
  - decoder: crafted records: closed length 65, 2^32-1, and a length disagreeing with the record
    are Corruption; sequence past base with no closed state is Corruption; with 64 bytes it
    recovers (sequence 2, closed byte for byte).
  - owned_max: an owned journal with 8 dependencies writes a 336-byte manifest and recovers.
  - native_sync (macOS PosixIO, full mode, syscalls counted through replace_sync_calls):
    commit_closes over 16 staged closes: 17 fsync, 2 F_FULLFSYNC; 16 closes now: 32 fsync,
    32 F_FULLFSYNC.
- 261201-150521-0fc65f (fails, 3 checks): staged_then_now and settle_mark_eio, F1 and F2.

Code read for Q2: owned bound at journal.h:263-267 (open), :535/:540 (reclaim buffer and
`manifest.pending-` extent), :133 (append_footprint); shared bound only in decode_manifest (:705),
reached by restore_checkpoint for table and log records. Park copies the log's record bytes,
delete clears the manifest; neither decodes one. No reader is on the wrong bound.
Q3: Host::commit (host.h:518-535) syncs every `.pending` shard in one sync_files, renames, then
syncs the directory once; the directory sync follows the file syncs on every platform.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | A failed commit_closes can leave a staged group closed in memory, not in doubt, while the disk holds it open. close_into_table (host.h:451-457) mutates each entry (settle_mark's stat, state, base, manifest) before the `try` that restores them, so a throw on a later record leaves the earlier ones closed, uncommitted, holdable. With an EIO from the stat of the second group's artifact, group a is `closed`, `in_doubt` 0; a new Store on it recovers from the uncommitted entry and its next append is refused ("reuses a sequence its group's closed incarnation retired"); the next commit of a's slot then writes the close the failed call never made durable. Contradicts A3's "a failed commit_closes leaves each entry open, in doubt". The loop predates the quest (park shares it), but commit_closes makes it the shutdown path for every staged group. | 261201-150521-0fc65f settle_mark_eio | Do every fallible step (settle_mark, `at`) inside the restoring `try`, or compute the new entries before mutating any. Test: a host case that fails the stat of the second staged group's artifact and checks both entries open and in doubt, plus a mutant that moves the loop back out. |
| F2 | yes | defect | The staged window has no rule for a close made now of a staged group, and commit_closes trusts the entry is still resident and open. `Host::close_group` is public with `Close` (journal:close). Staging a and b deferred, then closing b now, leaves b staged; commit_closes then throws `std::out_of_range` (`map::at`) from close_into_table, after clearing every staged close and after a's entry was set closed in memory (not in doubt, disk open). The same unchecked path takes a group lost by `Host::lose` after staging (host.h:152-159 withdraws nothing) and closes a lost entry; ruling 5 holds for Store users only. | 261201-150521-0fc65f staged_then_now; host.h:297-317, :452 | close_group(Close::now) withdraws a staged close (as hold and delete do), and commit_closes skips a group whose entry is not resident, open and not in doubt. Add both events to clean-close.md's table. Test: staged_then_now as a host case (b withdrawn, a closed, nothing thrown) and a mutant dropping the withdraw. |
| N1 | no | nit | A4 holds at the seam (one sync_files call) and on macOS (2 F_FULLFSYNC against 32). Linux's native path is one fsync per touched shard file plus one for the directory: 17 against 32 for 16 closes in distinct slots, not 1. clean-close.md's wording ("one sync call over the touched shard files") is accurate; claims elsewhere should not say "one fsync". | 261201-150307-e5ccb1 native_sync; completion posix_sync.h files_sync | None needed; say so where the saving is quoted. |
| N2 | no | nit | A Store recovered from a superseding close, with no new batch, cannot close with no `closed` argument (logic_error, the group is released) although its frontier carries the closed state the record would hold. Owner's call: keep it (the consumer always passes its hard state), or test `frontier_.closed` too. | 261201-150307-e5ccb1 reclose_carried; journal.h:366 | Optional. |
| N3 | no | nit | crc_fixture_test.cc header says the journal fixture was "written with the byte-table CRC"; only journal-0000000000000001 was, the manifest, generation and artifacts now come from the current code (the bitwise oracle still checks them all). | crc_fixture_test.cc:23-27 | Reword. |
| N4 | no | gap | staged_crash prints how many groups recovered closed but asserts nothing about it, and faults only the first occurrence of each op; the probe's matrix covers both. | host_test.cc staged_crash | Assert closed > 0 and open > 0; fault the 2nd rename. |
| N5 | no | gap | A5's artifact row (docs/mechanisms/clean-close.md, which exists) is not in the journal's Evidence table yet. | `campaign status journal-clean-close` | Paste the row. |

## Not run

Linux (native fsync counts were read from completion's code, not run); CI at 881e0c1 (running
when I read it); a fuzz run of the KRNZJMC decoder; the consumer side (consensus's later-wins merge
and its append_footprint pack). This review ran as a subagent of the lead's session, not a
session titled `detent · reviewer journal-clean-close correctness`.

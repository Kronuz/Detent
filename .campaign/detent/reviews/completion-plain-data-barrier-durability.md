# completion-plain-data-barrier review: durability

Commit: 2d5217a762483c1dbde73cf9f60c148898a03432
Verdict: CHANGES
Date: 2026-12-08

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261208-115420-76b2c2 (the suite at 2d5217a): **failed**, exit 8. 27 of 28 pass;
  `completion_mutants_anchors` fails with `f1: anchor occurs 0 times in include/completion/posix_sync.h`
  (R1). Every sync test passes in it: `completion_sync_calls`, `completion_sync_primitives`,
  `completion_sync_seam`, `completion_sync_data`.
- 261208-115412-1576bb (A1 fails-without, mutant completion:b05b2e2, whose only change against the
  head is the macOS plain data row back to `fsync`): exit 1 with exactly
  `FAIL sync_call(data, plain, macos) is fsync, want barrier_fsync`. The table test kills the
  mutant on the row the quest changes, by value.
- 261208-115410-2482bc (A1 at head) and 261208-115418-0270c1 (A3 cost) were queued when I wrote
  this; A1 at head is also shown by the suite job's `completion_sync_primitives` pass.

## What I checked myself

Scripts under `.scratch/detent/review-completion-plain-data-barrier-durability/`.

- Risk 1 (what the barrier orders). `sync_call`'s diff is one cell: macOS, plain, `data`:
  `fsync` to `barrier_fsync` (posix_sync.h:85). `SyncCalls::barrier` is `F_BARRIERFSYNC`, which
  `fcntl(2)` documents as `fsync` plus a drive barrier: the turn's data reaches the drive as with
  `fsync`, and on the drive's queue everything before it persists before anything after it, on
  that device, every file of it. That is what journal's rule 6 and the manifest rule assume for a
  turn log, one file on one device (journal-running-cut record-order.md, L1). It gives no
  persistence (no cache flush) and no order across devices; flush-mode.md and CHANGELOG say both.
  No caller loses anything: the old call was a bare `fsync`, the barrier is that and more, and its
  fallback (`F_FULLFSYNC`) is stronger still. Callers in plain mode that need persistence already
  call `flush_device` (strata's found) or run full mode.
- Risk 2 (every site). macOS has one path for a data sync: `PosixFile::sync_data` ->
  `file_sync(fd, calls_, SyncSite::data)` (posix_file.h:167) -> `sync_call` -> `SyncCalls::issue`
  -> `barrier`. `SyncData` runs `IO::sync_data_files` (operation.h:156-160), whose only definition
  loops `File::sync_data` (io.h:291; `PosixIO` does not override it); macOS has no native sync
  queue (native_completion.h selects io_uring on Linux, AIO on FreeBSD), so the queue worker,
  `drive_synchronously` and the inline paths all reach `File::sync_data`. A file keeps its own
  mode in another backend's batch, so a plain file's `sync_data` is a barrier wherever it runs.
  Failure: `barrier` retries `EINTR`, falls back to `F_FULLFSYNC` on `ENOTSUP`, `EOPNOTSUPP`,
  `ENOTTY`, and returns any other errno (EIO, ENOSPC, EINVAL) to `file_sync`, which throws "durably
  sync journal data" with it: a failed barrier is never retried as a weaker call and never passes
  silently. `errno_rule` checks each of those three transitions for `sync_data` by value (passes in
  the suite job). `EINVAL` failing rather than falling back is the existing ordering point's rule
  (commit-barriers.md, "EINVAL does not count as unsupported"), so a filesystem answering `EINVAL`
  already fails a plain journal at its first ordering point; this change adds no failure class to
  the journal.
- Risk 3 (the table test). `table_rows` lists all 30 cells (3 platforms x 2 modes x 5 sites) by
  value against `sync_call` with a FAIL line per wrong cell; the enums have exactly those members
  (posix_sync.h:62-66). Its 29 unchanged cells equal the old predicate's values. The mutant job
  above fails on the one cell.
- Risk 4 (other modes and platforms). The only code change is that cell; the rest of the
  posix_sync.h diff is comments. Full mode returns before the site switch; Linux and `other` never
  reach the macOS branch. `table_rows` checks their 24 cells on this host by value (passing in the
  suite job); Linux and FreeBSD binaries are CI's (not run at this commit: the branch has no CI run).
- R1 probe: `f1_anchor.sh` (job 261208-115732-447034): `tools/mutants.py --check` fails at the
  head; with f1's anchor naming `barrier_fsync`, `--check` passes and `--only f1` ends as expected
  (killed on macOS). Result: done, exit 0 in 409 s: "f1: anchor occurs 0 times" at the head; "all
  36 anchors occur exactly once" with the fix; "f1 killed (expected killed) ok ... by
  completion_sync_calls, completion_sync_primitives".

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| R1 | yes | defect | The suite fails at 2d5217a: `tools/mutants.py`'s f1 anchors on `case SyncSite::data: return SyncCall::fsync;`, the line this commit changes, so `completion_mutants_anchors` finds it 0 times (and the `mutants` workflow on macos-15 would fail too). A4 is not met. | suite job 261208-115420-76b2c2; tools/mutants.py:162-165 | f1's anchor becomes `case SyncSite::data: return SyncCall::barrier_fsync;` (replacement stays `full_fsync`, killed by call_sites' `barrier:a`), and its `why` names the barrier. `completion_mutants_anchors` is the failing test; probe `f1_anchor.sh` shows the fix. `tools/mutants.py` is outside the quest's file set: the lead widens it. |
| R2 | no | gap | README.md's flush-mode table still says plain macOS is "`fsync` for durable syncs; one `F_BARRIERFSYNC` per ordering point", with no word that `sync_data` is now a barrier. | README.md:80 at 2d5217a | Add "and for `sync_data`" to the plain cell (README.md is outside the file set too). |
| R3 | no | nit | Journal's own tests encode the old plain call: `follows` requires an `fsync` in every plain macOS window, which the turn windows (now one `F_BARRIERFSYNC`) no longer have, and `table()` compares completion's `sync_call` against faultlab's `call_for`. Both fail when journal pins this commit before faultlab-plain-data-barrier lands. | journal test/sync_mode_test.cc:226, `table()` | Not this quest's: the journal pin bump takes completion and faultlab together and relaxes `follows` for turn windows. Tell journal-running-cut's lead. |
| R4 | no | nit | A plain-mode consumer that only ever calls `sync_data` never raises the non-Apple-storage barrier warning (the file cannot reach `note_barrier_volume`); stated in barriers.md "Limits". Journal reaches an ordering point, so it warns. | barriers.md "Limits" | None needed; keep it stated. |
| R5 | no | nit | flush-mode.md: no blank line before `## flush_device` after the new section's last line. | docs/mechanisms/flush-mode.md:23-24 | Add the blank line. |

## Not run

- Power loss on hardware: the order rests on Apple's documented `F_BARRIERFSYNC` semantics on
  Apple SSDs; nothing here cuts power. The journal's flushed-cut sweep (261208-114154-ad0399)
  models a barrier after each turn with faultlab, not the real drive.
- A filesystem without `F_BARRIERFSYNC`: this host mounts only APFS, which accepts it; the
  fallback is shown with the seam (`errno_rule`), not on a real filesystem.
- Linux and FreeBSD builds and tests (CI's; no CI run at 2d5217a).
- A3's cost numbers (job 0270c1 queued; `COST_PENDING` still in flush-mode.md): A3 is unmet at
  this commit, a correctness and lead matter rather than durability.
- Session title: I run as a subagent, not a session of my own.

# journal-running-cut review: durability

Commit: 6aa7ec33cece6c6ca60e8f55aa1fc7f51f2c1fb6
Verdict: APPROVE
Date: 2026-12-08

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Scope: journal:6aa7ec3 (`git log main..6aa7ec3`: df3b706, 331ca11, ac9d2ce, 8c9e116, 6aa7ec3)
under D198, with completion:70f2742 and faultlab:1e9cf69 as the members that land first. A2 and A4
are still pending on the pins; this review does not stand in for them.

## Evidence I relied on

- 261208-115151-742d93: the suite at 6aa7ec3 without `journal_turn_log_power_flushed`, 186 of 186.
  That includes T9 in full mode with a second cut during recovery ("power loss alone damages
  nothing and loses no group"), which covers the reclaim's new call in full mode under faultfs.
- 261208-115129-5d51b7: `reclaim 8` at 6aa7ec3, 0 of 3,911 cuts lose a group, 0 failures.
- 261208-115137-d0280a: `reclaim 8` at the mutant journal:b92ce5e. I read its log: 28 FAIL lines,
  "block 512 ... 14 lost a group or reported damage", every group lost at seed 3 cut 213 and seed
  6 cut 161. It fails on values, not on an exit code. `git diff 6aa7ec3 b92ce5e` is the one line,
  `order_files_and_directory({})` back to `sync_directory()`.

## What I checked myself

Scripts in `.scratch/detent/review-journal-running-cut-durability/`: `sweep.sh MODE SEEDS
pass|fail` and `reopen.sh SEEDS STEP pass|fail` with `reopen_probe.cc`. Both take completion and
faultlab from `--ref completion=...@70f2742 --ref faultlab=...@1e9cf69` through
FETCHCONTENT_SOURCE_DIR, and the log names the commits it built.

Risk 4, `flushed` with both D198 pins against the current pins:
- 261208-122515-b96480: `flushed 8` at 6aa7ec3 with both pins passes, 0 of 2,951 cuts, 11,804
  checks, 0 failures.
- 261208-122519-1c1fc4: `flushed 64` with both pins passes, 0 of 23,819 cuts, 95,276 checks.
- 261208-122436-31d71c: `flushed 8` at 6aa7ec3 at the current pins fails as required, with 1,419
  of 2,951 cuts losing a group or reporting damage (2,836 failures).

Risk 3, whether TurnIO stands in for D198. faultlab:1e9cf69's `filesystem::barrier`
(faultfs/filesystem.h:321-326) runs `push(node)`, then a mark, then `order_pushed`. TurnIO's
`sync_data_files` (turn_log_power_test.cc:215) runs the pin's plain push and then
`order_files_and_directory({})` (faultfs/io.h:153-160), which is `fold_locked` (shared mmap regions
only), then a mark, then `order_pushed`. The ordering is the same. The only difference is that the
stand-in's ordering point counts as one more mutation and fault site per turn: 3,911 cuts instead
of 2,951. That adds cut points and masks none. I checked it by value too:
- 261208-122524-621fea: the mutant b92ce5e with the real D198 pins fails `flushed 8` with 7 of
  2,951 cuts, all at 512-byte blocks, seeds 3 and 6, every group lost. These are the same seeds and
  geometry as the stand-in's 14 of 3,911. The reclaim's ordering point is needed with the real
  barrier, and `flushed` covers it once the pins move.

Risk 2, the reclaim ending in `order_files_and_directory({})` (turn_log.h:413):
- For macOS full, I read completion at the pin, 9ca83cc. Old: `sync_directory()` is fsync(dir),
  then F_FULLFSYNC on the owner file or the directory (posix.h:278-288). New: `sync_staged` →
  `files_sync_devices({}, directory_, owner|directory_, ordered)` is fsync(dir), then the order
  site's F_FULLFSYNC on that same descriptor (posix.h:270-276, posix_sync.h:232-280). The calls are
  identical, so the rename is durable on return.
- On Linux and elsewhere: `order_files_and_directory` → `sync_files_and_directory` →
  `sync_files({})`, which does nothing, then `sync_directory()` (posix.h:270-276). The call is
  identical.
- For macOS plain: the old call was fsync(dir), which pushed the change and ordered nothing. The
  new call is fsync(dir) plus F_BARRIERFSYNC. That is strictly stronger, at one extra barrier per
  reclaim.
- Only a backend whose ordering point stages without persisting (faultfs, io.h:153) loses
  durability on return. The IO contract never promised it (completion io.h:298-305). There the next
  turn's durable `sync_data` settles the staged marks, so a cut in between only undoes the reclaim:
  a state from before the reclaim, which the full-mode T9 sweep in 742d93 accepts.
- Callers: `reclaim` has one caller, `completed()` (turn_log.h:268), and nothing after it reads
  the namespace. `segments_removed` and `segments_recycled` are stats only; they are referenced
  nowhere outside turn_log.h and turn_log_format.h:105.

Risk 1, whether the class is complete. I walked every write, rename and sync in turn_log.h under
D198 plus the reclaim's ordering point:
- A turn's write and barrier (turn_log.h:250-253, 173) and the open record's (464-466): D198, L1.
- Reclaim: an ordering point before each release (403), so the releases stay in order. A dropped
  remove leaves a superseded segment whole. A dropped rename with the next write kept is L5, and the
  trailing ordering point (413) closes it.
- `preallocate` (426-432): create, zeros, then a sync and a directory sync. In plain mode these push
  without ordering, so they are unordered against the first turn written into the new segment until
  that turn's barrier. This is safe: if the create is dropped, the turn's bytes go with the inode and
  the turn is the torn tail. Unlike a recycle's rename, it never puts new sectors under an older
  segment's name.
- The turn log has no truncation.
- Recovery writes nothing except L7's ordering point (68), the open record, and the inline
  `preallocate` in `begin_segment`. I probed that path:
  - 261208-122529-a5b181 (`reopen.sh 4 3`, both pins) covers a device flush at turn 20 of 40, a
    process kill every third mutation after it (the drive's cache kept), a reopen (recovery, L7, a
    new segment, the open record) with 30 more turns, and a power cut after each mutation of the
    second session. Every group must keep what it held at the flush, with no damage. Result: 0
    failures over 38,007 cuts and 154,652 checks.
  - 261208-123413-754ebb: the same probe at the current pins fails, with 99 FAIL lines and groups
    lost, so the probe can see the class.

I found no third member.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| N1 | no | nit | "The class" in record-order.md does not say why a fresh segment's create needs no ordering point when a recycle's rename does. A plain `preallocate` (turn_log.h:426-432) pushes its create and zeros unordered against the first write into the segment. If the create is dropped, that write goes with it; if a rename is dropped, the write lands under an older segment's name. | turn_log.h:426-432; docs/mechanisms/record-order.md "The class" | One sentence in "The class" |
| N2 | no | gap | No suite test covers a kill, a reopen and then a power cut after a device flush. My probe passes at the fix with both pins and fails at the current pins, so it would be a cheap regression guard for the L7/open-record path under D198. | 261208-122529-a5b181, 261208-123413-754ebb; `reopen_probe.cc` in the review's scratch | Optional: a `reopen` mode in turn_log_power_test.cc |

## Not run

- A2 (strata's running cut with this journal) and A4 (strata crash seeds 1-41, plain) are still
  pending on the pins. I did not run them, and I did not check strata for any reliance on the
  reclaim's durability.
- I did not check real hardware: that APFS's F_BARRIERFSYNC orders directory metadata ahead of
  later data is D198's model assumption, as faultlab models it.
- The reopen probe ran 4 seeds with a kill at every third mutation, not every mutation.
- I did not probe Host-level writes (the table, artifacts, ReclaimMutation) beyond the turn log.
- `journal_turn_log_power_flushed` is in CMake and red at the current pins, so the branch must not
  land before both pins move. `campaign status` already orders that.

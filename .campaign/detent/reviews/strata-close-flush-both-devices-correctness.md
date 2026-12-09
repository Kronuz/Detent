# strata-close-flush-both-devices review: correctness

Commit: strata:58ec681a2707c4443bed67193e4f8257abb6fbb9
Verdict: CHANGES
Date: 2026-12-08

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

This is the whole-mechanism re-review (V5: the tables first, then a class sweep) of the close,
checkpoint, release and install paths. It covers plain mode, with the journal and the index on one
device and on two. The claim: such an operation survives a power cut at any point with no lost or
older-than-acknowledged data. In plain mode the journal keeps a prefix of each group's log
(journal docs/mechanisms/sync-mode.md), so "survives" means that the replica reopens at a
consistent prefix, neither refused nor damaged.

What holds: strata's head. Every head move goes through `commit_at`, and the gate refuses
anything the journal cannot prove; that holds on one device and on two.

What does not hold, in four defects:

1. The file set unlinks after a publication that is not yet durable (F1).
2. Recovery removes set files on the strength of a bundle that may be cached only (F2).
3. The damage marker is not ordered ahead of the quarantine (F3).
4. strata core's commit reclaims files with no ordering point after its edit (F4).

F1, F2 and F4 each make a replica reopen damaged after a plain cut; F3 makes a damaged replica
refuse to reopen. The cut tests' oracle accepts a damaged reopen (F5), which hid F4 inside A7's own
evidence.

## Evidence I relied on

These are the quest's jobs, each log read whole with its FAIL lines counted. strata:58ec681a changes
only docs/mechanisms/group-close.md from strata:90384831 (`git diff --stat`), so the jobs at
90384831 stand for this commit.

- 261208-123650-ca6796: close-cut 16 (256 cases), close-cut 41 (656) and checkpoint-cut 16 (128),
  0 FAIL, 0 "holds no group".
- 261208-123619-01932e: release-cut 256 (2304 cases), running-cut 32 (864) and install_test plain,
  0 FAIL.
- 261208-123653-f0b9e4: crash seeds 1-41 plain, 820 cases, 0 FAIL.
- 261208-123657-a22bd4: the suite, 157 of 157 passed.
- The mutants at 58ec681a, each killed:
  - 261208-141207-1128d4: 72 FAIL.
  - 261208-141209-314ae7: 74 FAIL.
  - 261208-141211-37e8ed: 16 FAIL.
  - 261208-141213-8b634c: 4 FAIL.
  - 261208-141214-a24182: 3 FAIL.
  - 261208-141216-bda7a4: 13 FAIL.
  - 261208-141218-7049e1: 4 FAIL.
  - 261208-141219-63737d: 27 FAIL.

These jobs prove strata's head after a cut at the end of each operation: no refusal at the head,
and every killed mutant's point is needed. They prove nothing about a cut inside an operation,
about the file set, or about a damaged reopen. `opened()` (refound_test.cc:487-490) is `x.open()`,
which is true for a replica that reopens damaged.

## What I checked myself

### Q1: both tables against the code

Every row of both tables names what the code does at its file:line. `commit_at`
(group.hh:1291-1294) flushes the journal's device before any commit past
`manifest().applied_index`. The commits at 1264 (install.hh:372's pin inside it), 1501, 1624,
1647, 1706 and 1388 all go through it. The index's device is flushed at 1279 and 1738. The install
rows match:

- install.hh 494, 594, 633-634, 641, 657, 670, 677-680, 685, 688 and 702;
- group.hh 1396 and 1743;
- index_open.hh:380;
- catalog_transitions.hh 437, 510, 530 and 637.

I walked every write, rename, directory sync and head move on the four paths. These have no row:

1. `file_set::unlink_retired` (file_set.hh:97-110), after a checkpoint's publication (group.hh:1251,
   including a close's checkpoints) and after a release (1656). It relies on the superseding
   bundle's record on the journal's device (F1).
2. `file_set::recover` (file_set.hh:118-141), at every recovery and activation (group.hh:1400). It
   removes the names that the restored bundle omits (F2).
3. strata core's commit, inside the checkpoint and release rows (index_commit.hh:14-31, 302-317).
   It runs an ordering point only when the commit adds files, then the edit with a plain sync,
   then `reclaim_files` removes what the edit dropped (F4).
4. `open_index`'s damage marking (group.hh:213-214): `mark_damaged`, then `quarantine_strata` (F3).
5. The stage's stale-name removals (install.hh:497-503). These are staging names that nothing
   relies on, so a "not needed" row would do.

### Q2: the class sweep

The defect class is a removal or rename that relies on a record it can outlive. On one device it
needs an ordering point between the record and the change; across two devices it needs a flush of
the record's device. These are every site in include/strata/group/*.hh, by kind:

- Device flushes:
  - group.hh:1292, the journal's (`commit_at`);
  - 1279 and 1738, the index's;
  - 314, the journal's, before the re-found marker's removal;
  - refound_marker.hh:157.
- Ordering points: install.hh:633, 677 and 679; refound_marker.hh:153.
- Directory syncs, which order nothing in plain mode:
  - file_set.hh:94, 109 and 137;
  - repair.hh:77, 84, 103 and 113;
  - install.hh:495, 587, 595, 635, 642, 681 and 687;
  - refound_marker.hh:156 and 164.
- Head moves: the seven `commit_at` sites, plus the catalog's commit hook (ruled after release,
  hunt row Detent:34aa0a6f).

Sites outside the tables that fall in the class:

- The unlink (file_set.hh:104) relies on the superseding bundle and has no journal flush (F1).
- Recovery's removals (file_set.hh:135) rely on the restored bundle, which after a kill the
  journal may hold only in its drive's cache (F2). The open's re-found path names this hazard for
  its own marker ("one recovered after a cut may be cached", group.hh:311-314) and flushes, but
  `recover(b)` runs before that flush.
- `quarantine_strata` (repair.hh:90-103) follows `mark_damaged` (63-78) with only plain directory
  syncs in between (F3).
- strata core's `reclaim_files` (index_commit.hh:28) follows the edit's plain sync with no
  ordering point (F4). The journal orders its own reclaim's first removal behind the record
  (journal sync-mode.md, the ordering-point row); strata core does not.

Sites in the class that are sound: `clear_damaged` (install.hh:688) and `release_quarantine`
(group.hh:1396) follow strata's install, behind 677 and 633. The sweep's other names (641) carry
nothing. The stage's syncs are settled by 1738's flush before `validated`.

### Q3: where the crash model cuts

| Test | Cuts | Disks | Mode |
|---|---|---|---|
| close-cut (refound_test.cc:819-866) | after the close returns | one and two | plain |
| checkpoint-cut | after an ordinary checkpoint returns | two | plain |
| release-cut (937-1034) | after a superseded release, after a stale release (kill, replay), and after a learner's install | two | plain |
| running-cut (898-924) | a running group after a checkpoint raced by a write | two | plain |
| crash, C1 (575-736) | every mutation of a re-found's close and of the target's found and open, then a kill or a power cut | one and two | plain and full |
| install_test plain (650-711) | each operation of an activation, and after its end | one | plain |
| install_test crash, deferred | each operation of the stage and the activation | one | full |

Points the model never cuts:

1. Inside an ordinary checkpoint, close or release. The cut tests cut after the operation returns,
   and C1's workload retires no set file: `write_and_compact` (world.hh:645-665) writes puts and
   uploads, never a final or an abort.
2. After the unlink of a retired set file (F1's window).
3. A kill, then the recovery, then a power cut, for anything other than a re-found (F2's window).
4. The activation midway on two devices. install_test runs on one disk; release-cut cuts after the
   install.
5. Full mode for close-cut, checkpoint-cut, release-cut and running-cut.
6. The damage marking at open (F3).

The oracle passes a damaged reopen, and no cut test reads a value back (F5).

### Q4: the mutants against the rows

| Mutant (job) | Edit | Row |
|---|---|---|
| close-index-unflushed (1128d4) | drops group.hh:1279 | commit rows 1-2, one point |
| close-unbarriered (314ae7) | `commit_at(0)` at 1264 | commit rows 1-2, the journal's flush (a flush, not a barrier) |
| release-unflushed (37e8ed) | `commit_at(0)` at 1624, 1647 and 1706 | three rows; its log has 8 "stale" and 8 "superseded" FAIL lines, so 1624 and 1647 each fall to their own case and 1706 to none |
| install-unflushed (8b634c) | drops 1738 | commit row 8, install row 3 |
| activation-unordered (a24182), install-unordered (bda7a4) | the same edit, dropping install.hh:677 | install row 5, killed by two cases |
| holder-unordered-plain (7049e1) | turns 679 into a directory sync | install row 6 |
| sweep-unordered (63737d) | drops 633 | install rows 9, 10 and 12, one point |

Each mutant removes one point, except release-unflushed, which removes three. Two rows have a point
that no mutant removes alone:

- Commit row 9 / install row 4, the activation's flush at 1388. My mutant is killed (F6).
- Commit row 7, `release_pins_held` at 1706. My mutant survives every cut case (F7).

### Q5: does recovery trust more than the journal proves

For strata's head, no:

- `binding()` (group.hh:1307-1316) offers P_H, and a complete stage only above it.
- The gate refuses P_H past the log's end, below its base, or at another term (`refusal`,
  1347-1362).
- `commit_at` keeps P_H within the journal's flushed log. Consensus delivers an application range
  only after its persistence completes (consensus ARCHITECTURE.md), so the flush covers every
  applied entry.

A1, A2 and A7 show no refusal at the head; 314ae7 and 37e8ed show the refusals without the flushes.

For the file set, yes. `recover` holds the directory to the restored bundle with no gate of its own:

- A cut leaves the index's directory newer than the bundle the journal kept (F1).
- After a kill, recovery removes names on the strength of a bundle the journal holds only in its
  drive's cache (F2).

### Probes

All jobs ran at 58ec681a. The scripts are under
`~/.scratch/detent/review-strata-close-flush-both-devices-correctness/`. `probe.py . PATCH...`
edits the job's checkout; the `review_*.inc` files are the cases; the `run_*.sh` files are the
commands.

- 261208-143555-2c7323 ran:
  - `retire-cut 16`: a set file named by one checkpoint, retired, unlinked after the next
    publication, then a cut at each end, on two disks and one;
  - `quarantine-cut 32`: a damaged index found at open, then a coin cut;
  - a damage check in `opened()` over close-cut 41, checkpoint-cut 41, release-cut 64 and
    running-cut 32.
- 261208-143605-a102f3: `commit_at(0)` at 1388, on release-cut 64.
- 261208-143607-10755f: `commit_at(0)` at 1706 alone, on close-cut 41, checkpoint-cut 41 and
  release-cut 64.
- 261208-144451-6eaeb4: `kill-cut 4`. A kill at each of the retiring checkpoint's 11 index
  mutations, then recovery, then a cut at each end.
- 261208-144848-1e38d9: `mid-cut 4`. A cut at each of the 12 index mutations of a checkpoint that
  drops a segment and unlinks a retired file. It uses four ends; the fourth is the index's drive
  keeping its names and every ordering point but none of its unflushed bytes, a state faultfs
  allows (types.h: every fixed pick is one).

## Findings

| ID | Blocking | Kind | Where | Finding | Evidence | Fix |
|---|---|---|---|---|---|---|
| F1 | yes | defect | group.hh:1251 (a checkpoint's publication, a close's included) and 1656 (a release); file_set.hh:97-110 | `unlink_retired` removes set files that the earlier bundle names as soon as the superseding bundle publishes. Publishing is a plain push on the journal's drive: a checkpoint record's turn is `TurnOrder::ordered`, not flushed (journal turn_driver.h:60). A plain cut that loses the journal's cache and keeps the unlink restores the earlier bundle, which names a file the index's disk no longer holds. The replica reopens damaged, and a lone voter cannot repair it. | 261208-143555-2c7323, `retire-cut 16`: 21 of 96 FAIL, "the bundle names a missing file: up-900 (restored bundle at 6, strata's head 7)". By end: two disks with the journal's drive losing its cache, 16 of 16; two disks at the coin, 5 of 16; one disk, 0 of 48. 261208-144848-1e38d9: 10 FAIL at a cut just after the unlink. | Options: (a) flush the journal's device before the first unlink, only when one is due; this costs one journal flush per checkpoint or release that unlinks (a cost for strata-flush-cost). (b) Add no flush: unlink only files retired at or below the last bundle published before a journal flush (`commit_at` can record it), so a retired file waits for the next head-moving commit. Test: `retire-cut` as a refound_test case (ends 0 and 2, two disks) and a fails-without mutant. |
| F2 | yes | defect | group.hh:1400; file_set.hh:134-137 | After a kill, the open restores the bundle the journal holds, which can be in its drive's cache only. `recover` then removes every set name that bundle omits, with no flush of the journal's device first. A later power cut that loses the cached bundle restores the earlier one, which names a removed file: the replica reopens damaged. The open's re-found path flushes before its own marker removal for this very reason (group.hh:311-314), after `recover`. | 261208-144451-6eaeb4, `kill-cut 4`: 12 of 144 FAIL, all with the journal's drive losing its cache. At a kill on index mutation 9, the running group's unlink had failed, the kill's reopen restored bundle 7 ("sound") and removed up-900, and the cut restored 6, "the bundle names a missing file: up-900": 4 of 4 seeds. Mutations 10-11 are F1's window. | Flush the journal's device before `recover`'s first removal, only when it removes. That is one flush per open that removes; the re-found's flush at 314 can move ahead of `recover` and serve both. Test: `kill-cut` as a case and a fails-without mutant. |
| F3 | yes | defect | group.hh:213-214; repair.hh:63-78 and 90-103 | `open_index` marks a damaged replica and sets strata's names aside. Only plain directory syncs separate the marker's rename from the set-aside renames, and nothing orders the marker's bytes ahead of its rename. A plain cut can keep the renames and lose the marker: the reopen then finds neither the marker nor an index, and the gate refuses it ("the index is older than the journal") instead of opening it damaged and reinstalling. A cut that keeps the rename without the bytes leaves a reason made of NUL bytes. This lies outside the four operations; the class sweep found it. | 261208-143555-2c7323, `quarantine-cut 32`: 10 of 32 refused, "P_H = 0 ... below the recovered log's base ... the index is older than the journal". 2 reopens were damaged with an empty reason. | Add an ordering point over the marker's file before its rename (as `write_marker` does, refound_marker.hh:152-153) and one after the rename, before the caller's next change. Test: `quarantine-cut` as a case and a fails-without mutant. |
| F4 | yes | defect | strata core: index_commit.hh:14-31 (`commit`, then `reclaim_files`) and 302-317 (`append_edit` orders only when the commit adds files). Reached from group.hh:1647 (`release_pin`, via index_checkpoint.hh:21-26) and from 1266 (a checkpoint that drops a segment). | A commit's edit goes with a plain sync, and `reclaim_files` then removes what the edit dropped. A release, or a checkpoint without a new file, has no ordering point between the two. A plain cut can keep the removal and lose the edit: the reopened manifest still names the removed segment, and the replica reopens damaged. The tables' "Index flush after: not needed" for rows 5-7 does not hold in plain mode, and a checkpoint is exposed until 1279's flush. The defect is pre-existing in strata core (the quest's diff leaves include/strata/core untouched); this quest's `release-cut` reaches it and passes it (F5). | 261208-143555-2c7323: the damage check over `release-cut 64` finds 13 of 64 "superseded, both by the coin" reopens damaged, "missing file: seg-2.sx", while the run prints 0 FAIL. 261208-144848-1e38d9: a cut after a checkpoint's reclaim and before 1279 reopens damaged, "missing file: seg-2.sx", 4 of 4 seeds at the names-kept end. | In strata core, add an ordering point between a commit's edit and reclaim's first removal. Test: `release-cut` with F5's check fails at this commit and passes with the fix; add `mid-cut`'s names-kept end and a fails-without mutant. |
| F5 | yes | gap | refound_test.cc:487-490 (`opened`), used by every cut case | The cut tests' oracle is `x.open()`, which is true for a replica that reopens damaged, and no cut case reads a value back. It hides F4 inside A7's evidence: 261208-123619-01932e reports release-cut 256 with 0 FAIL. | 261208-143555-2c7323: with a damage check, close-cut 41, checkpoint-cut 41 and running-cut 32 reopen nothing damaged, but release-cut 64 reopens 13 damaged. | Make `opened()` also require `!damaged()` (a case that expects damage checks for it itself). A cut case reads back a key written before a flush. A7 is then rerun. |
| F6 | no | gap | group.hh:1388 (commit row 9, install row 4) | None of the quest's mutants removes the activation's journal flush, though a test does fail without it. | 261208-143605-a102f3, `commit_at(0)` at 1388, on release-cut 64: killed with 78 FAIL. 64 of them read "the journal holds no group under strata's durable head P_H = 7" (the install case, with the journal's drive losing its cache), and 14 come at the coin. | Add the mutant to refound_mutants.py and record a fails-without job. |
| F7 | no | gap | group.hh:1706 (commit row 7) | No test reaches `release_pins_held`'s head move, which needs a close whose checkpoint publication was refused while a pin was held. release-unflushed falls only to the cases for 1624 and 1647, and 1706 alone survives. The code goes through `commit_at`, as the other rows do. | 261208-143607-10755f, `commit_at(0)` at 1706 alone: close-cut 41, checkpoint-cut 41 and release-cut 64 all pass. | Add a close-cut variant with a held pin and a refused publication, or note in the row that no test reaches it. |
| F8 | no | nit | docs/mechanisms/group-close.md, both tables | Rows are missing for the unlinks (group.hh:1251, 1656), recovery's removals (1400), strata core's reclaim inside the commit rows, `open_index`'s damage marking (213-214) and the stage's stale-name removals (install.hh:497-503). | Q1 above | Add the rows along with F1-F4's fixes. |
| F9 | no | nit | test/group/refound_mutants.py, install_mutants.py | `close-unbarriered` removes a flush, not a barrier. `activation-unordered` and `install-unordered` are one edit (install.hh:677) killed by two cases. `release-unflushed` removes three rows' points at once. | Q4 above; 37e8ed's log | Rename them, and split `release-unflushed` per site. |

## Not run

- Two jobs were still queued when I wrote this, and their results are not part of the verdict:
  - 261208-145320-484280: `retire-one 16`, F1 on one disk with the names-kept pick.
  - 261208-152231-20f97c: the cases above with candidate fixes for F1-F4, to confirm each root
    cause (probe.py `fix-*`; these are not proposed code).
- Full mode for the new cases; one disk for kill-cut and mid-cut.
- Linux and the sanitizers (CI's).
- Merges committed through the catalog's hook. They belong to F4's class but I did not probe them;
  the hook's flush is ruled after release.
- A value check after a reopen (F5 asks for one).
- The flush cost (D199, strata-flush-cost), and the cost of the fixes.

## Notes

- This review ran as a subagent of the lead's session, not as a session titled
  `detent · reviewer strata-close-flush-both-devices correctness`.
- The probe scripts are under `~/.scratch/detent/...`, not under the home checkout's `.scratch/`,
  because the lead's brief forbids writing in the home checkout.
- F3 and F4 lie outside the quest's diff: F3 is in the damage path and F4 in strata core. Both are
  blocking here because the claim's class sweep and A7's own test reach them. Moving either to
  another quest needs an owner's decision (`campaign accept --deferred`).

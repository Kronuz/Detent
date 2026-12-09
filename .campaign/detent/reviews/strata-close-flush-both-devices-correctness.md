# strata-close-flush-both-devices review: correctness

Commit: strata:8d56bf063dec464764448cb900115655121f7b62
Verdict: CHANGES
Date: 2026-12-08

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

This is the owner's V5 whole-mechanism re-review after the third fix round (round 6), lens
correctness covering durability. The mechanism: when a group closes, reclaims, recovers, repairs,
installs or re-founds, every removal or rename comes after the publication it depends on, on one
device and two, plain and full.

What holds at this commit:

- All 23 removal rows, the D197 head-move table and the install table match the code at their
  file:lines.
- Every strata commit inside the group goes through `commit_at`.
- Row 12 holds in both modes with journal 804b671.
- Every job the quest cites passed or killed its mutant, read whole.

What does not hold: the restart axis of the same class. In two places a publication and the
ordering point or flush after it are separate calls. A kill between them (probed), or a failed
point followed by a retry (by reading), leaves the publication unordered, and the retry's
idempotent path sees the publication and skips the point:

1. C1: `mark_damaged`'s early return. Rows 5-6 reopen refused.
2. C5: `refound_finish`, the restart twin of row 11. A lone voter's group is lost.

Both probes fail at 8d56bf06 and pass with a candidate fix of one or two lines.

## Evidence I relied on

Every job below ran at strata:8d56bf06. I read each log whole and counted its FAIL lines; these
jobs establish the tables' rows after a cut at the end of each operation.

| Job (261208-) | What | Result |
|---|---|---|
| 203614-5aaafa | A1-A3 | close-cut 16 (256 cases), close-cut 41 (656), checkpoint-cut 16 (128): 0 FAIL |
| 203617-aed11a | A7 | release-cut 256 (4608 cases), running-cut 32 (1728): 0 FAIL |
| 203621-eeba2f | install | install_test plain: 240 activation cuts, 64 damaged-stage cuts, 0 FAIL |
| 203625-111734 | rows 1, 5-6 | retire-cut 16 (256), quarantine-cut 32 (256): 0 FAIL |
| 203629-5bc1e6 | rows 3, 15-19 | kill-cut 4 (720), mid-cut 4 (688): 0 FAIL |
| 203634-08401a | A5 | crash seeds 1-41 plain: 820 cases, 0 FAIL |
| 203819-a98b06 | A5 | the suite: 161 of 161 |

The 22 fails-without jobs each killed their mutant, each with FAIL lines from a case that ran.
They are 203650-822ae7, 203654-84271d, 203657-9eebe2, 203701-5085a6, 203704-a6d4f0,
203708-aca015, 203711-76d592, 203715-1d6f0e, 203719-4abb67, 203723-b70ca6, 203727-2224ae,
203731-9ce193, 203736-4682c0, 203740-6c0d35, 203744-4a680a, 203748-4b4a84, 203752-3d38c4,
203756-9aa9bd, 203800-683528, 203805-fd39f5, 203810-29122e and 203814-6fc278. b70ca6's FAIL lines
carry NUL bytes, its torn reason, so a plain `grep -c` reads the log as binary.

## What I checked myself

1. The tables against the code. Every file:line in the removals table (rows 1-23), the D197 site
   table and the install table names what the code does there. Every strata commit in
   include/strata/group goes through `commit_at`: group.hh:1265, 1396, 1512, 1635, 1658 and 1717,
   with install.hh:373, 378, 384 and 665 running inside them. Core's `commit_empty` keeps the
   head. The only head move outside `commit_at` is the catalog's hook (N1).
2. Row 12, the found returned and the found recovered. journal 804b671's `Store::found` stages its
   first publication `TurnOrder::flushed` (journal.h:375). The flushed turn flushes before the
   turn (turn_driver.h:528) and after its barrier (305-307), and the founding table commits flush
   (host.h:574, 583). consensus `create_from_capture` completes once that record is durable
   (driver.h:349-372). A found recovered after a kill is flushed by group.hh:314 before the
   marker's removal. Row 12 holds in plain and full, and the mutants `found-unflushed` (6fc278)
   and `unlink-unbarriered` (29122e) die.
3. The class sweep, by cut point and by restart. I covered every remove, replace and truncate in
   include/strata/group and core. On the restart axis, I looked for each publication whose ordering
   point or flush is a later call, and whose retry may find the publication already made. Two
   skip the point (C1, C5). The others place it again on a retry:
   - `sweep` orders before removing `ip` whenever `ip` is there.
   - `files_.recover` flushes before its first removal on every open.
   - A stage restages and flushes before `validated`.
   - Retention's gate runs at each open.
   - A head that a killed process committed had its journal flushed first.
4. The probes, under `.scratch/detent/review-strata-close-flush-both-devices-correctness-v5/` in
   the home checkout. `probe.py BUILD base|fix CASE...` inserts `probes.cc.in` and
   `dispatch.cc.in` into refound_test.cc in the job's checkout. Its `fix` variant also applies
   the two candidate fixes. It builds group_refound_test, runs the cases and restores every file.
   - `probe-c1 N M`: a stopped node with every manifest log's header flipped. Its first
     `open_index` is killed at each of its 10 index mutations, and the real reopen follows. Then
     a power cut at each of the four ends, seeds 1-N. Seeds N+1 to M rerun, at the coin's end,
     the kill points that left the marker without a set-aside name.
   - `probe-c5 N`: a lone voter's re-found killed at each index mutation. For each kill that left
     the marker in place with the re-found unfinished: the restart (`refound_finish`, then the
     target's open) cut at each journal mutation. Two ends: the index's drive losing its cache
     while the journal's keeps it, and the coin. Then a restart that must open the old group or
     the target. Plain and full, two disks and one, distinct and equal ids.
   - 261208-224614-90857f (base): **fails**. `probe-c1 4 400`: 29 FAIL in 2728 cases.
     `probe-c5 1`: 410 FAIL in 8640.
   - 261208-225109-ccb504 (fix): passes. `probe-c1 4 400`: 0 FAIL in 2728. `probe-c5 1`: 0 FAIL in
     8992.

## Findings

| ID | Blocking | Kind | Where | Finding | Evidence | Fix |
|---|---|---|---|---|---|---|
| C1 | yes | defect | repair.hh:67, `mark_damaged`'s early return; reached from `open_index` (group.hh:213-214) | A kill between the damage marker's rename (repair.hh:79) and its ordering point (:80) leaves the rename unordered; by reading, so does a failed point followed by a retry. The reopen's `mark_damaged` finds the marker and returns at :67 with no point, so `quarantine_strata`'s set-aside renames (repair.hh:102-104) fall in the rename's epoch. A plain cut can keep them and drop the marker. The reopen then finds no index and no marker, and the gate refuses it. This is rows 5-6's failure; round 5's F3 fix closes it only for an open that is not interrupted. | 90857f: 29 FAIL, all on two disks, all at the kill at index mutation 5 (rename done, :80 not) and the coin's end, 29 of 400 seeds: "strata's durable head P_H = 0 (term 0) is below the recovered log's base (5, term 1) ... the index is older than the journal". Kills at mutations 6 and 7 (after :80) pass; one disk passes. ccb504: 0 FAIL with the fix. | An ordering point before the early return: `if (marked_damaged(dir)) { dir.order_files_and_directory({}); return; }`. That is one point per reopen of a marked replica. To confirm: `probe-c1 4 400` as a refound_test case (`quarantine-kill-cut`) with 0 FAIL, and a fails-without mutant that drops that point. Rows 5-6 gain the restart case. |
| C5 | yes | defect | refound.hh:108-113, `refound_finish`; the restart twin of refound.hh:96-97 | `refound()` makes the marker durable (refound_marker.hh:156-157) before it leaves the old group. `refound_finish` runs at a restart over a marker it reads from the directory, and leaves the old group with no flush. A kill after the marker's rename (:155) and before :157 leaves the marker in the index drive's cache (plain) or unsynced (full); by reading, so does a failed sync or flush followed by a retry. The restart deletes the old group (journal `delete_group`, durable once the target's found flushes) and then founds the target. A power cut between the two that loses the index's unflushed names leaves no marker, no old group and no new group. The group cannot open, and a lone voter is lost. | 90857f: 410 FAIL, all on two disks: 256 plain and 154 full, both id modes, both ends. The 80 lines the log prints whole show kills at index mutations 5 and 6 and restart cuts at journal mutations 7-47. Each reads "the journal holds no group under strata's durable head P_H = 5 ... [marker 0, old id status 0 incarnation 1, target status 0]". One disk passes; by reading, the journal's ordering points and `delete_group`'s device flush (journal host.h:366) run on the shared device and settle the marker (not traced). No existing case reaches it: `crash`'s kill rows run the restart uncut. ccb504: 0 FAIL with the fix. | `directory.sync_directory(); directory.flush_device();` in `refound_finish` before `leave_old`, as `write_marker` ends. That is one flush per restart that finds a marker. To confirm: `probe-c5 1` as a refound_test case (`refound-kill-cut`) with 0 FAIL, and a fails-without mutant that drops it. The removals table gains a row for the old group's deletion (refound.hh:97 and :112), which relies on the marker being durable on the index's device. |
| N1 | no | gap | catalog.hh:388; catalog_transitions.hh:437, 510, 530, 637; group.hh:1293 | The D197 table's catalog row, already a hunt row ("strata catalog's commit hook", open after release), has two consequences the row does not state. First, `commit_at` takes `manifest().applied_index` as flushed (group.hh:1293). After a host's bare commit, the group's checkpoint or close at that head flushes nothing, so the close does not repair it. Second, the hunt row's premise "no Detent host" is true, but Xapiand's pool runs group shards under the catalog with a bare engine commit. Its hook (Xapiand pool.cc:725-726) calls `commit_blocking`, which runs `do_commit` even for a group (shard.cc:398-426). Its other commit path picks `commit_group()` for a group (shard.cc:484). | file:line only; not probed | The owner's ruling stands. Options: (a) keep it after release and tell Xapiand's lead; (b) land the group's ordered commit as the hook first. |
| N2 | no | gap | group.hh:1717 (row 7) | No test reaches `release_pins_held`'s head move (ruling 19; round 5's mutant 261208-143607-10755f survives every cut case). The site goes through `commit_at`, whose other call sites' mutants die. | ruling 19 | None beyond the row's note. |
| N3 | no | nit | docs/mechanisms/group-close.md, removals table | The table claims every site in group/ and core/, but some truncations that rely on nothing are missing. They are install.hh:510, 568 and 579 (staged bytes before the stage's marker), refound_marker.hh:147 and repair.hh:71 (the temporaries), and manifest_log.hh:1311 (a failed append's undo). | grep of `truncate(` in include/strata | Cite them in rows 13 and 22. |

Table rows I could not tie to an ordering point: none of rows 1-23 at the end of an operation.
Rows 5-6's point (repair.hh:80) is skipped on the restart path (C1). The old group's deletion has
no row and, at `refound_finish`, no flush (C5). The D197 catalog row has no journal flush (N1, the
hunt row). Row 7 ties to `commit_at`, but no test reaches it (N2).

## Not run

- C1 in full mode. The window there is a cut during the reopen's quarantine, before its directory
  sync. My probe cuts after the reopen and runs plain only. By reading, the fix's point orders the
  rename in full mode too.
- C1 in a group of several voters, and the reason one disk passes C1 (not traced).
- C5 with more than seed 1. The ends are fixed except the coin's.
- A probe of the catalog row (N1).
- Linux and the sanitizers (CI's), and the A4 cost (job 221412-49223c, strict, still running).
- The install path's restart cases beyond reading: install_test's crash and plain cases cover
  them.

## Notes

- This review ran as a subagent of the lead's session, not as a session titled
  `detent · reviewer strata-close-flush-both-devices correctness`.
- running-cut 32 (203617-aed11a) counts 28 coin cuts lost to the turn log apart from FAIL. They
  belong to quest journal-running-cut, as earlier rounds ruled.
- My probe jobs ran in their own slot, `detent-review-sfbd-correctness-v5`.

# journal-delete-power-atomic review: durability (and correctness)

Commit: journal:226cceeac640458a23025dc7ac212b53371f7797
Verdict: CHANGES
Date: 2026-12-07

Reviewed journal:13f7578..226ccee (1c7dab5 the plain tests and bench, 226ccee the fix):
`Host::Order` on `Host::commit`, its three callers (`delete_group` steps 2 and 4, `mark_lost`
finishing a recorded delete), the PosixIO calls each order maps to, the tests and the docs.

## Evidence I relied on

- 261207-033928-2d8cee (A1b): strata:55d559d8 `group_refound_test crash plain power equal`, journal
  at 226ccee through `FETCHCONTENT_SOURCE_DIR_JOURNAL=$JOB_REF_JOURNAL`; read whole: 4 cases ok,
  one and two disks, 81 journal writes per two-disk run. The override took effect: the same job at
  13f7578 (261207-033939-5a94fe) counts 79 and fails at journal cuts 47-50, index cut 17 and index
  cuts 53-57, the delete's tear. strata and journal pin the same completion (9ca83cc) and faultlab
  (0d1d33d), so the crash model is the one journal's tests use.
- 261207-033950-910991: the same, distinct ids, 4 cases ok.
- The contributor's A1/A2/A3/A4 journal jobs (4dff18, 678cf5, 9ee65b, 01819e, 0cc72b, acccb3,
  3ab5cd, the strict benches) and strata kill/full (4d38ba, 0450ed, af25a4) were queued or running
  when I finished: I relied on none of them.

## What I checked myself

Scripts in `.scratch/detent/review-journal-delete-power-atomic-durability/` of the home
checkout: `probe.cc` (built inside `host_delete_test.cc`'s translation unit by `run.sh CASE [MODE]`),
`strata_seeds.sh FIRST LAST WORDS` (strata's crash sweep over more seeds; the test fixes seed 1)
and `strata_diag.sh` (the same, strata's D4 refusal naming the id's journal status, entry
incarnation and whether the marker was read).

- 261207-041428-015e99 (fix), -041432-6ccc39 (fix), -041435-ef3f5b (parent 1c7dab5):
  `close_then_delete unflushed|flushed`. Plain mode, the base flushed; then group a recovers and
  closes, and the delete is cut at every mutation, 10 draws each. Without a flush between the close
  and the delete (strata's two-disk order) the fix reads a `lost` (incarnation 0) in 19 of 200
  outcomes at cuts 1-6, 9-11, 17 and 19 of 19, b and c lost with it; with the flush, 0 of 200.
  The parent: 32 lost. Finding D1.
- 261207-040845-1a83ce: strata `crash plain power equal`, seeds 1-41, journal at the fix, D4
  refusals annotated. 113 refusals read `[status 3, incarnation 0, marker 1]` (the id lost with a
  damaged shard, after the marker's flush: the delete's window) in 13 of 41 seeds, all on two
  disks, none on one (where the marker's flush settles the close). Seed 1 is not among them. D1.
- 261207-040350-69a1bb (fix) and -040353-e99a0d (parent): strata seeds 2-41 without the
  annotation: 39 and 40 seeds fail. Most classes occur at both and are not this quest's ("the turn
  log lost this group" at journal cuts 5-10, `faultfs open: ENOENT`, records unequal to the replay,
  `artifact metadata read made invalid progress`). "The index is older than the journal" occurs
  only at seed 34, at both commits, at journal cuts 28-31 and index cuts 12-16: the close's commit
  before the marker, not a delete cut (risk 3; it confirms the contributor's ruling 6, strata's D3).
- 261207-041439-252d1a (fails) and -041443-e22b0e (control, passes): `split_before` /
  `split_around`. 19 closed slot mates bring slot 569's root shard near 4 KiB; 12 groups created
  just before the delete join its commit, which splits node 1 into 2 and 3. A released group with
  no artifacts (`Order::before`) at cut 13 of 13 (the split node's removal): draws 5 and 6 keep
  `groups-569-000000002` without node 3's rename, and closed mate 2 reads lost. A closed group with
  artifacts (`Order::around`): 188 whole, 52 gone, 0 failures. Finding D2.
- 261207-041446-b444d2 (fix, plain), -041450-96c71f (fix, full), -041454-4cd435 (parent, full):
  `kill_finish`. The delete killed at each mutation (the process dies, every byte stays), then the
  open finishing the recorded delete cut by power at each mutation. Killed right after step 2's
  rename (cut 6; 5 at the parent), an open cut keeps the artifact removals without the rename: a
  whole entry whose checkpoint names missing files (`recover failed: faultfs open: ENOENT`). Plain
  at the fix: 14 open cuts; full at the fix: open cuts 3-4; full at the parent: 1-4. Finding N1.
- By reading (risk 2): `Order` is passed only at host.h:368 and :374 (`delete_group`) and :806
  (`mark_lost`, only when it finishes a `deleted` entry); every other commit takes `Order::none`,
  the unchanged path. On every platform and mode `order_files_and_directory` is at least what it
  replaces (posix.h:270-277, posix_sync.h `files_sync_devices`; an unsupported barrier falls back to
  `F_FULLFSYNC`): no caller gets a weaker order, and no other commit, the close's included, gains a
  barrier or a flush.
- By reading (risk 5), per delete with artifacts: plain macOS adds 3 `F_BARRIERFSYNC` and 2
  directory fsyncs (2 file fsyncs, 5 directory fsyncs, 3 barriers, against 2, 3, 0); full macOS
  keeps its 5 `F_FULLFSYNC` and adds 2 directory fsyncs; Linux adds 2 directory fsyncs. Without
  artifacts, one barrier and one directory fsync. The delete then holds no device flush in plain
  mode.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| D1 | yes | defect | In strata's two-disk order the old group's close commits plain and unflushed on the journal's device (strata flushes only its index device at the marker), then the delete runs. A cut in the delete keeps the epoch before its first ordering point in part, the close's rename without its bytes: the id reads `lost`, its slot mates with it. The tests hide it: `populate` flushes the base before every delete ("the base flushed first"). A1b passes only at seed 1, with one crash draw per cut. | 015e99 (19 lost of 200) against 6ccc39 (0 of 200); strata 1a83ce (113 refusals over 13 of 41 seeds, two disks only) | Option 1: a plain-mode delete flushes the device before step 2's rename, like the found. It is safe for strata's order, since the delete follows the marker's index flush, and costs one device flush per delete. Option 2, the owner's call: narrow the promise to a settled table, and strata flushes its journal device after the marker (a strata quest). Either way the test is host_delete `crash_plain` with the close unflushed before the delete (`probe close_then_delete unflushed`), failing without the fix. |
| D2 | yes | defect | An `Order::before` commit that splits its shard (step 2 without artifacts, step 4, the open's finishing commit) renames the children and then removes the split node with only a plain directory sync between them (host.h:584-591). A cut keeps the removal and one child without the other: the missing child's groups read lost, the deleted id among them when it falls there. `around` places an ordering point there and passes. | 252d1a (cut 13 of 13, closed mate 2 lost); e22b0e passes | An ordering point between the renames and a split node's removal whenever `order != none`, for example `around` whenever the commit splits. Test: `split_before` as a host_delete case. |
| G1 | yes | gap | A3 is not met at this commit. No CHANGELOG entry. host-delete.md states no measured cost. group-lifetime.md:142-170 still has the "Torn by the delete" 57/62 column and the old mutation counts, and still says `delete_tear` fails and ctest expects it to fail. | `git show 226ccee:docs/mechanisms/group-lifetime.md`, `:CHANGELOG.md`; journal Next 1 | Fill them from the strict before/after benches and acccb3's counts. |
| N1 | no | defect | The finishing open removes a recorded delete's artifacts before anything orders the entry it read. After a kill that entry may be only in the drive's cache (step 2's rename before its ordering point), so a power cut in the open keeps the removals without the rename. The result is a whole group whose checkpoint names missing files, in both modes. It is pre-existing in full mode (the parent fails too) and needs a kill followed by a power cut. 226ccee also adds a false sentence to host-delete.md: "The open needs no other order: what it reads after a cut is what the disk kept". That holds after a power cut, not after a kill. | b444d2, 96c71f; parent 4cd435 | An ordering point before `remove_artifacts` in `mark_lost` when it finishes a `deleted` entry (one line beside this quest's change), with `probe kill_finish full` as its test. Otherwise correct the sentence and put it on the hunt list. |
| N2 | no | nit | host-delete.md says a full-mode macOS commit "costs what it did". It also adds one directory fsync per ordered commit, as on Linux. | posix.h:270-277 | Say so. |
| N3 | no | gap | Strata's plain power sweep fails at 39 of 40 other seeds at the fix and at 40 of 40 at the parent, mostly from failure classes outside this quest, so A1b at seed 1 is a thin proof. Rerunning the A1b command over seeds 1-41 after D1's fix should leave no `marker 1` refusal. | 69a1bb, e99a0d, 1a83ce | `strata_diag.sh 1 41 plain power equal`: count the `marker 1` lines. |

## Not run

- The contributor's queued jobs (suite, ASan/UBSan/TSan, CI, A1/A2 journal cases, strict benches,
  strata kill and full mode): not rerun, not relied on.
- Real-device behavior of `F_BARRIERFSYNC`: all crash results are faultfs's model.
- A cut during the finishing open after a cut in a previous finishing open (a third cut).
- Whether the deleted id itself can land in D2's missing child: the run lost a slot mate. The
  mechanism is symmetric, but I did not run a placement of the deleted id there.
- This reviewer ran as a subagent, not a session of its own, so no session title applies.

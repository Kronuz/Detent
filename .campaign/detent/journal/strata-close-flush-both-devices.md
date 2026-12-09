# strata-close-flush-both-devices: journal

State: waiting on jobs at strata:98620271 (pushed; round 7): suite 233414-acdee4, cases 233219-fb9217 233223-f3ab79 233226-95903a 233229-2b7110 233234-3f210b 233238-3973ac 233241-05078a, confirmations C1 233244-23a608 C5 233247-c57e71, 25 fails-without 233253..233409 (all 261208-, listed in Doing)
Quest: .campaign/detent/quests/strata-close-flush-both-devices.md (the lead's; never edit it)

## Doing

Round 7 (review v5 Detent .campaign/detent/reviews/strata-close-flush-both-devices-correctness.md,
CHANGES at 8d56bf06; V5 class sweep):
- strata:d0bb8117 C1: `mark_damaged` places its ordering point and directory sync
  (repair.hh:81-82) whether or not the marker was there: one path, the restart's twin equal to
  the first run's. C5: `refound_finish` syncs the directory and flushes the index's device
  (refound.hh:113-114) before `leave_old`, as `write_marker` ends.
- strata:f1fff668 tests: `quarantine-kill-cut [4 400]` (probe-c1), `refound-kill-cut [1]`
  (probe-c5), `held-cut [8]` (N2: a voter with the installed bundle's pin closes after 24 uploads
  past its head, its checkpoint too large for its own replacement pool (world.hh
  `node::replacement_pool`), so the close publishes nothing and `release_pins_held` moves the
  head 7 -> 33). In ctest. Mutants `damage-marked-unordered` (C1), `finish-unflushed` (C5),
  `held-unflushed` (N2); `damage-reason-unordered`, `damage-rename-unordered` retargeted.
- Local (quiet light, build-r7, read whole): held-cut 2 at the fix 12 cases ok, 12 head moves;
  `held-unflushed` killed (held-cut 2: "flushes the journal's device" value check on every end,
  and 4 reopens refused "the journal holds no group under strata's durable head" at the coin end).
- strata:293e8d03 docs: the removals table restructured (Plain one disk and two / Full / Restart
  columns), row 24 the old group's deletion, N3's truncations in rows 13 and 22, D197 row 7
  names held-cut; CHANGELOG.
- strata:89fa6f90 merged origin/main (strata:9b0735aa, leave rows, bundle v2), no conflicts;
  strata:98620271 every group.hh file:line moved through the merge (difflib line map, each
  checked by reading), `found-empty`'s text retargeted (main's open encodes the base).
- Class sweep (group/ and core/, every early return or "already done" branch on a path that
  removes, renames or truncates, and every restart twin), in the table's Restart column:
  fixed C1 (row 6) and C5 (row 24); the others place the first run's point again or need none:
  `clear_damaged`'s and `release_quarantine`'s empty paths (row 10: the activation's 677 and
  `sweep`'s 633 ordered what a killed one removed; no record names `iq.*`), `sweep` with no
  marker and `activate` with the staged manifest gone (row 14: `sweep`'s point), `basic_index::
  install` already held (677 again), a restage (flush before `validated`), `files_.recover` (row
  3, every open), the open's marker removal (row 12, `founded` false), `sync_and_commit` after a
  killed commit (`commit_empty`, then the unconditional index flush; the killed process flushed
  the journal before its commit), reclaim (row 19's gate), `order_reclaim`/`sync_inherited`'s
  early returns (the lifecycle table's invariant `head_ordered_` => `reclaim_ordered_`).
- N1 (D197 catalog row, hunt row "strata catalog's commit hook"): Xapiand's pool reaches it in
  this release. Xapiand:b8fbe541 pool.cc:725-727 sets the catalog's `commit` hook to
  `ShardEndpoint::commit_blocking`, which for a group shard (modified by its applies) runs
  `do_commit` (shard.cc:422 -> 554-580), `eng.commit` on strata with no journal flush, at the
  catalog's merge-output, shutdown, bound-close and replace transitions. Not in this round's
  class (its first run lacks the flush too; no restart twin skips one) and outside the file set
  (Xapiand, catalog.hh): left for the lead, options as the review's (a)/(b).
- Seen under `held-unflushed` only: 2 of 12 coin cuts reopen "the journal holds no group under
  P_H = 7" (the group's row lost though flushed after the install): the close's table commit
  cached and the coin, the turn log's signature counted apart for journal-running-cut in
  running-cut. At the fix the release's journal flush covers it; noted, not chased.
- Local at strata:98620271 (build-r7, read whole, 0 `^FAIL` at the fix): held-cut 2 12 ok (12
  head moves 7 -> 33); quarantine-kill-cut 2728 ok (2472 runs left the marker alone);
  refound-kill-cut 8640 ok (96 kills reached the restart); quarantine-cut 2 ok. Mutants:
  `damage-marked-unordered` 29 FAIL (two disks, the coin, "P_H = 0 ... below the recovered log's
  base (5, term 1)": the review's 29); `finish-unflushed` 410 FAIL ("the journal holds no group
  under P_H = 5 [marker 0 ...]", plain and full: the review's 410).
- Jobs at strata:98620271 (all 261208-, submitted once; scratch submit.sh in Detent
  .scratch/detent/strata-close-flush-both-devices): suite 233414-acdee4 (campaign verify, A5);
  A1-A3 233219-fb9217 (close-cut 16, 41, checkpoint-cut 16); A7 233223-f3ab79 (release-cut 256,
  running-cut 32), 233226-95903a (install_test plain), 233229-2b7110 (retire-cut 16,
  quarantine-cut 32), 233234-3f210b (kill-cut 4, mid-cut 4), 233238-3973ac (quarantine-kill-cut
  4 400, refound-kill-cut 1, held-cut 8); A5 233241-05078a (crash seed=1-41 plain). The review's
  probes at the head (base variant, which now holds the fixes): C1 233244-23a608 (probe-c1 4
  400), C5 233247-c57e71 (probe-c5 1).
- Fails-without: close-index-unflushed 233253-b6098a, close-unbarriered 233256-427a14,
  close-flush-early 233300-5d2a4c, release-stale-unflushed 233303-6ace15,
  release-superseded-unflushed 233306-d0a002, activation-unflushed 233309-7f7893,
  retire-unflushed 233313-964755, activation-unordered 233317-ee8a91, recover-unflushed
  233320-b56c9b, damage-reason-unordered 233323-83fa3d, damage-rename-unordered 233327-727dfc,
  reclaim-unordered 233330-21fd0b (mid-cut 4) and 233342-5d77f0 (release-cut 64),
  inherited-unordered 233333-538c88, queue-unordered 233336-fb4dae, install-unflushed
  233339-8d4aa0, unlink-unbarriered 233345-22bbda, found-unflushed 233348-c7d828, new:
  damage-marked-unordered 233351-d50ba9 (C1), finish-unflushed 233354-66aac4 (C5),
  held-unflushed 233357-513c2f (N2); install-unordered 233400-1748e3, holder-unordered-plain
  233403-b74c1a, sweep-unordered 233406-4948ac, edit-point-unordering 233409-ea76b8.
- Confirmations (pending the jobs): C1=233244-23a608,233351-d50ba9
  C5=233247-c57e71,233354-66aac4; N2=233238-3973ac,233357-513c2f; suite 233414-acdee4.

Round 6 (lead: merge main strata:3d4700ae, check the found path's rows, resubmit):
- strata:72f1da33 merged origin/main, no conflicts: main's one commit since strata:418c8bb6 (merged
  in round 3) is test-only (refound_test.cc `crash_run` checks the acknowledged write after the
  old group settles, `acked_kept`); it lands after our `opened()` early return, unchanged.
  The found path's dropped flush came with 418c8bb6: group.hh:286 `founded`, 314
  `if (!founded) { flush_journal(); }`, unchanged by the merge.
- Table check (group-close.md): row 12 (the marker's removal, group.hh:315 -> refound_marker.hh:163)
  is the only row main's change touches. Both cases keep an ordering point on one disk and two,
  plain and full: a found that returned (`create_from_capture`, group.hh:284) is durable on return
  (journal 804b671 `Store::found` flushes the device in every mode, L7); a found recovered after a
  kill gets `flush_journal()` at 314 before the unlink (one disk: the same device). Row 12 cited
  314 as "a found that returned flushed", which is the other case: reworded at strata:8d56bf06,
  naming 284 and 314, `crash` in both modes and layouts, mutants `unlink-unbarriered`,
  `found-unflushed`. No other row cites refound_test.cc or a line the merge moved.
- Cancelled superseded at 72d171ee (14 queued fails-without): 181229-647841 181231-cabcfb
  181233-3017c4 181235-2e75da 181237-753a9e 181239-a6761d 181242-930b67 181244-d4442b
  181246-f0029a 181248-6bb25f 181250-50ea4c 181252-dbbf29 181254-7202fc 181256-ed9337.
- Read whole at 72d171ee (all 261208-, 0 `^FAIL` in each passing run): 181158-453453 close-cut 16
  256 ok, 41 656 ok, checkpoint-cut 16 128 ok; 181200-fb992a release-cut 256 4608 ok, running-cut
  32 1728 ok (28 coin cuts counted apart for journal-running-cut); 181202-dcdcb3 install_test
  plain ok (240 activation cuts over 28 ops, 64 damaged-stage, 21 marked); 181204-c9b274
  retire-cut 16 256 ok, quarantine-cut 32 256 ok; 181206-834b5a kill-cut 4 720 ok, mid-cut 4 688
  ok; 181208-366801 crash seed=1-41 plain 820 ok; suite 181300-957c5f 161 of 161; smoke
  180422-7d6d00 ok. Mutants killed: 181217-0f0f6a close-index-unflushed (72 FAIL), 181219-affb1f
  close-unbarriered (74), 181221-2d3cc3 close-flush-early (64), 181223-d0ffba
  release-stale-unflushed (17), 181225-a8f74b release-superseded-unflushed (76), 181227-f4a094
  activation-unflushed (88). Superseded by the merge's test change; resubmitted below.
- Jobs at strata:8d56bf06 (all 261208-, submitted once; pins unchanged from 72d171ee, no --fresh):
  A1-A3 203614-5aaafa (close-cut 16, 41, checkpoint-cut 16); A7 203617-aed11a (release-cut 256,
  running-cut 32), 203621-eeba2f (install_test plain), 203625-111734 (retire-cut 16,
  quarantine-cut 32), 203629-5bc1e6 (kill-cut 4, mid-cut 4); A5 203634-08401a (crash seed=1-41
  plain), suite 203819-a98b06 (campaign verify).
- Fails-without: close-index-unflushed 203650-822ae7 (A2, A3), close-unbarriered 203654-84271d,
  close-flush-early 203657-9eebe2 (A3); A7: release-stale-unflushed 203701-5085a6,
  release-superseded-unflushed 203704-a6d4f0, activation-unflushed 203708-aca015,
  retire-unflushed 203711-76d592, activation-unordered 203715-1d6f0e, recover-unflushed
  203719-4abb67, damage-reason-unordered 203723-b70ca6, damage-rename-unordered 203727-2224ae,
  reclaim-unordered 203731-9ce193 (mid-cut 4) and 203748-4b4a84 (release-cut 64),
  inherited-unordered 203736-4682c0, queue-unordered 203740-6c0d35, install-unflushed
  203744-4a680a, install-unordered 203752-3d38c4, holder-unordered-plain 203756-9aa9bd,
  sweep-unordered 203800-683528, edit-point-unordering 203805-fd39f5 (defer_io); A5, row 12:
  unlink-unbarriered 203810-29122e (`crash plain kill`), found-unflushed 203814-6fc278 (`crash
  plain after`).
- Confirmations (pending the jobs): F1=203711-76d592 F2=203719-4abb67
  F3=203723-b70ca6,203727-2224ae F4=203731-9ce193,203736-4682c0,203740-6c0d35,203805-fd39f5
  F5=203748-4b4a84 F6=203708-aca015; F7 noted on D197 row 7 (ruling 19); suite 203819-a98b06.

Round 5b (lead: suite 261208-170913-811f74 at faa98db1 failed 3 of 161, read whole):
- quarantine-cut, one disk, 16 FAIL "a manifest file to damage": world.hh's `names_in`, `marked`,
  `size_of`, `flip` read dir_disk's root; on one disk the index lives under `index/`. They go
  through `x.index_io()` (the same directory on two disks). The checks after the cut unchanged.
  strata:3d5f727b.
- Ruling 26 done (world.hh in the set): `world::lay_out` gives a joiner the world's layout;
  `release-cut` and `running-cut` run one disk and two; release-cut counts the journal's flushes
  on `journal_disk()`. strata:3d5f727b.
- defer_io 505 `fs.mutations() == 117`: probe 261208-175722-c3e2d8 (faa98db1, read whole): 118
  at the head, 117 with `reclaim-unordered`; the one extra is `order_reclaim`'s point before the
  drain's removal of seg-1..8, queued after the merge commit's edit (edit 5) with two edits since
  (6, 7), each opening with its own ordering point over its new files. Those points already
  ordered edit 5 ahead of the removals: the extra point is not required. Fixed in the code, not
  the pin: lifecycle table first (strata:a73e1bd3, group-close.md "Reclaim's ordering point"),
  then strata:201eda36: `head_ordered_` (a point since the head changed) and `reclaim_ordered_`
  (every queued file's dropping head ordered); `retain` clears the second when it queues files
  an unordered head dropped; every point (append_edit's and roll_over's leading ones,
  order_reclaim's, the gate's) sets both. defer_io pins 117 with a comment naming rows 16-18.
  Transitions and their value tests: retain's clear -> mutant `queue-unordered` (mid-cut 4);
  an edit's point sets -> defer_io's 117 at mutant edit-point-unordering (scratch
  defer_mutant.py: 118); a round with the queue unordered orders -> `reclaim-unordered`; the
  gate -> `inherited-unordered`.
- Cancelled superseded at faa98db1 (23, queued): 170817-43e467 170819-07450a 170821-b08170
  170823-789624 170825-f0e940 170834-065b9e 170836-a25105 170838-2edb34 170840-e7bd87
  170842-ab77fc 170844-1404d3 170846-85e2ec 170848-729894 170850-00b3e8 170852-38fd22
  170854-5aa02d 170856-839895 170858-920112 170900-1787d4 170902-f13e27 170905-34be22
  170907-78942e 170909-34a1e4. Read whole: 170815-59bced (A1-A3 at faa98db1: close-cut 16 256
  ok, close-cut 41 656 ok, checkpoint-cut 16 128 ok, 0 FAIL; superseded by the test changes).

Jobs at strata:72d171ee (all 261208-, submitted once; 201eda36 plus a test-only commit):
- Smoke probe 180422-7d6d00 (201eda36): defer_io, quarantine-cut 4, release-cut 2, running-cut 2.
- Cases: A1-A3 181158-453453 (close-cut 16, 41, checkpoint-cut 16); A7 181200-fb992a (release-cut
  256, running-cut 32, one disk and two), 181202-dcdcb3 (install_test plain), 181204-c9b274
  (retire-cut 16, quarantine-cut 32), 181206-834b5a (kill-cut 4, mid-cut 4); A5 181208-366801
  (crash seed=1-41 plain); suite 181300-957c5f (campaign verify).
- Fails-without: close-index-unflushed 181217-0f0f6a, close-unbarriered 181219-affb1f,
  close-flush-early 181221-2d3cc3, release-stale-unflushed 181223-d0ffba,
  release-superseded-unflushed 181225-a8f74b, activation-unflushed 181227-f4a094,
  retire-unflushed 181229-647841, activation-unordered 181231-cabcfb, recover-unflushed
  181233-3017c4, damage-reason-unordered 181235-2e75da, damage-rename-unordered 181237-753a9e,
  reclaim-unordered 181239-a6761d (mid-cut 4) and 181248-6bb25f (release-cut 64),
  inherited-unordered 181242-930b67, queue-unordered 181244-d4442b, install-unflushed
  181246-f0029a, install-unordered 181250-50ea4c, holder-unordered-plain 181252-dbbf29,
  sweep-unordered 181254-7202fc, edit-point-unordering 181256-ed9337 (defer_io, scratch
  defer_mutant.py).
- Confirmations (pending the jobs): F1=181229-647841 F2=181233-3017c4
  F3=181235-2e75da,181237-753a9e F4=181239-a6761d,181242-930b67,181244-d4442b,181256-ed9337
  F5=181248-6bb25f F6=181227-f4a094 F7: noted on D197 row 7 (ruling 19); suite 181300-957c5f.

Round 5 (earlier, at faa98db1):
Round 5 fixes (lead widened the set: file_set.hh, repair.hh, core index_commit/storage/open/index.hh),
strata:3965b92e..faa98db1, pushed:
- strata:3965b92e F2 (rows 3): `file_set::recover(named, before_first_removal)`; `adopt` passes
  `flush_journal`: one journal device flush, only when a removal is due.
- strata:9a26004b F3 (rows 5-9): `mark_damaged` orders the reason's file before the rename
  (`order_files_and_directory(written)`) and the rename before the caller's next change
  (`order_files_and_directory({})`, then the existing `sync_directory`). One place: open_index's
  quarantine, recovery's damage, `become_damaged`, install's `sweep` paths.
- strata:50a59a90 F4 (rows 16-19): `order_reclaim()` at `reclaim_files`' top (posted deletes
  included): one ordering point per head change; `append_edit` and `roll_over` clear
  `reclaim_ordered_`, an open starts unordered; with the open's head owed, the point is
  retention's gate, `sync_inherited()`, now an ordering point over the inherited log (sync_dir
  keeps the durable `sync_inherited(true)`).
- strata:132c5509 tests: `kill-cut` also kills before the retiring checkpoint (F2's window: the
  second bundle cached, up-900 retired, not unlinked) and runs `strata().reclaim()` after the
  kill's reopen, before any commit (row 19's gate); `quarantine-cut` checks the reopened reason
  equals the marker's, by value. Mutants: recover-unflushed (kill-cut 4), damage-reason-unordered
  (quarantine-cut 64), damage-rename-unordered (quarantine-cut 32), reclaim-unordered (mid-cut 4),
  inherited-unordered (kill-cut 4).
- strata:faa98db1 table rows 1-10, 16-19 at the fixed file:line, cost note; D197 tables' group.hh
  lines shifted +3 past 1408; CHANGELOG.
- Cancelled superseded probes: 261208-164821-b35650, 261208-164354-d31a95, 261208-164823-22a93e,
  261208-164352-58aaab.

Jobs at strata:faa98db1 (all 261208-, submitted once):
- Cases: A1-A3 170815-59bced (close-cut 16, 41, checkpoint-cut 16); A7 170817-43e467 (release-cut
  256, running-cut 32), 170819-07450a (install_test plain), 170821-b08170 (retire-cut 16,
  quarantine-cut 32), 170823-789624 (kill-cut 4, mid-cut 4); A5 170825-f0e940 (crash seed=1-41
  plain), suite 170913-811f74.
- Fails-without: close-index-unflushed 170834-065b9e, close-unbarriered 170836-a25105,
  close-flush-early 170838-2edb34, release-stale-unflushed 170840-e7bd87,
  release-superseded-unflushed 170842-ab77fc, activation-unflushed 170844-1404d3 (F6),
  retire-unflushed 170846-85e2ec (F1), install-unflushed 170848-729894, activation-unordered
  170850-00b3e8, recover-unflushed 170852-38fd22 (F2), damage-reason-unordered 170854-5aa02d and
  damage-rename-unordered 170856-839895 (F3), reclaim-unordered 170858-920112 (F4, mid-cut 4) and
  170900-1787d4 (F5: release-cut 64, the damage check sees it), inherited-unordered 170902-f13e27
  (F4 row 19), install-unordered 170905-34be22, holder-unordered-plain 170907-78942e,
  sweep-unordered 170909-34a1e4.
- Confirmations (pending the jobs): F1=170846-85e2ec F2=170852-38fd22 F3=170854-5aa02d,170856-839895
  F4=170858-920112,170902-f13e27 F5=170900-1787d4; F6=170844-1404d3; F7 noted in D197 row 7.

Round 5 (review Detent:8849a4a1, V5 third round: table, class sweep, fixes):
- strata:2ecfec9e the table: group-close.md "Every removal and rename, and the record it
  relies on", 23 rows over group and core, checked against 58ec681a before any fix.
- Class sweep (every unlink, rename, truncation and remove in include/strata/group and
  include/strata/core): 23 rows; in the class (a record that may be cached, or a rename ahead of
  what vouches for it): rows 1-3 (F1, F2), 5-9 (F3: the marker's bytes, and the quarantine after
  it), 16-19 (F4: commit's reclaim, posted deletes, merge/drain reclaim, the open's retention
  after a kill). Sound: 4, 10-15, 20-23.
- strata:63a76cf3 tests: `opened()` fails on unexpected damage (F5); `replayed()` after every cut
  case (flushed floor survives, records equal a replay; entries past the floor forgotten at the
  cut); new cases retire-cut, mid-cut, kill-cut, quarantine-cut (one disk and two, four ends:
  the fourth keeps the index drive's names and ordering points, none of its unflushed bytes), in
  ctest.
- strata:74963c89 F1: `flush_journal()` records the last bundle published before each journal
  flush; `unlink_through` stops there. Mutants: retire-unflushed (F1), activation-unflushed
  (F6), release-unflushed split into release-stale-unflushed and release-superseded-unflushed
  (F9). Table rows' states, F7's note on D197 row 7, CHANGELOG.
- Confirmations so far: F1=261208-164821-b35650 (mutant probe; a fails-without once release-cut
  passes at the head), F5=261208-164354-d31a95 (release-cut 8 with the damage check: F4's
  "missing file" reopens expected as FAIL until core's fix), F6=261208-164823-22a93e; F2, F3,
  F4: blocked. Not evidence yet: the head fails release-cut, mid-cut, kill-cut and
  quarantine-cut by F2-F4.
- Reviewer's probes 261208-145320-484280 and 261208-152231-20f97c: still queued, not read.

Round 3 (D197, V5: table first, class sweep, one re-review), strata branch:
- strata:102e319a A6 table first (group-close.md "strata's head never passes the journal's
  flushed log"), committed before code; strata:ecea6bb8 the table at the swept state.
- strata:777b2da1 the class sweep: `group::commit_at(head, commit)` flushes the journal device when
  `head` > `manifest().applied_index`, then commits; every group site goes through it (checkpoint
  commit and pin, flight pin, stale and superseded releases, close's release, install activation).
  Tests: `running-cut` (F2's probe; the coin's "turn log lost this group" counted apart, for
  journal-running-cut) and `release-cut` (A7: superseded, stale, install; each cut end).
  Mutants retargeted (`commit_at(0, ...)`); new `release-unflushed`.
- strata:4374193a msg-1: merged xapiand's refound head strata:418c8bb6.
- strata:23b6e89a refound_cost `release` mode (F3's release cost).
- Probes read whole: 261208-104246-79fbdd (release mode: 1.00 flush, 21.3 of 23.1 ms per group);
  261208-104249-ef1899 (release-cut 2 at release-unflushed: 20 FAIL, killed); 261208-104112-c02956
  (running-cut 2: 54 cases ok, 0 turn-log losses; release-cut 2: status 1, 4 FAIL, all the install
  case at the index-drive and coin ends: the learner reopens at P_H = 0 under the journal's base 7;
  the job's exit 0 is its sh loop's, not the test's).
- strata:4878322a the stage fix: `stage_image` flushes the index device after a complete, checked
  stage, before `validated` (consensus records the image as the journal's base on that answer).
  Table row added, rule text fixed (two records move the journal's base: a checkpoint's
  publication and an install); mutant `install-unflushed`; CHANGELOG names D197's sites.
- strata:2e2194fc `close-index-unflushed` anchored (its text matched the new flush too).

Round 4 (lead: the install path's V5 sweep, table first):
- Attribution read whole: 261208-115749-697ae3 (current pins) and 261208-115751-e78134 (D198 pins:
  journal 6aa7ec3, completion 70f2742, faultlab 1e9cf69) each 28 FAIL, all "[release cut, install,
  both by the coin]" (22 "P_H = 0 below the recovered log's base (7, term 1)", 6 "the bundle is
  past strata's durable head"); running-cut 32 ok in both (14 turn-log losses at current pins, 0
  with D198). Strata's, not D198's. Site probe 261208-115755-2761e5 (an ordering point after
  `ix.install`): release-cut 256 0 FAIL of 2304. Cause: the activation's rollover lands its
  manifest by a rename that a plain `sync_directory` does not order, so a cut keeps the later
  removals (stage marker) and loses strata's install.
- strata:dd61f3d2 the install-path table (group-close.md "The install path on the index's
  device"), committed before code: 13 rows, 4 without ordering in plain mode.
- strata:fd9565c6 the fix: ordering points (`order_files_and_directory`, a barrier, not a device
  flush) after `ix.install`, after the staged manifest's removal (was `sync_directory`), and at
  `sweep`'s start before the marker's removal (covers the renames, `clear_damaged`, and
  `mark_damaged` on the two damage paths). Test `install_test plain` (activation cut at each op
  and after its end, coin, 8 seeds; a damaged stage's activation, 64 seeds). Mutants:
  install_mutants `install-unordered`, `holder-unordered-plain`, `sweep-unordered` (plain);
  refound_mutants `activation-unordered`. `holder-unordered` retargeted.
- Cancelled superseded at 894eb94c: c9b45b (release-cut 8), 9ede8d (crash seeds). Read whole:
  4451ad release-unflushed killed (release-cut 2, 16 FAIL); 8d1929 install-unflushed killed (4
  FAIL, index-drive and coin ends); 9bccc8 close-unbarriered killed (close-cut 16, 74 FAIL).

- Probe 261208-122633-550f64 at fd9565c6 (read whole): install_test all ok (plain: 240 activation
  cuts over 28 ops, 64 damaged-stage cuts, 44 marked); release-cut 256: 2304 cases ok, 0 FAIL.
- strata:90384831 `activation-unordered` runs release-cut 64 (about 1 in 9 coin seeds fail).

## Next

1. Done: the 8 mutants rerun at strata:58ec681a, read whole, the same FAIL counts as round 4's
   (a0b971, 00daff, eef36e, 185c8a, 1ab6f3, 6f74ea, 18a36e, 066461). The docs-only commit
   strata:58ec681a (A4's table) staled the round-4 mutants: `campaign` moves a script-applied
   mutant with any change to the file set, docs included, while `job submit` called them identical
   (it returned the old ids; resubmitted with --force). Tool issue for the lead to route.
2. CI at strata:90384831 (run 48155915684; 58ec681a is docs only, no new run): 10 of 11 jobs
   green, linux-x86_64-gcc failed one test, group_catalog_attach "five groups opened while the
   first wrote: 5, 0 writes" (a timing check: a writer thread must land a write while five
   groups open, 0.02 s). The same job passed it in run 48114036222 and main's CI is green.
   Failed job rerun once on GitHub; probes 261208-141604-746479 (attach x500 at the head) and
   261208-141606-979cad (at main 85c64fba) say whether it is a flake and whose.
3. The whole-mechanism re-review (the lead's, V5 at max), the install path's table included.

## Evidence

Round 6, strata:8d56bf06 (the brief's table; ids are 261208-). A mutant job's exit 1 is its
mutant killed (the lead read the FAIL lines). A4's rerun at 8d56bf06 is queued.

| Criterion | Evidence |
|---|---|
| A1 | 203614-5aaafa; fails without: 083134-8f6bbf, 112957-fb397a |
| A2 | 203614-5aaafa; fails without: 203650-822ae7 |
| A3 | 203614-5aaafa; fails without: 203650-822ae7, 203654-84271d, 203657-9eebe2 |
| A4 | 221412-49223c (rerun of 123805-d89abe at 8d56bf06, base 941e2e7a; queued); docs/mechanisms/group-close.md. Reduction is strata-flush-cost's (D199) |
| A5 | 203819-a98b06 (suite), 203634-08401a; fails without: 203810-29122e, 203814-6fc278 |
| A6 | docs/mechanisms/group-close.md at strata:58ec681a: "strata's head never passes the journal's flushed log" (D197 commit sites, 11 rows) and "The install path on the index's device" (13 rows, table first at strata:dd61f3d2); every file:line checked against the head |
| A7 | 203617-aed11a, 203621-eeba2f, 203625-111734, 203629-5bc1e6; fails without: 203701-5085a6, 203704-a6d4f0, 203708-aca015, 203711-76d592, 203715-1d6f0e, 203719-4abb67, 203723-b70ca6, 203727-2224ae, 203731-9ce193, 203736-4682c0, 203740-6c0d35, 203744-4a680a, 203748-4b4a84, 203752-3d38c4, 203756-9aa9bd, 203800-683528, 203805-fd39f5 |

Review findings (round 5, each by its mutant's fails-without at 8d56bf06):

| Finding | Evidence |
|---|---|
| F1 | 203711-76d592 |
| F2 | 203719-4abb67 |
| F3 | 203723-b70ca6, 203727-2224ae |
| F4 | 203731-9ce193, 203736-4682c0, 203740-6c0d35, 203805-fd39f5 |
| F5 | 203748-4b4a84 |
| F6 | 203708-aca015 |

## Messages

- msg-1 (lead, merge xapiand's refound head strata:418c8bb6, group_close_mode_test's fixed bound): merged at strata:4374193a, before the round's suite (the suite at a6e6973b failed group_close_mode_modes, job 261208-090455-a21c2c).
- Lead's F2 ruling (the base run 261208-102151-27eeac fails the same 3 of 8 "turn log lost this
  group", k 0, coin end): pre-existing and journal-side, quest journal-running-cut; not fixed
  here. running-cut is in ctest with that failure counted apart, and 27eeac (19 "index older" and
  the journal-older refusals at the base) is D196's fails-without for it.

## Blocked on

Nothing. (Round 5's F2-F4 file-set block cleared: the lead widened the set.)

## Rulings I made

1. Base on strata-refound-build's head (411c5956), not 9748b770: its later commits carry the
   mutant runner by case (`refound_mutants.py`), which A2's mutants need.
2. The flag is `closing_` read once per `sync_and_commit`, not a second flag: every close orders,
   and a checkpoint racing the close's start flushes both sides or neither.
3. Flushes in every mode: completion's IO does not name its mode, and the re-found already paid
   them in full mode. Full mode's dirty close: +1 host and +1 directory sync (group-close.md).
4. Mutants retargeted to the new lines: `close-unbarriered` (journal before), `close-index-unflushed`
   (index after, one line now), `close-flush-early` (journal flushed once at close's start).
5. The close mutants keep their names (docs/design/ names them, outside the file set); their
   strings now drop the unconditional flushes. A3's jobs name close-cut / checkpoint-cut as the
   case; their default case stays the base's "crash plain".
6. A4 prices the flushes by the time inside the flush calls as well as wall time: the bench's
   wall time includes the harness's consensus timing, which would hide a few ms. The machine has
   one drive, so "two disks" is two directories on one APFS volume; the flush count per device is
   the mechanism's, the time is one drive's.
7. D197's one path is `commit_at(head, commit)` with the head the commit records: `b.position`
   for a checkpoint, a flight's pin and an install, `applied()` for a release. It reads the
   durable head from `manifest()`, so it holds no state and a commit that keeps the head (a pin at
   the bundle, a release at the checkpoint) flushes nothing.
8. No index flush after a release or an install's activation: a lost release leaves P_H at a head
   the journal's base never passed, and a lost activation leaves the complete stage, flushed
   before `validated` (ruling 10), which the binding accepts (group-close.md).
9. A6's table went in first (strata:102e319a) without a separate design-check stop: the lead's
   assignment ordered table, then sweep.
10. Round 3's install FAIL (c02956) is D197's other direction, in the quest's class ("index older
    than the journal"): the journal's base moves on a learner's `validated` with the stage in the
    index drive's cache. Fixed at the stage, not the activation: the answer is what lets consensus
    move the base, and the activation's own loss already falls back to the stage.
11. The running-cut ctest case needs no expected-failure mark: the coin's "turn log lost this
    group" is counted apart (printed, not failed) for journal-running-cut, and 27eeac at the base
    (941e2e7a) is D196's fails-without (19 "index older than the journal" refusals).
12. The install path's fixes are ordering points, not device flushes: every step after `validated`
    is on the index's one device, so a barrier (F_BARRIERFSYNC on macOS plain) orders it; the
    journal's side is `commit_at`'s flush, unchanged. No cost run: no device flush is added and
    an activation is not a hot path (one barrier set per install).
13. The fix is in install.hh, install_test.cc and install_mutants.py, outside the quest's file
    set: the lead's round-4 assignment names install.hh's `activate`, `stage_image` and `sweep`.
    The lead widens the file set (include/strata/group/install.hh, test/group/install_test.cc,
    test/group/install_mutants.py).
14. One ordering point at `sweep`'s start (only when a marker is there), not one per caller: it
    orders every caller's state (an activation's renames and `clear_damaged`, either damage
    path's `mark_damaged`) ahead of the marker's removal. `sweep`'s own `sync_directory` after
    the marker stays: the other names' removal needs no order (no marker vouches for them).
15. The stage start's marker removal and the stage's marker rename need no ordering: a marker
    there never names the journal's base, and one a cut keeps without its bytes waits above the
    restored bundle (group-close.md rows 1-2).
16. F1 by the review's option (b), no flush added: `unlink_through` stops at the last bundle
    published before a journal device flush (`commit_at`'s, now `flush_journal`), so a retired
    file goes one checkpoint later. (a) would add a journal flush per unlinking checkpoint or
    release (about 20 ms each on this drive, A4's numbers).
17. `opened()` returns false on unexpected damage after its own FAIL line naming the reason, so
    nothing runs on a damaged replica; a damaged reopen prints two lines (the reason, the
    caller's).
18. The value check forgets the node's applied record past the flushed floor at each cut (a
    plain cut may lose those entries and the reopen reuse their indexes) and refills it through
    the restored bundle, which the reopen does not apply again.
19. F7 (D197 row 7, group.hh:1714): no test builds a close whose publication consensus refuses
    (not Busy) after applies passed the head; the row says so, with the review's surviving
    mutant job 261208-143607-10755f. Not killed, not shown redundant.
20. F9: `release-unflushed` split per site; `close-unbarriered` keeps its name (docs/design/
    refound.md, outside the set, names it); `activation-unordered` and `install-unordered` stay
    one edit in two runners (refound_mutants.py, install_mutants.py each run their own case).
21. test/group/mutants.py (outside the set) holds 14 texts that match nothing at 58ec681a
    already: pre-existing, not touched.
22. F2 by the callback (option a): one place, no flush unless a name goes. A re-found's open may
    flush twice (the callback's and 314's); rare, left.
23. F3 keeps `sync_directory` after the new ordering point: "durably" stays true in faultfs's full
    mode, where an ordering point does not settle names.
24. F4: retention's gate (`sync_inherited()`, called from index_checkpoint.hh:142, outside the
    set) is now an ordering point over the inherited log, not a durable sync: the same call or a
    stronger one on every PosixIO (macOS plain barrier_fsync vs fsync, full F_FULLFSYNC both,
    Linux fsync both), the inherited head stays owed, and `sync_dir` keeps the durable sync. It
    keeps index_test's pinned count (A2: "the first removal pays one sync of the log and the
    directory", 2 syncs, index_test.cc:718, outside the set) with reclaim taking it as ordered.
    docs/design/sync-at-first-commit.md (outside the set) still says "sync" for the gate.
25. A failed reclaim ordering point stops the round (files stay queued, no fence), as a failed
    removal does; under an owed inherited head it is the gate's, which fences (D4).
26. release-cut and running-cut stay two disks: one disk needs world.hh's `add_joiner` to take a
    layout (outside the set). close-cut, checkpoint-cut and the four removal cases run both.
    Superseded in round 5b: the lead added world.hh; both run one disk and two.
27. defer_io's extra mutation is fixed in the code, not pinned: the point it adds was redundant
    (the next edit's leading point had ordered the head). The lifecycle table went in first
    (strata:a73e1bd3) without a separate design-check stop: the lead's assignment ordered the
    fix and the resubmission in this round. The design lens should read that table.
28. Merge outputs and requeued posted deletes leave `reclaim_ordered_` as it is: no head named a
    merge output, and a requeued file was ordered before its post.
29. Round 6 adds row 12's two mutants (`unlink-unbarriered`, `found-unflushed`, strata-refound-build's)
    to the fails-without, for A5: the merge's rows are the found path's, and they check both of
    row 12's ordering points at this head.
30. The lead widened the file set with include/strata/core/index_checkpoint.hh: strata:201eda36
    changed it (+1 line, F4's retention gate, ruling 24).
31. C1's fix is one path, not the review's early-return point: `mark_damaged` runs its tail
    (ordering point, directory sync) whether or not the marker was there, so the restart's twin is
    the first run's, full mode's sync included. Cost: one point and one directory sync on a
    damage path that finds the replica already marked.
32. C5's fix is in refound.hh (in the set), not a shared helper in refound_marker.hh (outside it):
    two lines that repeat `write_marker`'s tail.
33. N2 reached by a failed close checkpoint, not a refused publication: the fit check
    (group.hh `made.fits`) throws without fencing, so `release_pins_held` runs with strata
    applied past its head. The voter's pool is sized from its own bundle (log bound + bundle +
    256 bytes) at a reopen before the learner joins; world.hh gains `node::replacement_pool`.
34. `found-empty` retargeted to main's `source{encode(base), ...}`: main's merge left its text
    matching nothing (pre-existing at strata:9b0735aa); not part of this round's evidence.
35. The table's columns now name plain (one disk and two), full and the restart twin per row,
    as the lead asked; F-numbered state text kept.

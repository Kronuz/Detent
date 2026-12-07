# journal-delete-power-atomic review: durability (and correctness), round 2

Commit: journal:909f158fd169d35a2d2ed520caec8a872ffb28e1
Verdict: APPROVE
Date: 2026-12-07

Round 1 was at journal:226ccee (CHANGES: D1, D2, G1). This round reviews journal:13f7578..909f158
with 226ccee..909f158 as the fix: 416c509 (the delete's first flush, `Host::Order` reduced to
`none`/`ordered`, the late-close and split tests, the docs), 909f158 (Cost and CHANGELOG, docs
only) and c02e032 (main merged, turn_log.h only, outside this mechanism). Because `Host::Order`
changed, I re-read the whole delete and commit-ordering mechanism: `delete_group` (host.h:347-376),
`commit` and `remove_orphans` (host.h:545-614), `mark_lost` (host.h:789-807), the IO calls each
order maps to (completion posix.h:255-300, posix_sync.h:222-285), and `host_table.h`'s
`partition`/`resolve` (nodes only split; no merge exists).

## Evidence I relied on

Read whole, at journal:416c509 (909f158 adds docs only):

- 261207-044217-c779fc `crash_plain`: 7 kinds, 0 failures; the three late-close kinds give 138
  whole, 62 gone from cut 1. 261207-044220-c94271 `crash_finish_plain`, 0 of 43,421 failed.
- 261207-044223-7fc15c `crash_split_plain`: closed (24 mutations) and released (14), the root
  split in the delete's commit, 0 failures.
- 261207-044243-34fb26 full `crash`, `crash_finish`, `refused`: 0 failures.
- Fails-without: 261207-044236-b4be76 at journal:370af35 (no flush): the late kinds fail at cuts
  1-6, 9-11, 17, 19 (114 checks); 261207-044240-f9d424 at journal:9f9dab6 (226ccee's
  before/around plus the flush): released split fails at cut 14 (5 checks), D2 exactly.
- Suite 261207-044319-a5fdc7 and the A3 benches, as `campaign status` lists them; not rerun.
- 261207-085745-def655 (fix) and 261207-085752-dd5aa2 (main): strata `crash plain power equal`,
  each case of seeds 1-41 in its own process (risk 5, below).

## What I checked myself

Scripts in `.scratch/detent/review-journal-delete-power-atomic-durability-r2/` of the home
checkout: `mutant.sh none|barrier|dirsync|noflush CASE...` (host_delete_test built with the
delete's first flush replaced) and `run.sh`/`probe.cc` (round 1's probe, `slot_files` renamed).
All jobs at journal:909f158.

Risk 1, every cut after an unflushed close. faultfs counts the flush as mutation 1, so cut 0 is
before the delete wrote anything (the close's own tear, Ruling 7) and every cut from 1 finds the
close settled: c779fc has no `lost` from cut 1 for the group's own close, its deferred close and
a mate's close. The flush is `F_FULLFSYNC`, device-wide, so it covers every earlier commit of the
slot, the mates' included; nothing writes between the flush and step 2's `.pending` files except
`remove_orphans`, which the first ordering point orders. No `lost` at the fix is the delete's.

Risk 2, Order. `Order::ordered` is passed only at host.h:369 and :375 (`delete_group`) and :806
(`mark_lost`, only when it finishes a `deleted` entry); `update` and `commit` default to `none`,
whose path is unchanged (`sync_files`, `sync_directory`). An ordered commit makes the `.pending`
sync an ordering point (files and directory, so orphan removals too) and the post-rename
directory sync another, so a split node's removal (host.h:588-595), step 3's removals and step 4's
rename all follow the renames. `partition` only splits and `resolve` keeps a node until both
children are covered, so a cut before the removal is durable keeps the old node or the children,
never one child alone. Step 4 rewrites the same entry with `mark` changed and cannot split (Ruling
8); the finishing open's commit takes the same ordered path. No caller changed order by accident:
226ccee's `before` and `around` both became `ordered`, which adds one ordering point to
`before`'s callers and none elsewhere.

Risk 3, the finishing open and N1. host-delete.md:136-141 now says the open's finishing commit
orders its removals and rename after a power cut, and that a kill followed by a power cut in the
finishing open is open in both modes. Both are exactly true at the head:

- 261207-091123-949acf (plain): killed at mutation 7 (step 2's rename, before its ordering
  point), the finishing open cut at 14 of 18 mutations keeps artifact removals without the
  rename: "a whole group keeps every artifact" and `recover failed: faultfs open: ENOENT`
  (259 checks). 261207-091126-cca8f6 (full): the same kill, open cuts 2-4 (49 checks). Round 1's
  parent run (4cd435) failed in full mode too, so it is pre-existing as the doc says.
- crash_finish_plain (c94271) covers the power-cut-only path: 0 failures.

Risk 4, cost. The flush is the minimum on macOS plain for the promise this quest states, and
redundant in full mode:

- 261207-091113-b4fcd5: an ordering point (`order_files_and_directory({})`, one
  `F_BARRIERFSYNC`) in place of the flush. The late kinds fail at cuts 2-6, 9-11, 16, 17, 20
  (108 checks, "the turn log lost this group"). A barrier orders the delete's writes after the
  close's but does not make the close durable, so a cut that keeps nothing of the delete still
  shows the close torn. Strata's two-disk sweep needs that close settled once the delete starts.
- 261207-091116-147392: a plain directory fsync in place of the flush fails like no flush at all
  (cuts 1-2, 4-6, 9-11, 17, 19-20; 114 checks). An fsync of the slot's files is the same
  call class, which leaves bytes in the drive's cache. `F_FULLFSYNC` on one shard file instead of
  the owner file is still a device-wide cache flush on APFS, at the same cost.
- 261207-091120-ecc688: no flush at all, full mode: `crash` and `crash_finish`, every kind the
  late closes included, 0 failures. Every full-mode sync is already `F_FULLFSYNC`, so the close's
  commit is durable when it returns. The flush is the whole of the full-mode regression (106 ->
  128 ms). Linux is the same case: plain `fsync` reaches the medium, and the flush is a `syncfs`
  of the whole filesystem, whose cost grows with other writers' dirty data (unmeasured, as the
  doc says).

So the cheapest correct alternative is a flush only where a sync stays in the drive's cache
(macOS plain). That saves about 21 ms per full-mode delete and a `syncfs` per Linux delete. It
needs Host to see whether its IO's syncs are durable, which is a completion change outside the
file set (Ruling 9). It is an option for the owner, not a defect: the found's flushes follow the
same every-mode shape. On macOS plain, skipping the flush when the slot has no unflushed commit
since the last device flush saves nothing in strata's flow, where a close always comes before the
delete.

Risk 5, strata attribution. I compared def655 with dd5aa2 by case and cut. At the fix, 20 failure
lines are not at main: seed 17, two disks, none and quorum, index cuts 1-5 and 14-18. At main,
650 lines are not at the fix, all "the journal holds no group under strata's durable head". The
aborts (exit 134) are identical. In each script's single-cut runs, main fails seed 17 two/none
index cuts 1, 2 and 14 with the same messages the fix gives ("records equal a replay", "the turn
log lost this group", a P_H 5 refusal), and fails cut 19 where the fix passes. The fix-only lines
depend on process history; they are not the fix. I did not run cuts 3-5 and 15-18 or quorum
alone: this is a spot check of the class, as asked.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| D1 | no (resolved) | defect | Round 1: a delete after an unflushed close kept the close's rename over torn bytes. 416c509 flushes the device as the delete's first mutation; `crash`/`crash_plain` gain three late-close kinds. | c779fc passes; fails without at 370af35 (b4be76, 114 checks); a barrier or a directory fsync in place of the flush also fails (b4fcd5, 147392) | Done: the test is `host_delete crash_plain`, late kinds |
| D2 | no (resolved) | defect | Round 1: a `before` commit that split removed the split node after a plain directory sync. `Order` is now `none`/`ordered`, and the post-rename directory sync is an ordering point in every ordered commit. | 7fc15c passes; fails without at 9f9dab6 (f9d424, released, cut 14) | Done: `host_delete crash_split_plain` |
| G1 | no (resolved) | gap | Round 1: A3's docs and CHANGELOG were missing. host-delete.md Cost has the strict before/after table, group-lifetime.md's power table is remeasured with 0 torn and no stale `delete_tear` text, and CHANGELOG 2026-12-07 has the entry. | `git show 909f158:docs/mechanisms/host-delete.md`, `:CHANGELOG.md`, `416c509:docs/mechanisms/group-lifetime.md` | Done |
| N1 | no | defect | Kill then power cut in the finishing open. It is pre-existing and now documented exactly (host-delete.md:136-141), and it is still open in both modes. The one-line fix is an ordering point before `remove_artifacts` in `mark_lost` when a `deleted` entry has `mark < high`. | 949acf (plain, 14 open cuts), cca8f6 (full, 3) | Owner's call: fix it with `probe kill_finish` as the test, or keep it on the hunt list |
| N2 | no (resolved) | nit | Round 1: the full-mode directory fsync was unstated. host-delete.md now says each ordered commit syncs the directory once more on every platform. | host-delete.md, Ordering | Done |
| N3 | no (resolved) | gap | Round 1: A1b's seed 1 was a thin proof. At the fix, seeds 1-41 show 0 `marker 1` refusals (7ebfcd, per the journal), and the per-case isolation leaves no failure that main lacks under the same history. | def655, dd5aa2 (risk 5 above) | Done |
| N4 | no | gap | The flush runs in every mode, but it is redundant where syncs already reach the medium: macOS full (about 21 ms per delete, all of the full-mode regression) and Linux (a `syncfs` of the whole filesystem, unmeasured). | ecc688 (no flush, full mode, 0 failures) | Option: Host learns from completion whether its syncs are durable and flushes only where they are not. Keeping it as is is also fine, matching the found. |
| N5 | no | nit | `delete_group` erases a staged close (host.h:360) before the flush (host.h:367). If the flush throws, the delete fails with nothing written but the staged close is gone, so the group stays released instead of closing. | host.h:360, 367 | Erase it after the flush, or say so |
| N6 | no | nit | The `delete_group` comment (host.h:349-351) credits only the ordered commits for "all of it or none". The first flush is what holds it after an unflushed close. | host.h:349 | Name the flush |

## Not run

- The suite, sanitizers, CI and the A3 benches: relied on through `campaign status`, not rerun.
- Real-device `F_BARRIERFSYNC` and `F_FULLFSYNC` behavior: every crash result is faultfs's model.
- Linux cost of the flush (`syncfs`).
- Kill then power cut followed by turn-log segment reclamation in the reopened process. By
  reading, `TurnLog::reclaim` runs after a turn's barrier, which orders the killed process's
  rename first, so I did not probe it.
- Strata cuts 3-5, 15-18 and the quorum level, each run alone.
- This reviewer ran as a subagent, not a session of its own, so no session title applies.

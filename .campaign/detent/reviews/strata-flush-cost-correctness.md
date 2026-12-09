# strata-flush-cost review: correctness (durability)

Commit: strata:1ec987cd2c4c545b69d3186562fb605b0081ac2e
Verdict: CHANGES
Date: 2026-12-09

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

The code is right on every path I probed: no cut in any layout or mode refuses a reopen, and no
release moves the head. The one blocking finding is in the mechanism doc. Its older tables still
describe the code before D199 and contradict the new rule table on a durability claim. The fix is
text only.

## Evidence I relied on

- 261209-012900-01d5d1 (done, read whole): close-cut 41 (656 cases), checkpoint-cut 16 (128) and
  rule-table, 0 FAIL, on one disk and two. Every cell of the rule table is printed by value and
  matches the doc for the six sites the test drives.
- 261209-012925-a48a39 (done): A4's cost. It is not my lens and I did not read it.
- Not yet finished when I wrote this: 261209-012901-99aff3 (release-cut 256, running-cut 32),
  261209-012902-0ba4f4 (quarantine-kill-cut, refound-kill-cut, held-cut 8), 261209-012903-c79bb4
  (crash 1-41 plain), the mutants 261209-012908/010/011/012/013/015, and the suite
  261209-012916-f419e5, which was still running. My probes below cover the same cut families at this
  commit. Land still waits for those jobs.

## What I checked myself

Scripts are under `.scratch/detent/review-strata-flush-cost-correctness/`: `probe.sh MODE BUILD` and
`waitcut.pl`. Each job runs in its own slot. It patches the checkout, builds `group_refound_test`,
runs the cases and restores the files.

| Probe | Job | What it does | Result |
|---|---|---|---|
| full (Q4) | 261209-013743-582043 | Every plain cut family runs in full mode with the loop naming `full`: close-cut 8, checkpoint-cut 8, release-cut 32, running-cut 8, held-cut 8, retire-cut 4, mid-cut 2, kill-cut 2, quarantine-cut 4; one disk and two, every end. | Every reopen is sound and replays. The only FAILs (256) are the plain cases' by-value device-flush counts, which are 0 in full mode by design. 0 other FAILs. |
| unbarriered (Q3) | 261209-013744-7d88c7 | `settle` issues nothing on one device. The same families run in plain mode, plus `crash seed=1-4 plain one`. | 0 FAIL in 2,016 cases. On one device the barrier carries no weight in the crash model (N2). |
| misnamed (Q2) | 261209-013745-1ce664 | The loop names `one_device` on two disks. | 213 refused reopens on two disks: "the journal is older than the index", "the index is older than the journal" and "the journal holds no group" (running-cut 144, release-cut 53, retire-cut 16). The model tells a barrier from a flush, and the doc's warning about misnaming holds. |
| waitcut (Q5) | 261209-014041-ced09d | release-cut's superseded and stale cases cut power while the release waits, before the next checkpoint. The voter reopens and replays, and its first checkpoint must release the pins the cut left, at strata's head. | release-cut 64: 1,152 cases, 0 FAIL. |

Answers to the five questions:

1. **The rule table against the code.** Every group-issued device call goes through `settle(io)`
   (group.hh:1326). `commit_at` (group.hh:1320) settles J only when the head moves. The checkpoint
   (group.hh:1309) and the stage before `validated` (group.hh:1813) settle I. Recovery's first removal
   (group.hh:1460) and the re-found target's marker unlink (group.hh:339) call `settle_journal`.
   Releases issue nothing and gate on `head_moves()` (group.hh:1693, 1712, 1777). The marker
   (refound_marker.hh:157, refound.hh:114) keeps its flush in every layout. So the code issues
   exactly the rule table's cells, and the Restart column matches the code.

   The rule table does not match the doc's other two tables. The 24-row removals table and the D197
   test notes were not updated (F1). Rows 3 and 12 are not driven by `rule-table`. They share
   `settle_journal` with the commit's J cell, so code inspection covers them.
2. **One-device detection.** Nothing is detected. The host names the layout on `loop::durability`
   (R1), and the default is two devices in plain mode. Symlinks, bind mounts and tmpfs are therefore
   the host's call. tmpfs promises nothing against a power cut in any layout. The safety rests on
   naming, and misnaming refuses reopens (misnamed probe).

   Two APFS volumes in one container have different `st_dev` but share one drive, so a barrier, a
   command to the drive, would order both. That is Apple's documented semantics, untested here
   because faultfs models one volume. The doc does not say whether "one device" means one drive or
   one filesystem (N3). A layout changed after open is read at every site, unsynchronized (N6).
3. **Does a barrier order what the rule needs?** The chain on one device is:
   - the journal's turn, fsync'd and then `F_BARRIERFSYNC` per turn (D198);
   - settle J, which fsyncs the directory and issues `F_BARRIERFSYNC`;
   - strata's commit, behind its own leading ordering point, with the rename after it;
   - settle I, which fsyncs the index directory and issues a barrier, so the directory entry goes
     ahead of the publication.

   This holds on macOS only on an internal Apple SSD. completion's barriers.md says the order is
   guaranteed there and undocumented on external drives, Fusion and AppleRAID sets, disk images and
   VMs. Plain mode's own turns already rely on the same barrier, so D199 adds no new assumption, but
   it does replace D197's `F_FULLFSYNC`, which works on any drive that honors a cache flush. On
   Linux, `order_files_and_directory({})` is a directory fsync. That fsync can be a no-op on XFS for
   a clean directory, but every turn's fdatasync and strata's syncs are durable on their own, so the
   order holds through durability.

   Where the order holds only by assumption:
   - macOS plain on anything other than an internal Apple SSD;
   - FreeBSD UFS, where no cache flush is issued. This was already true before D199, whose flush was
     the same directory fsync there.
4. **Full mode.** The syncs at every site already flushed the device:
   - The publication is a turn written and then data-synced with `F_FULLFSYNC` (journal
     turn_driver.h TurnBarrier), so it is durable when it returns. This covers rows 1 and 2.
   - strata's commit syncs are full.
   - The journal's open orders the newest segment with a full flush (turn_log.h:68, L7). This covers
     rows 3 and 12 after a kill.

   The full probe confirms all of this by cut.
5. **Pin releases.** No release can leave a removal unordered. A release commits only when it keeps
   the head, and its reclaim sits behind row 16's ordering point. A pin that waits keeps bounding
   `unlink_through` through `sources_->pins`. A cut while a release waits leaves a stale pin, and
   the next open's first checkpoint releases it at that checkpoint's head (waitcut probe, held-cut).
   Retention is longer than before D199: until the next checkpoint, not "at recover". This is
   intended, and the rule table's Restart column states it.

## Findings

| ID | Blocking | Kind | Where | Finding | Evidence | Fix |
|---|---|---|---|---|---|---|
| F1 | yes | gap | docs/mechanisms/group-close.md:303-305, 314, 274, 383 | The removals table and the D197 test notes still describe the code before D199, and they contradict the rule table. (1) Rows 1-3 and 12 name `flush_journal`, which no longer exists, and a "journal device flush" in plain mode on one disk and two, with stale line numbers (group.hh:1314, 1435, 328). (2) Row 1's Full column says "the flush is a device flush in every mode, and the publication's turn is not synced". The rule table says full mode issues nothing because "a publication is a turn's write and data sync, durable on return". The full probe and journal's TurnBarrier back the rule table. (3) Line 274 says "A head-moving release flushes the journal's device (checked by value)", but no release moves the head now. (4) Line 383 says "`held-cut` cuts after a close whose release moves strata's head". A reader of the mechanism doc cannot tell which durability claim holds. | `grep -n "flush_journal\|head-moving release\|release moves strata\|publication's turn is not synced" docs/mechanisms/group-close.md` at strata:1ec987cd returns lines 274, 303, 305, 314 and 383, plus line 135. Line 135 is the cost paragraph that is labeled "before D199", and it is correct. | Rewrite those cells as `settle_journal` (the rule table's cell for the layout), with row 1's Full column "none: the publication is durable on return". Update the two test notes. Confirmation: that grep returns only line 135. No code test is needed. |
| N1 | no | gap | test/group/refound_test.cc (cut cases) | Only the by-value `rule-table`, `crash` full and `refound-kill-cut` full show that full mode is safe without flushes. Every cut family (close, checkpoint, release, running, held, retire, mid, kill, quarantine) runs plain only. | Probe 261209-013743-582043 runs them all in full mode: 0 reopen or replay FAIL. | Cite 261209-013743-582043 in A1's row, or add a full pass to the cut cases (`name_full()` in place of `plain()`, the flush-count checks gated on plain). |
| N2 | no | gap | group.hh:1329-1330; refound_mutants.py `one-device-unbarriered` | On one device the barrier carries no weight in the crash model. Dropping it fails no cut, because the D198 ordered turns, strata's leading points and the publication's ordering point already order one drive. A2's "barrier dropped on one device" is therefore killed only by `rule-table` counting the call: the letter of A2, not proof that the barrier is needed. | Probe 261209-013744-7d88c7: 0 FAIL in 2,016 cases, `crash plain one` included. | The owner's call: keep it as cheap insurance on real hardware (it is per head move, not per turn), or drop it and save one barrier per site. Either way, the doc should say that the cut model does not need it. |
| N3 | no | gap | group-close.md, "The rule table" | The doc states the barrier's order as fact. It does not say that on macOS plain the order is guaranteed only on internal Apple SSDs (completion barriers.md), that "one device" means one drive (two APFS volumes in one container qualify despite different `st_dev`), or that FreeBSD UFS has no guarantee in either layout. | completion:9289796 docs/mechanisms/barriers.md, flush-mode.md | One sentence each, linking barriers.md. |
| N4 | no | gap | Xapiand src/database/shard_group.* (outside the quest's files) | strata::group's host, Xapiand's shard groups, names nothing on `loop::durability`. Detent does not use strata::group directly. Until Xapiand names it, every site keeps the costliest cell: two devices in plain mode, `F_FULLFSYNC`. That is safe, but D199's cost win does not reach the product, including Xapiand's `--full-flush-ordering` (full) mode. The journal's Next item 2 names this follow-up but places it in Detent. | `grep -rn durability Xapiand/src/database/shard_group.*`: no `loop.durability` set; Detent's sources contain no `strata/group/`. | Queue the naming in Xapiand (one drive or two, and the IO's flush mode) as a quest. |
| N5 | no | nit | refound_test.cc:1321-1331 | `rule-table` measures flushes against the full two-device run, so that cell's flush count is 0 by construction. A mutant that adds flushes there is still caught, through the plain two-device cell's share. | code | Measure against an absolute baseline, or say so in the comment. |
| N6 | no | nit | group.hh:226-227, 1327 | `loop::durability` is a plain member read at every site from chore threads. The comment says to set it before the groups open, but nothing enforces that, and a change after open is a data race. | code | Make it a constructor argument, or document it as read-only after the first open. |
| N7 | no | nit | catalog_transitions.hh:437, 510, 530, 637 | Present before this quest and unchanged by it: the catalog's `commit` hook can move strata's head with no journal settle (the D197 table's **no** row). | group-close.md D197 table | None here: it is outside the quest. Noted so nobody reads it as covered. |

## Not run

- Power loss on real hardware, APFS or otherwise. The barrier answers rest on Apple's and Linux's
  documented semantics and on faultfs's model.
- A model of two APFS volumes in one container, and any non-Apple storage.
- Linux and FreeBSD runs. They are CI's, and these are macOS faultfs runs of macOS calls.
- The quest's own pending jobs (A1 release-cut 256 and running-cut 32, held-cut 8, refound-kill-cut,
  quarantine-kill-cut, A6 crash 1-41, the A2 and A3 mutants, the suite). I did not wait for them.
  Landing does.
- A4's cost numbers (not my lens).
- `refound_cost` bench changes.

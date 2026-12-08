# journal-record-order: journal

State: ready to land but A3 (untagged: waits on campaign-v3 ref-credit); every job ended, read whole; docs at journal:10168c3 (docs only, code at journal:8ffd0ea)
Quest: .campaign/detent/quests/journal-record-order.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Fix round 1 (review .campaign/detent/reviews/journal-record-order-durability.md, Detent:17f24613).
Round-0 jobs at a257e79 superseded and cancelled (17 fails-without, 2 A3); its A4 after benches
failed to run (exit 125, slot moved: benches now run --fresh).

Fix commits (journal):
- R4 journal:3a2b81c: every table commit and replace_file end with sync_directory() after the
  post-rename ordering point. Same commit, R6's fault hooks: RecordingIO forwards
  order_files_and_directory (sync_fails arms the post-rename sync), split_orphan faults the 2nd
  directory call, sync_seam counts orders (2 per commit, 1 directory sync).
- R1 journal:08893ef: TurnLog orders the segment of the newest epoch's last item before its open
  record (L7).
- R2 journal:3fd7b29: a checkpoint record's turn is ordered, staged or sealed (`turn_order`);
  enqueue_turn asks only `flushed` for a founding (L8; F3's rule moved here).
- R5 journal:a99092d + journal:8ffd0ea: owned create reserves nothing, the manifest rename commits
  it; a directory without `manifest` takes a create over leftovers (Journal::create_leftover:
  lock, data file, pending manifests; Store admits them).
- R3 and cases journal:ca62b69: sweeps count acked steps (held(): full = acked or in-flight
  state, plain = prefix); cases killed_checkpoint, killed_reclaim, sealed, staged, owned_create;
  journal_shared_store split into _sync and _tasks (R6, ASan timeout).
- Docs journal:51d436c: rows L7, L8, O1's create, order 4; the delete's ordering points (msg-1).

Probe 261207-170922-c11644 (51d436c, whole suite, Release): 173 of 175 pass (sync_seam,
close_in_doubt, split_orphan, shared_store_sync 22 s and _tasks 24 s, every new case); only
owned_create failed: Store::create refused the leftovers ("bootstrap requires an empty
directory"), fixed in journal:8ffd0ea; probe 261207-175802-778efb checks it.

Mutants at 8ffd0ea (refs/mutants/journal-record-order/NAME): F1, F2, F3 by hand
(scratch hand_mutant.py, F*.json: their lines moved); F4-F7, R1, R4 by mutants.sh; R5 reverts
both R5 commits.

## Next

1. Nothing of mine. The lead credits A3 (campaign-v3 ref-credit: strata job 261207-181251-321206 at
   journal:8ffd0ea), creates the follow-up quest below, and lands: the head is docs only over
   journal:8ffd0ea, whose suite 261207-181404-0f06db, A2 head and CI 47969125234 passed.

At 23:30 (session 2's end, context spent): no quest job finished since 22:45. Four strict A4
jobs (e3f3d0, d4e046, 1847a1, 80230a) show "running", built at 22:23, never begun: quiet's
strict drain waits on the machine-wide light queue (115 queued). Every A2 fails-without and
A3 close-cut are still queued. Code and docs are done but the Cost section; journal:81b07da
(docs only) is the branch head, and the suite and A2 still count there ("ignores docs-only").

Session 2 (fresh contributor, after the 21:55 reboot), 22:40:
- hand_mutant.py applied only the last edit per file (each edit re-read the head's blob), so the
  F1 mutant journal:f8ee02e kept the pre-rename ordering point: close, commit_closes and park
  passed there (261207-181032-df39ee, 261207-181038-2d8200, 261207-181043-9c4b6e: exit 0, no
  failing cut; the jobs "failed" as fails-without). Fixed the script (edits accumulate per path);
  F1 is now journal:7a576b7 (sync_files before the renames, sync_directory alone after: main's
  unordered commit plus R4's sync). Cancelled the four queued F1 jobs at f8ee02e (T6-T10) and
  resubmitted T3-T10 at 7a576b7. F2, F3 have one edit each; the mutants.sh ones revert whole diffs.
- R6 had no fails-without: R6a journal:493eb50 (close_into_table marks nothing in doubt),
  R6b journal:34bb50a (commit removes no orphans), and sync_seam at the R4 mutant.
- A4 after plain run 1 (261207-181332-0daa62, 22:26, post-reboot): close median 1.401 ms,
  checkpoint 1.335 ms, against 0.435/0.467 and 0.758/0.834 before (15:09, pre-reboot). Before
  plain runs 3-4 queued after the reboot, interleaved with after plain 3-4, so the comparison is
  under one boot.
- A3 crash seed=1-41 plain 261207-181251-321206 (strata:9748b770, journal 8ffd0ea): "820 cases:
  ok", 0 FAIL lines, 0 "holds no group" refusals (counted over the whole refound.out).
- A4 strict jobs 261207-181337-e3f3d0, -181342-d4e046, -181347-1847a1 and -224508-80230a all
  show "running" (built, claimed 22:23) with no began time at 23:00: they wait for quiet's strict
  drain behind the light queue. Check began/ended for overlap before citing any of them.
- CI at 8ffd0ea: run 47969125234 green on all 9 platforms, linux-tsan included.
- Suite 261207-181404-0f06db: 175 of 175 pass, 0 FAIL lines. A2 head 261207-181009-777c40: 42 of
  42. Probe 261207-175802-778efb: 9 of 9 (owned_create both modes, journal and store tests).

Session 3 (fresh contributor), 23:35, code untouched (journal:81b07da head):
- Strict A4 so far: after plain run 1 261207-181332-0daa62 (22:26:04-22:26:06) and run 2
  261207-181337-e3f3d0 (23:19:38-23:19:40) done, exit 0, no overlap; 181342-d4e046 (after full),
  181347-1847a1 (before full), 224508-80230a (before plain 3) show "running" with no began time,
  224513-090404, 224516-c48f0c, 224520-bda578 queued. No before-plain run 1-2 post-reboot yet.
  Every A2 fails-without above (F1 T3-T10, R6a/R6b/R4) is still queued: nothing to read yet.
- DEFECT SIGNAL (lead): A3's close-cut probe 261207-181256-760a42 (strata:9748b770, journal
  8ffd0ea, `group_refound_test close-cut 16`) FAILED: 128 cases, 7 FAIL lines, 0 "holds no
  group" refusals: six "close cut, two disk, a write" seeds 3,4,5,7,11,14 "strata's durable head
  P_H = 5 is below the recovered log's base (6): the index is older than the journal", one
  (seed 16) "P_H = 6 past the recovered log's end E = 5: the journal is older than the index".
  A3's own criterion (crash seeds 1-41 plain, 261207-181256-321206) passed, 820 cases. Baseline
  at journal main 518a209 queued: 261207-233339-dc5dd0 (same command). If it passes there, the
  quest's ordering moved a close cut across strata's index/journal pair; if it fails too, it is
  pre-existing.
- CHANGELOG entry (scratch changelog.md) and the Cost section wait for the strict numbers.

Session 4 (fresh contributor), after the queue drained; code untouched:
- Every A2 fails-without ended and was read whole (grep FAIL; commit and `after` checked in
  `campaign job show`): each FAILs at its mutant with the value the finding names (lost group,
  torn artifact, "a's acknowledged close is durable", "a create where no manifest is succeeds",
  sync_seam's 3 failures of 57), except R1's killed_checkpoint plain 261207-181153-fe4de5: it ran
  at the R1 mutant and PASSED ("failing cuts: none", 0 failures of 15578): job state "failed".
  killed_checkpoint plain does not distinguish R1; killed_checkpoint full 261207-181156-9524d6,
  killed_reclaim plain 261207-181159-b0f676 and full 261207-181202-8ef433 do (R1's three).
- A4: all strict runs done, none overlapped another strict or exclusive run (checked over every
  job in the jobs directory). Cost section in record-order.md and the CHANGELOG entry at
  journal:10168c3: plain close 0.40 -> 1.38 ms (3.5x), checkpoint 0.75 -> 1.23 ms, create 0.51 ->
  1.44 ms, reclaim 0.55 -> 0.98 ms; full mode unchanged within noise (one run each, 20 ms p90
  spreads).
- A3 close-cut probe at 8ffd0ea (760a42, FAIL: 7 lines, 0 refusals) against main 518a209
  (dc5dd0, FAIL: 30 lines, 11 "holds no group"): pre-existing and improved by this quest. At
  main the log lists lost groups (status 3, "journal holds no group under P_H = 5"), "artifact
  metadata read made invalid progress" and "faultfs open: No such file": all gone at 8ffd0ea.
  What remains is only "close cut, two disk, a write": P_H = 5 below the journal's base 6 (seeds
  3, 4, 5, 7, 11, 14; main shows seed 2) and P_H = 6 past the journal's end E = 5 (seed 16; main
  seed 10): see "Proposed follow-up quest" below.

A2 fails-without (mutant, case, mode, row, job; each --after the head job): F2 layout_new plain T1 261207-181021-694ac1; F2 layout_repartition plain T2 261207-181026-397842; F1 (7a576b7) close plain T3 261207-224425-1c43ea; F1 commit_closes plain T4 261207-224429-c6af6b; F1 park plain T5 261207-224433-02dd71; F1 transition plain T6 261207-224437-b9ec9f; F1 block plain T7 261207-224441-13c636; F1 bounds plain T8 261207-224446-204e8a; F1 lose plain T9-T10 261207-224450-e878ee; F6 open_killed plain T13 261207-181108-a1a361; F6 open_killed full T13 261207-181113-c20169; F3 checkpoint plain L3 261207-181118-471f73; F3 block plain L3 261207-181122-2dbcb2; F3 sealed plain L8 261207-181127-202df4; F3 staged plain L8 261207-181131-1630c3; F4 segment plain L5 261207-181136-8142b8; F5 reclaim plain L6 261207-181140-5794f9; F5 owned_reclaim plain O2 261207-181143-e8d2bb; F7 owned_append plain O1 261207-181147-cfb2bc; F7 owned_checkpoint plain O1 261207-181150-9f6332; R1 killed_checkpoint plain L7 261207-181153-fe4de5; R1 killed_checkpoint full L7 261207-181156-9524d6; R1 killed_reclaim plain L7 261207-181159-b0f676; R1 killed_reclaim full L7 261207-181202-8ef433; R4 close full T3-R4 261207-181206-45588b; R4 commit_closes full T4-R4 261207-181209-922754; R4 park full T5-R4 261207-181213-a8ac20; R5 owned_create plain O1-R5 261207-181217-242952; R5 owned_create full O1-R5 261207-181222-0c234a; R6a close_in_doubt 261207-224636-29fd50; R6b split_orphan 261207-224639-040ba4; R4 sync_seam 261207-224643-99ab36

Finding to job (pass at 8ffd0ea; fails without), for `campaign accept ... --confirm`:
- R1: suite 261207-181404-0f06db; killed_checkpoint full 261207-181156-9524d6, killed_reclaim plain
  261207-181159-b0f676 and full 261207-181202-8ef433 fail at R1. killed_checkpoint plain
  261207-181153-fe4de5 PASSED at the R1 mutant (a failed fails-without job; it does not kill R1).
- R2: suite; sealed plain 261207-181127-202df4, staged plain 261207-181131-1630c3 fail at F3 (F3
  reverts R2's turn_order too).
- R3: suite; the strict full check fails at R4 (close 261207-181206-45588b, commit_closes
  261207-181209-922754, park 261207-181213-a8ac20, full).
- R4: suite; close, commit_closes, park full (the three above) and sync_seam 261207-224643-99ab36 at R4.
- R5: suite; owned_create plain 261207-181217-242952 and full 261207-181222-0c234a fail at R5.
- R6: suite (close_in_doubt, split_orphan, sync_seam, shared_store_sync/_tasks pass; CI
  47969125234 ASan green); close_in_doubt at R6a 261207-224636-29fd50, split_orphan at R6b 261207-224639-040ba4, sync_seam at
  R4 261207-224643-99ab36.
- F1: close 261207-224425-1c43ea, commit_closes -224429-c6af6b, park -224433-02dd71, transition
  -224437-b9ec9f, block -224441-13c636, bounds -224446-204e8a, lose -224450-e878ee, all plain at
  journal:7a576b7. F2: layout_new 261207-181021-694ac1, layout_repartition -181026-397842. F3:
  checkpoint -181118-471f73, block -181122-2dbcb2. F4: segment -181136-8142b8. F5: reclaim
  -181140-5794f9, owned_reclaim -181143-e8d2bb. F6: open_killed plain -181108-a1a361, full
  -181113-c20169. F7: owned_append -181147-cfb2bc, owned_checkpoint -181150-9f6332.
- A3 close-cut (not A3's criterion, which is the crash sweep 261207-181251-321206): at 8ffd0ea
  261207-181256-760a42, 7 FAIL, 0 refusals; at main 518a209 261207-233339-dc5dd0, 30 FAIL, 11
  refusals. Pre-existing, reduced by this quest; the rest is the follow-up below.

## For the reviewer: Host::Order is gone

The quest routes the ordering through `Host::Order` (D2 of journal-delete-power-atomic). F1
removes it instead: the table (A1) marks every table commit unsafe in plain mode (T3-T10), and
the delete's two commits (T11) were already ordered, so every caller would pass
`Order::ordered`. An enum with one value used everywhere is a second path that only invites a
new unordered caller; `commit` now has one shape, ordered. The delete keeps its first device
flush (host.h `delete_group`): it covers the slot's earlier unflushed commits that predate this
quest's ordering, and A4 does not measure it redundant. A4's cost of ordering every commit is the
close row (and create, which commits a create): before/after medians in record-order.md.

## Proposed follow-up quest: strata-close-flush-both-devices (the lead creates it)

Outcome: a plain-mode power cut after a `group::close` on two disks reopens the group, never
refused as "index older than the journal" or "journal older than the index".

Cause (read from strata:9748b770, test/group/refound_test.cc `close_cut` and
docs/mechanisms/refound.md, not yet reproduced with a mutant): a re-found's close flushes the
journal device before each checkpoint's strata commit and the index device after it
(`group::flush_around_commits`, set by `refound()`); a plain `group::close` does neither. With
the journal's close now durable on return (this quest's R4), a cut can keep the journal's record
(base 6) over an index drive that lost its commit (P_H = 5), or the index commit (P_H = 6) over
a journal drive that lost the checkpoint's log (E = 5). Each drive orders only its own cache.
Seen only in "close cut, two disk, a write" (a close that checkpoints a new artifact).

Repository: strata. File set: include/strata/group/group.hh, include/strata/group/refound.hh,
src/** the close path writes through, test/group/refound_test.cc, test/group/refound_mutants.py,
docs/mechanisms/group-close.md, docs/mechanisms/refound.md, CHANGELOG.md. Consumes journal at
journal:8ffd0ea or later (a pin bump after journal-record-order lands).

Criteria:
- B1 [job] `group_refound_test close-cut 16` (and 41) at the new journal pin: 0 FAIL lines, 0
  "holds no group" refusals; at strata:9748b770 plus this journal it prints the 7 FAIL lines above
  (the job at the old commit with `--fails-without`).
- B2 [job] The flush is the minimum: only a close that commits a checkpoint with a new artifact
  flushes (a clean close, deferred or not, writes and flushes nothing: docs/mechanisms/group-close.md's
  table), and a mutant that drops either flush (journal before, index after) fails close-cut.
- B3 [artifact] The close's cost in plain mode on two disks, before and after (strict), in
  group-close.md; one device flush each side per checkpointing close.
- B4 [job] The suite and the existing refound sweeps (seeds 1-41 plain) still pass.
Option for the lead: a journal-side fix (a close record ordered after the caller's files on
another device) is the owner's: ruling 7 here keeps the caller's other-device files out of the
journal's ordering (`flushed` covers them), so the strata side is the recommendation.

## Blocked on

Nothing of mine; what keeps the quest from landing is A3 only. A3 crediting is the lead's: reported to campaign-v3 (credit a job whose --ref
pins journal at the landed commit); A3 stays untagged, its strata jobs listed per commit below.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | `docs/mechanisms/record-order.md` (journal:dcedf1f before any fix; rows L7, L8, O1's create at journal:51d436c) |
| A2 | 261207-181009-777c40 (42 of 42); fails without: each row of "Finding to job" (all ended, read whole; 261207-181153-fe4de5 passed at its mutant, named there) |
| A3 | untagged until campaign-v3 credits strata jobs whose --ref pins journal: at journal:8ffd0ea, 261207-181251-321206 (crash seed=1-41 plain: 820 cases ok, 0 FAIL, 0 refusals) and 261207-181256-760a42 (close-cut 16, queued); at journal:a257e79, 261207-160815-409be6 and 261207-160817-82f700 (cancelled, superseded) |
| A4 | 261207-181404-0f06db (175 of 175); CI 47969125234 (TSan included); cost: record-order.md "Cost" (journal:10168c3), strict runs 261207-181332-0daa62, -181337-e3f3d0, -224513-090404, -224520-bda578 (after plain), -181342-d4e046 (after full), -224508-80230a, -224516-c48f0c (before plain), -181347-1847a1 (before full), no overlap |

## Result

Every table commit, the layout's replacement, checkpoint records, releases and reclaims, the owned
manifest and the open are ordered (docs/mechanisms/record-order.md; CHANGELOG 2026-12-08). Cost in
plain mode on macOS: close 0.40 -> 1.38 ms, checkpoint 0.75 -> 1.23 ms, create 0.51 -> 1.44 ms,
reclaim 0.55 -> 0.98 ms; full mode unchanged within noise. Leaves open: A3's crediting, and the
two-disk close cut's head mismatch (follow-up above), pre-existing.

## Rulings I made

1. The table counts a removal of what a record supersedes as the record's row (L5, L6, O2,
   T13): the cut there leaves the older record naming a missing file, the quest's class.
2. No design-check stop for the table: the fixes extend the delete's ordered commit (D2) to
   every commit and add ordering points at existing sites; no new state machine.
3. A new group may recover created and empty in layout_new and transition (its create is its
   own record; the batch after it was never acknowledged at any cut that leaves it out).
4. Mutants are head minus one fix's include/ diff (mutants.sh); F3's is one line by hand
   (the checkpoint publication's order `none`), since journal:575f6d5 renamed its lines.
5. R3's strict check holds in full mode only: plain mode keeps a prefix after a power loss
   (docs/mechanisms/sync-mode.md, "What survives"), so a plain group created and empty after its
   batch was acknowledged is a state the plain promise allows; in full it fails.
6. R4 by the review's option (a): every commit and replace_file end with sync_directory(), one
   more device flush per commit in full mode (A4 measures it). Options (b) (the contract states
   an ordering point durable in a durable mode) and (c) (narrow the promise) are the owner's.
7. R2: the turn driver raises every checkpoint record's turn to ordered (staged or sealed), no
   API change: strata's sealed index checkpoint is ordered with no strata change; batches pay
   nothing. A caller's files on another device are not ordered by it (`flushed` covers that).
8. R5 without `link`: the owner lock already excludes every other creator, so the scan for
   `manifest` and the rename under it are atomic to them; strata's IO wrappers (counted_io) do
   not forward the optional link. A directory without `manifest` is taken over (its lock, data
   file and pending manifests); journal_test's "creation cannot erase interrupted
   initialization" pin becomes its two sides (a manifest refuses; none takes over).
9. R6's ASan timeout: journal_shared_store split per driver (sync, tasks), no check changed;
   Release 28 s whole at a257e79, 22 s and 24 s split at 51d436c.

10. Upheld by the lead: the R3 ruling (created and empty only while no batch was acknowledged)
    applies to full mode only, since plain makes no power-cut promise for acknowledged batches
    (sync-mode.md, "What survives"). record-order.md's Tests section states it per mode
    (journal:81b07da).
11. R6's fix is the harness, so its fails-without breaks what each repaired test exists for:
    close_in_doubt at a head with no in-doubt mark (R6a), split_orphan with no orphan removal
    (R6b), sync_seam at R4.

## Messages

- Lead (round 1, after the reboot): ruling 10 upheld and recorded (Rulings 10, record-order.md
  per-mode table at journal:81b07da); A3 row lists the strata jobs per commit, untagged; the
  journal is written whole when the queued jobs end.

- msg-1 (lead): answered in journal:51d436c: docs/mechanisms/record-order.md "The delete's
  ordering points, in order" lists the flush, each commit's two ordering points and directory
  sync, and the removals, with the faultfs op each counts as.


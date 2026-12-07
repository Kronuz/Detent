# journal-found-power-atomic review: durability (and correctness)

Commit: journal:69207c114c9ef8857308926123bc56443e33854c
Verdict: CHANGES
Date: 2026-12-06

Re-review of journal:6e7d1ad..69207c1 for round 1's F1, F2 and F3, and of the whole found
mechanism: `Store::found` through `Host::commit`'s two founding flushes, the publication turn's
two (`TurnDriver::start`, `completed`), and `Host::founding_`'s set and clear points.

## Evidence I relied on

- 261206-220412-2297e0 (suite at 69207c1, Release): passes `journal_store_found_power`,
  `_power_one`, `_cut`, `_whole`, `_refused`, `_abandoned`, `_failed_loop`, `_delete_tear`
  (WILL_FAIL) and `journal_placement_repartition_damaged`.
- 261206-220335-030459 (ASan+UBSan of store_found, placement, host, host_delete, sync_mode_host
  at 69207c1): 75 of 75 pass, `power` and `power_one` included.
- CI 46935002593 at journal:1f719b0: success on every platform, TSan included. 1f719b0..69207c1
  changes only `bench/found_bench.cc` (one line), so the library and tests CI ran are the
  head's. CI 47761044465 at 69207c1 was queued when I finished.
- 261202-095329-ed20c7 and -095331-d86ad1 (`power` and `power_one` at the mutant journal:2c9f4ef,
  the found's flushes removed): plain mode fails at cuts 20-41 (two devices) and 26-47 (one), 703
  and 689 checks; full mode passes. A2's fails-without, for both layouts and both id shapes.
- 261202-095335-13eefc (`delete_tear` at 1f719b0): fails by its checks, at cuts 5-19 of 43 (two
  devices) and 11-25 of 52 (one), 119 checks, every one a torn delete shard.
- Strata `group_refound_test` with journal at 1f719b0 (no library byte differs at 69207c1):
  261202-130119-b37268 (`crash plain one`) and 261202-132227-81fc83 (`crash plain two`). Every
  kill case and every distinct-id power case passes, at both ack levels. The only failures are
  equal-id power, all "the journal holds no group": one disk at index cuts 53-67, two disks at
  journal cuts 47-50 and index cut 17, at both ack levels.
- 261202-093428-067b5e (strata equal, journal at the F1 fix, with prints): 40 failing restarts,
  each printing `journal probe: shard slot 2923 node 1 damaged (torn)`. 40 is exactly the
  failure count above (15+15 on one disk, 5+5 on two).
- 261202-093432-a9da74 (the fix plus a device flush before every table commit's renames): the
  one-disk equal cases pass, and the two-disk cuts 47-50 and 17 are gone. The cuts it adds
  (journal 30-32, index 12-16, "the index is older than the journal") come from the probe's
  extra flushes, not from the found (N8).
- Round 1's probes still stand for code this range did not change (`TurnDriver`, the flush
  points in `Host::commit`): the single-flush mutants m1-m3 (d958c1, d8044e, 6105d1) and the
  flush-count probe 5074ab.

## What I checked myself

Scripts are under `.scratch/detent/review-journal-found-power-atomic-durability/`; round 2's are
in `r2/`.

- 261206-232516-76304e (`r2/build_run.sh`: `r2/probe_loops_test.cc` and round 1's
  `probe_flush_test.cc` at 69207c1, Release): 38 checks, 0 failures. The host runs at 4 loops,
  then reopens at 2, 3 and 1 (repartition). In both modes, each found flushes 4 times. While it
  is held, a group on its loop in another slot and a group on another loop commit and release
  with 0 flushes, and after the publication 0 more. Round 1's probe gives the same counts at
  the head: found 4; steady, after the found, other slots and a settled released founding 0.
  The first run, 963cb8, aborted on my probe's own misuse: it closed a group with batches and
  no checkpoint, which `Store::close` refuses with `logic_error`. It releases the group now.
- 261206-221756-1f39f9 (`build.sh` with MUT=m4, the flush after the barrier removed; then
  `mutant.sh`, which passes iff `power` kills the mutant): killed, 38 checks, all at the uncut
  cut (42 of 42, 44 of 44): "the uncut run is never absent". The neighbor's batch after the
  found does not kill it earlier (N1).
- The A3 benches finished before I did. These are strict jobs, 50 founds each, two runs per
  mode, median / p90 in ms:

  | Arm | Full | Plain |
  |---|---|---|
  | before, 2eae16 (journal:76f7c2e) | 146.1 / 167.9; 186.1 / 206.8 | 1.10 / 1.43; 1.20 / 1.49 |
  | after, 30a428 (journal:69207c1) | 166.0 / 187.8; 167.0 / 250.2 | 83.8 / 86.5; 84.7 / 88.9 |

  Plain mode costs about 83 ms more per found, about 75 times the old cost, or about 21 ms per
  flush. Full mode is unchanged within its run-to-run spread (146-186 before, 166-167 after),
  as expected: its syncs already flush the drive.
- F1 by reading: every `founding_` access now indexes by `host_detail::slot(group)`
  (host.h:166, 262, 289, 293, 368, 500, 540), and the vector is sized to `host_detail::slots` at
  construction (host.h:872), so `repartition()`'s commits inside `open()` read a sized set. The
  set and clear points are unchanged: `create_group(g, true)` sets; `founded()` (after the
  publication's checkpoint finishes), lose, settle-evict, delete and close clear. A slot belongs
  to one loop, so each set is still touched by one loop only.
- F3 by reading the jobs above and the test: `power` and `power_one` admit a lost id only in
  plain mode, before the found's first flush took effect (the marker's flush excluded on one
  device), with entry incarnation 0. Before that flush, the only shard rename on the device is
  the delete's: the found's own commit has written and pushed its `.pending` but not renamed it.
  `delete_tear` checks the same cases without the admission and fails only there.
- A3's bench abort: `found_bench.cc` reserved `reserve_replacement(1024, 1u << 20)` and wrote a
  4 KiB application chunk. `Store::write_chunk` refuses a chunk past the part's cap with
  `length_error` (store.h:469). Every aborted bench (76110c, f360c4, 473d69, 7e6c80, a40028,
  e99b01, ba6cee, f4f6b6, 47765c, f39ad1, 5d4151, 912947) ends with that message. This is a
  misuse of the bench, not a journal defect. journal:69207c1 reserves each part at the
  artifact's size, under `artifact_chunk_size` (64 KiB). The before arm, journal:76f7c2e, is
  5453ae8 plus that one line, and its bench is byte-identical to the head's.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | no | defect | Fixed. `founding_` is per slot and sized at construction, so `Host::commit` no longer reads past it during `open()`'s repartition. | Suite 2297e0 and ASan 030459 pass `repartition_damaged`; CI 46935002593 green on all platforms at the same library bytes; fails-without at 6e7d1ad: ff3a20, 286034, ASan 600b00 (round 1). | None. |
| F2 | yes | gap | Still open. A3's cost is not stated at 69207c1. group-lifetime.md:89-90 says "the cost is under 'Cost'" and the CHANGELOG says the flushes are "measured in" `#cost`, but the Cost section (group-lifetime.md:228) has no found numbers. The numbers now exist (30a428 and 2eae16; the table above): in plain mode a found goes from about 1.1 ms to about 84 ms. | `docs/mechanisms/group-lifetime.md:89-90, 228-236`; `CHANGELOG.md:19-21`; 30a428, 2eae16 | The docs-only commit the journal plans: each arm's median and p90 per found, full and plain, before and after, from 30a428 and 2eae16, with the plain delta stated plainly (+83 ms, about 75 times). Say what it covers: macOS APFS on this machine only. On Linux each flush is a `syncfs` of the whole filesystem, unmeasured here (N2). No test needed: docs only. |
| F3 | no | gap | Answered by the lead's decision (quest Decisions, 2026-12-02) and shown by cut. Every strata failure at the fix is the delete's torn shard: the 40 failing restarts each print the torn slot-2923 shard (067b5e), a flush before each commit's renames removes them (a9da74), and the journal side isolates the tear to cuts before the found's first flush, with entry incarnation 0 (`delete_tear`, 13eefc). The one-disk "regression" is a sampling effect: strata ends each cut one way (seed 1), and the journal side tears at the parent's code too (d86ad1: one device, equal ids, 173 and 184 torn outcomes). | b37268, 81fc83, 067b5e, a9da74, 13eefc, d86ad1 | None here. journal-delete-power-atomic flips `delete_tear` and reruns strata `crash plain power equal`. |
| N1 | no | nit | Round 1's N1 is folded: a neighbor's batch now follows the found. m4 still dies only at the uncut cut, because the next turn's barrier, an ordering point, already orders the record ahead of later turns. The flush's load-bearing role is "durable on return". The doc's second role ("before any later turn") is true but not this flush's alone. | 1f39f9 | Optional: say in item 4 that the flush after the barrier is for return. |
| N2 | no | nit | Unchanged from round 1. In full mode, and on Linux in either mode, all four flushes are redundant. On Linux each one is a `syncfs` of the whole filesystem. The lead accepted a flush in every mode. | sync-mode.md; round 1 | Owner's call. State the Linux cost when strata C6 measures ext4. |
| N3 | no | gap | The suite still counts no flushes. The four flushes per found, and zero on the steady path and on other slots and loops, rest on reviewer probes (5074ab, 76304e). The contributor left this for the lead (journal ruling 8). | 5074ab, 76304e | Fold `probe_flush_test.cc` and `r2/probe_loops_test.cc` into `store_found_test`. |
| N4 | no | nit | `bench/found_bench.cc` is outside the quest's file set. | `campaign status` | The lead adds `bench/**`. |
| N5 | no | gap | Unchanged: after a found returns, a later plain-mode commit of its slot can tear its shard, the same mechanism as the delete's. | round 1, 90d88a | Widen journal-delete-power-atomic to every `Host::commit`. |
| N6 | no | nit | Each cut samples 16 seeded endings plus 2 fixed ones. Strata ends each cut one way (seed 1), which is why its one-disk equal case passed at the pins by chance. | d86ad1 vs eaf906 | None here. |
| N7 | no | nit | `journal_store_found_delete_tear` is WILL_FAIL, which passes on any nonzero exit, including an exception or a different check. 13eefc pins it to exit 1, but the suite does not. | CMakeLists.txt:62-67 | Optional: add `PASS_REGULAR_EXPRESSION` on "the delete tore the shard", or keep it as is until the delete quest flips it. |
| N9 | no | nit | Owner's call: in plain mode the found's cost is about 83 ms (four flushes, about 21 ms each on this machine). Round 1's m1-m3 show that three of the four only order writes, and only the flush after the barrier must reach the media. Ordering points (`F_BARRIERFSYNC`) in their place might bring the found near one flush (about 21 ms), but I have not measured that. The lead accepted "a device flush per found, if measured", so keeping four is a valid choice. | 30a428, 2eae16; round 1 m1-m4 | Options: keep the four flushes (the simple shape, now measured), or keep the one after the barrier and turn the other three into ordering points, with m1-m3 as their tests. |
| N8 | no | gap | For journal-delete-power-atomic: both candidate fixes break strata two disks. A device flush before every commit's renames (a9da74), and `order_files_and_directory` (1b6497, option a), each fail at journal cuts 28/30-32 and index cuts 12-16 with "the index is older than the journal": the old group's close commit becomes durable ahead of strata's index. | a9da74, 1b6497, 186a31 | The lead tells the delete quest. Not this quest's to fix. |

## Answers to the lead's questions

1. No half-visible found under a plain-mode cut. On two devices and one, with distinct and
   equal ids, with and without neighbor turns (the ack levels), every cut is absent or whole by
   value, and no id the found takes reads `lost` after its first flush (2297e0, 030459; 4
   layouts x 2 modes x 2 id shapes x 2 neighbor settings). Strata agrees for every distinct-id
   case at both ack levels (b37268, 81fc83). The only `lost` outcomes are the delete's tear
   before the found's first flush (F3).
2. The four flushes cover the found's renames and names in order: the shard bytes before their
   rename, the entry's rename before any artifact it reserves is named, the artifacts and names
   before the record, and the record before return and before any later turn. m1-m4 each fail
   without their flush (round 1; m4 at the head: 1f39f9). On macOS the device site is
   `F_FULLFSYNC` through the owner fd. On Linux it is `syncfs` on the directory, where plain
   syncs already reach the media (completion `posix.h:290-300`, `posix_sync.h`). faultfs's
   `flush_device` makes durable only what was pushed (`filesystem.h:293-305`), which is
   stricter than APFS's transaction flush. No real-device power cut was run.
3. Full mode, kill, one disk and two, and distinct ids pass, journal side and strata. The
   multi-loop and repartition shapes flush only for the founding's slot (76304e). The strata
   equal-id failures are the delete's (F3).
4. The bench abort was a bench misuse, not a journal defect (above). The cost is now measured:
   plain mode goes from 1.1 to about 84 ms per found, and full mode is unchanged within noise.
   The docs still do not state it (F2). Its size is the owner's to weigh (N9).

## Not run

- The bench on Linux, or on any machine but this one.
- CI at 69207c1 (47761044465, queued). I relied on 46935002593 at the same library bytes.
- The contributor's head reruns 76a31c, 8889d1, c81e36, 572321 and 424840: queued. 2297e0,
  030459 and the 1f719b0-era jobs cover them.
- A real-device power cut, and any Linux run of the found path.
- This reviewer ran as a subagent, not as a session titled
  `detent · reviewer journal-found-power-atomic durability`.

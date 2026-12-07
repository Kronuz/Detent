# journal-found-power-atomic: journal

State: ready for review (every criterion met at 06faef1; CI at 06faef1 running)
Quest: .campaign/detent/quests/journal-found-power-atomic.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 3 (lead, 2026-12-06, after the wind-down), quest branch at journal:69207c1. main has not
moved (origin/main = journal:dbd0dc4, the branch's base): nothing to merge.
- A3 bench root cause: a bench misuse, not a journal defect. `journal_found_bench` reserved
  `reserve_replacement(1024, 1 MiB)` (application cap 1 KiB) and wrote a 4 KiB application
  artifact; `Store::write_chunk` refuses a chunk over the part's cap with `length_error`
  ("replacement chunk or payload exceeds reservation"), the reservation contract working.
  journal:69207c1 reserves each part at the artifact's size. The before arm runs the same fixed
  bench over 5453ae8's code: `refs/bench/journal-found-power-atomic-before` (journal:76f7c2e,
  5453ae8 plus that one line; the bench is byte-identical at 5453ae8 and 1f719b0).
- A5: the ASan job's `-R 'store_found|placement|host'` matches `journal_sync_mode_host`, whose
  binary its build did not make ("Not Run"); the rerun builds `journal_sync_mode_test` too.
- A1: reruns of ccce53 (at the head) and 76ccf8 (at the round-2 mutant journal:2c9f4ef).

## Next

1. Lead: `campaign accept journal-found-power-atomic durability --confirm F1=261206-220412-2297e0
   F2=261206-220827-30a428` (F1's fails-without 261206-232853-50d612; F2 the Cost docs at
   06faef1); CI at 06faef1.

Round 3 jobs, read whole: ASan+UBSan 030459 passed (75 of 75 with sync_mode_host built);
power 76a31c 0 failures; power_one 8889d1 passed; mutant 2c9f4ef c81e36 fails (exit 1);
suite 2297e0 passed; F1 at 6e7d1ad 572321 fails (exit 1), at the head 424840 passes 3 of 3;
benches 30a428 (after) and 2eae16 (before) below.

## Blocked on

None. A4's equal-id strata cases are journal-delete-power-atomic's (quest Decisions, lead
2026-12-02): the latest runs, 261202-130119-b37268 (`crash plain one`) and
261202-132227-81fc83 (`crash plain two`), fail only at "the journal holds no group under
strata's durable head", the delete's torn shard (F3 below); cited, not fixed here.

## A4's equal-id cases (F3), as put to the lead before the decision

A4's equal-id cases (F3). Every remaining strata failure is journal-delete-power-atomic's
torn shard, not the found's (F3 below); strata's equal-id re-found deletes the very id the found
takes, so the tear loses it. Options:
- (a) Fold the delete's fix in: `Host::commit` orders its shard files ahead of the renames
  (`order_files_and_directory` in place of `sync_files`). Probe 261202-094932-1b6497 (queued)
  runs strata equal with it. Not a device flush per commit: probe a9da74 (a flush before every
  commit's renames) cures one disk but breaks two disks (journal cuts 30-32, index 12-16: "the
  index is older than the journal", the close's commit made durable ahead of strata's index).
  It changes every table commit's cost and order, the delete quest's scope.
- (b) Land this after journal-delete-power-atomic: that quest waits on this one's file set, so
  only with its files narrowed.
- (c, recommended) Land this with A4's equal-id strata cases recorded as the delete's
  pre-existing defect (present at the pins: two disks eaf906, one disk journal side at the
  parent), `delete_tear` (ctest WILL_FAIL) its reproduction and the delete quest's A1; the
  delete quest flips it and reruns strata `crash plain power equal`. Small and landed: every
  found cut passes in both layouts.

For the lead (not blocking): `Host::delete_group` (consensus `Driver::leave`)
is not atomic under a plain-mode power cut: its table commit renames a shard whose pushed bytes
a cut may tear, losing every group of that slot (the old id reads `lost`). With equal ids the
torn id is the founded one (F3). It is every plain table commit's hazard (create, close, park,
delete), not the found's.

## F3: what is the found's and what is the delete's, by cut

- Strata two disks, equal ids, at the pins (eaf906): journal cuts 47-50 and index cut 17 "the
  journal holds no group": the delete's tear (at the F1 fix, 261202-093428-067b5e: the same
  cuts, each restart prints the torn shard of slot 2923, no other lost id). Journal cuts 55 and
  63-74 "storage fenced", 56-62 "holds no group": the found's, gone at the fix (ea1953,
  067b5e). Control 261202-093437-186a31 (pins plus a flush before every commit's renames,
  queued) should keep 55-74 and drop 47-50 and 17.
- Strata one disk, equal ids, at the fix (ea1953, 067b5e): index cuts 53-67 (none) and 53-57 on
  (quorum; strata prints only its first 30 failures) "holds no group": the delete's tear. 067b5e
  prints a torn slot-2923 shard at each of its 40 failing restarts; 261202-093432-a9da74 (the
  fix plus a flush before every commit's renames) passes one disk at both levels. Journal side,
  `power_one` equal plain tears at cuts 11-25 of 52, 15 cuts, the width of strata's 53-67. The
  pins pass only by sample: strata ends each cut one way (seed 1), and the fix's four flushes
  shift the mutations and the crash's coins; at the parent's code the journal side tears too
  (one device, equal: 173 of 882 outcomes, local run of the mutant ref; d86ad1 prints it).
- No strata failure at the fix is the found's: every distinct-id case passes (ea1953) and every
  equal-id failure is the torn shard.

## Cause (A1)

Reproduced at the pins: strata job 261202-065831-8c9cea (queued at this writing) and, journal
side, `store_found_test power` at journal:5453ae8 (local Debug run: plain mode fails at cuts
5-39 of 39, 412 checks of the founded group; full mode passes). A plain sync on macOS only
pushes into the drive's cache, and the found's path had no ordering point or device flush, so a
cut keeps any subset of its pushed steps (faultfs replays each name op by its own coin and tears
each dirty sector):

- Strata cuts 53-55 (target `lost`): the found's first table commit (at its first artifact's
  serial block) writes the target slot's shard `.pending`, syncs it (pushed), renames it and
  syncs the directory (pushed). A cut keeps the rename over torn bytes: a damaged shard, and
  every id of that slot, the target's, reads `lost`.
- Strata cuts 56-74 (fence on recover): after the commit, the artifacts' bytes and names and the
  publication record are pushed in turn with nothing ordering them. A cut keeps the record
  without the artifacts (status `stored`, recover fails: strata's "storage fenced"), or the
  artifacts' names without the entry's rename (the retry's `create_exclusive` hits them: the
  journal test's "File exists", 265 checks).
- The uncut run: nothing flushes after the publication, so a cut right after it returns loses
  the group (20 checks; C5's "a power cut right after it returns recovers it whole").
Full mode syncs with F_FULLFSYNC, which is durable and ordered, so it passes.

## Fix (A2)

The found flushes the device itself, in every mode (`IO::flush_device`):
- `Host::commit`: a slot holding a founding (`Host::founding_`, set by `create_group(g, true)`,
  cleared by `Host::founded` when the publication settles, or when the founding leaves) flushes
  after the shard files' sync (before the renames: never torn) and after the directory sync (the
  entry durable before any artifact it reserves is named).
- `TurnDriver::stage(record, op, token, flush)`: the turn carrying the founding's publication
  flushes before its write (artifacts, names and earlier turns durable first) and after its
  barrier, before completing (the record durable before any later turn and on return).
Four flushes per found (trace: cuts 4, 7, 24, 27 of 28).

## Evidence

From `campaign brief` at journal:06faef1:

| Criterion | Evidence |
|---|---|
| A1 | 261206-220340-76a31c (passed at 69207c114c9e; ignores docs-only CHANGELOG.md, docs/mechanisms/group-lifetime.md); fails without: 261206-220344-c81e36 |
| A2 | 261206-220340-76a31c, 261206-220415-8889d1 (passed at 69207c114c9e; ignores docs-only); fails without: 261202-095329-ed20c7, 261202-095331-d86ad1, 261206-220344-c81e36 |
| A3 | 261206-220827-30a428 (measured at 69207c114c9e); before arm 261206-220831-2eae16 (journal:76f7c2e); [artifact] group-lifetime.md "Founding" item 4, power table, "Cost"; sync-mode.md; CHANGELOG |
| A4 | 261206-220412-2297e0 (suite, passed at 69207c114c9e); strata 261202-075359-4ccfae (`crash full`), 261202-075401-7d0632 (other cases); equal-id plain power 261202-130119-b37268, 261202-132227-81fc83 are journal-delete-power-atomic's (quest Decisions) |
| A5 | suite 2297e0; ASan+UBSan 261206-220335-030459; F1 fails-without at the head's mutant 261206-232853-50d612 (SEGV in repartition_damaged, exit 1); CI at 06faef1 (running) |

Findings: F1 confirm 261202-095333-40c11c (repartition_damaged 3 runs at the fix; fails at
6e7d1ad: ff3a20, 286034, ASan 600b00) and the suite 7603ca. F2: the four benches above, then
the docs-only Cost commit. F3: 067b5e, a9da74, 186a31, 1b6497 (strata); 261202-095335-13eefc
(`delete_tear` fails by its checks at the fix).

Local iteration (not evidence), Debug at 6e7d1ad: `power` 16,138 checks 0 failures (full alone
792 outcomes 710 absent 82 whole; full neighbor 749/43; plain alone 720/72; plain neighbor
763/29); `cut` 9,033 checks 0 failures (fresh and deleted 522 outcomes, 472 absent, 50 whole;
abandoned 558, 513/45); `whole`, `refused`, `abandoned`, `failed_loop`, `trace` pass.

## Result

A found is absent or whole under a plain-mode power cut, in every mode: four device flushes per
found (two in the founding slot's table commit, two around the publication's turn), the
founding set per slot (F1). Cost on this macOS APFS host (strict, 50 founds x2 per arm): plain
1.10 ms median / 1.43 ms p90 before -> 83.8 ms / 86.5 ms after, about +83 ms (~75x); full
146-186 ms before, 166-167 ms after (within noise). Docs: docs/mechanisms/group-lifetime.md
("Founding" item 4, power table, "Cost"), docs/mechanisms/sync-mode.md, CHANGELOG.md. The A3
bench abort was the bench's own misuse (1 KiB application cap, 4 KiB written), fixed at
journal:69207c1; no journal defect. Tests: `store_found_test power`, `power_one`,
`delete_tear` (WILL_FAIL until journal-delete-power-atomic).

## Rulings I made

1. "Two devices" on the journal side: the Host's one IO is the journal's own device; the
   strata "two" case is the one where no other device's flush (the index's) settles the
   journal's, so the journal test flushes nothing in the window but what the found does.
   "Ack levels" map to with and without a neighbor's batch turn inside the found.
2. Flushes in every mode, not only plain: the journal does not know its IO's mode, and one shape
   serves both (the lead's "a device flush per found, if measured").
3. The founding flag clears at `finish_checkpoint` (the publication settled), so commits of the
   slot until then flush too; a founding released first clears at settle, delete, lose or close.
4. The test admits the old group `lost` only in plain mode, with a damaged-shard entry
   (incarnation 0), and only before the found's first device flush took effect: the delete's
   own hazard (Blocked on, for the lead), which the found's first flush settles.
5. No mutants.py entries: the fails-without runs the new test over the old `include/` (a mutant
   ref), and also at the parent; `power` runs past mutants.py's 180 s timeout in Debug.
6. F1: per slot from construction rather than a guard in commit: no state to size, nothing to
   re-size when the loop count changes, and commit's check becomes one lookup per slot.
7. delete_tear is registered with WILL_FAIL rather than left out: the reproduction lands with
   the suite, and the delete quest's fix turns it into an unexpected pass that CI reports.
8. Review N1 folded (a neighbor batch after the found); N3 (flush counts in the suite) left for
   the lead: the reviewer's probe 5074ab holds the counts.
9. A3 before arm: 5453ae8's bench aborts, so the before arm is 5453ae8 plus the one-line bench
   fix (`refs/bench/journal-found-power-atomic-before`, journal:76f7c2e).
10. Review round 2 N1 folded into item 4's text (the post-barrier flush is for the return); N9
    (ordering points for three of the four flushes) left to the owner: the four are measured.

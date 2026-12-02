# journal-found-power-atomic: journal

State: ready for review (jobs queued: 261202-095325-4c0c88 095327-f78ca2 095329-ed20c7 095331-d86ad1 095333-40c11c 095335-13eefc 095347-8ea167 095349-d7ab6d 095355-7603ca 095406-9debc9 095408-76110c 095412-f360c4 093437-186a31 094932-1b6497 075251-17654b 075253-081850, CI after the push of 1f719b0)
Quest: .campaign/detent/quests/journal-found-power-atomic.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 2 code done at journal:1f719b0 (branch quest/detent/journal-found-power-atomic):
- journal:db932f4 F1: `founding_` is one set per slot, sized at construction (beside nodes_,
  damaged_, orphans_), not per loop sized in open(). Why: a founding is a property of its
  slot's commits, slots do not move when the host repartitions (loops do), and each slot's set
  is touched only by its loop. Class (commit's state read while open() commits before sizing
  per-loop vectors): dirty_ (guarded by `!dirty_.empty()`), ranges_ (publish guards
  `ranges_.empty()`), founding_ (now per slot); nothing else per loop is read by commit.
  Value test: journal_placement_repartition_damaged (fails at 6e7d1ad: ff3a20, 286034, ASan
  600b00).
- journal:68b9859 A2 one device + F3 journal side: `store_found_test power` (two devices) and
  `power_one` (one device: strata's marker written and the device flushed before the delete, the
  device flushed and the marker removed after the found), distinct and equal ids, a neighbor
  batch also after the found (review N1). `delete_tear`: equal ids, plain, the delete's tear not
  admitted; ctest WILL_FAIL until journal-delete-power-atomic. store_found: one ctest per case.
- journal:1f719b0 docs: group-lifetime.md power table (both device layouts), delete_tear.
Mutant ref `refs/mutants/journal-found-power-atomic-unflushed-r2` (journal:2c9f4ef): 68b9859's
tests over 5453ae8's `include/` (the flushes removed).

## Next

1. Read the jobs whole (`campaign job log -n 100000`); F2: put the bench medians and p90s into
   group-lifetime.md "Cost" in a docs-only commit.
2. Lead: the A4 equal-id ruling (Blocked on).

## Blocked on

Lead: A4's equal-id cases (F3). Every remaining strata failure is journal-delete-power-atomic's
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

| Criterion | Evidence |
|---|---|
| A1 | strata repro 261202-065831-8c9cea (at strata:c43ae091, the pins); fails-without at the mutant 261202-095329-ed20c7 (power), 261202-095331-d86ad1 (power_one) |
| A2 | 261202-095325-4c0c88 (`power`, two devices, distinct and equal ids) and 261202-095327-f78ca2 (`power_one`, one device) at journal:1f719b0; fails-without at mutant journal:2c9f4ef ed20c7, d86ad1; at the parent 261202-075234-dc3fe9 (round 1's test) |
| A3 | [artifact] group-lifetime.md "Founding" item 4, cut table, power table; sync-mode.md; cost: strict benches before 261202-075251-17654b (full), 261202-075253-081850 (plain) at journal:5453ae8, after 261202-095408-76110c (full), 261202-095412-f360c4 (plain) at journal:1f719b0 |
| A4 | strata `group_refound_test` with journal at 1f719b0: `crash plain one` 261202-095347-8ea167, `crash plain two` 261202-095349-d7ab6d (equal ids: the delete's, F3, Blocked on); `crash full` 261202-075359-4ccfae and the other cases 261202-075401-7d0632 at 6e7d1ad (F1's change is open()-only); existing crash tests in the suite 261202-095355-7603ca |
| A5 | suite 261202-095355-7603ca; ASan+UBSan 261202-095406-9debc9; CI after the push of 1f719b0 |

Findings: F1 confirm 261202-095333-40c11c (repartition_damaged 3 runs at the fix; fails at
6e7d1ad: ff3a20, 286034, ASan 600b00) and the suite 7603ca. F2: the four benches above, then
the docs-only Cost commit. F3: 067b5e, a9da74, 186a31, 1b6497 (strata); 261202-095335-13eefc
(`delete_tear` fails by its checks at the fix).

Local iteration (not evidence), Debug at 6e7d1ad: `power` 16,138 checks 0 failures (full alone
792 outcomes 710 absent 82 whole; full neighbor 749/43; plain alone 720/72; plain neighbor
763/29); `cut` 9,033 checks 0 failures (fresh and deleted 522 outcomes, 472 absent, 50 whole;
abandoned 558, 513/45); `whole`, `refused`, `abandoned`, `failed_loop`, `trace` pass.

## Result

None yet.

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

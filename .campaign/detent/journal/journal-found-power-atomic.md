# journal-found-power-atomic: journal

State: ready for review (jobs queued: 8c9cea ccce53 76ccf8 dc3fe9 2cb8ae e07b55 17654b 081850 ea1953 ff3a20 4ccfae 7d0632, prefix 261202-)
Quest: .campaign/detent/quests/journal-found-power-atomic.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 code done at journal:6e7d1ad (branch quest/detent/journal-found-power-atomic):
journal:14ec322 adds `store_found_test power` (the reproduction), journal:5453ae8 adds
`journal_found_bench` (A3's before/after), journal:6e7d1ad is the fix with docs and CHANGELOG.
Mutant ref `refs/mutants/journal-found-power-atomic-unflushed` (journal:9e29910): 6e7d1ad's test
over 5453ae8's `include/` (the flushes removed).

## Next

1. Read the jobs whole when they finish (ids under Evidence); put the bench medians into
   group-lifetime.md "Cost" (a docs-only commit) and the Result.
2. Correctness and durability reviews (the lead launches them).

## Blocked on

Nothing. For the lead (not blocking this quest): `Host::delete_group` (consensus `Driver::leave`)
is not atomic under a plain-mode power cut: its table commit renames a shard whose pushed bytes
a cut may tear, losing every group of that slot (the old id reads `lost`). `store_found_test
power` sees it in 57 of 792 plain outcomes per variant, only before the found's first device
flush. Strata tolerates it today (refound_finish does nothing for a lost old id; the target is a
distinct id), but with equal ids the target id would be lost. It is every plain table commit's
hazard (create, close, park, delete), not the found's. Options: (a, recommended) `Host::commit`
uses `IO::order_files_and_directory` for the shard files instead of `sync_files`: an ordering
point before the renames, one `F_BARRIERFSYNC` on macOS plain, the same `F_FULLFSYNC` on macOS
full, one more directory fsync per commit on Linux; (b) document it as plain mode's promise. A
journal quest either way; no consensus change is needed for the found.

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
| A1 | strata repro 261202-065831-8c9cea (at strata:c43ae091, the pins); 261202-075225-76ccf8 (fails-without, the mutant) |
| A2 | 261202-075223-ccce53 (`store_found_test power` at journal:6e7d1ad); fails-without 261202-075225-76ccf8 (mutant journal:9e29910) and 261202-075234-dc3fe9 (the fix's parent journal:5453ae8) |
| A3 | [artifact] docs/mechanisms/group-lifetime.md "Founding" item 4, cut table, plain-mode table; sync-mode.md; cost: strict benches before 261202-075251-17654b (full), 261202-075253-081850 (plain) at journal:5453ae8, after 261202-075241-2cb8ae (full), 261202-075244-e07b55 (plain) at journal:6e7d1ad |
| A4 | strata `group_refound_test` at strata:c43ae091 with journal at 6e7d1ad (`--ref`): `crash plain` 261202-075304-ea1953, `crash full` 261202-075359-4ccfae, the other cases 261202-075401-7d0632; existing crash tests in the suite 261202-075351-ff3a20 |
| A5 | suite 261202-075351-ff3a20 (`campaign verify --for A4,A5`); sanitizers and the Linux matrix in CI after the push of 6e7d1ad |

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

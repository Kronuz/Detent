# strata-close-flush-both-devices: journal

State: waiting on jobs 261208-083129-69a6e3 261208-083134-8f6bbf 261208-083147-6d207b 261208-083152-069a4d 261208-083156-6af67e 261208-083201-6cefc8 261208-083206-af7ee1
Quest: .campaign/detent/quests/strata-close-flush-both-devices.md (the lead's; never edit it)

## Doing

Round 1 at strata:7720186a, jobs (journal 10168c3 as a ref unless named):
- 261208-083129-69a6e3 A1/A2: close-cut 16 and 41, 0 FAIL, flushes by value
- 261208-083134-8f6bbf A1 fails-without: close-cut 16 at strata:9748b770
- 261208-083147-6d207b A2 fails-without: mutant close-unbarriered, close-cut 16
- 261208-083152-069a4d A2 fails-without: mutant close-index-unflushed, close-cut 16
- 261208-083156-6af67e A2 fails-without: mutant close-flush-early, its re-found case
- 261208-083201-6cefc8 A4: crash seed=1-41 plain
- 261208-083206-af7ee1 A4: check suite (pinned journal a2f10bf)
- 261208-083213-ed4fa6 probe for Blocked on 3: checkpoint-cut 16 (expected to fail)

## Next

1. Read round 1's jobs; fill the Evidence table.
2. After the lead's rulings (Blocked on 1-4): the ordinary checkpoint's hazard, the A3 bench, the
   pin bump with close-cut in ctest.

## Blocked on

The lead (work on A1, A2, A4 goes on):

1. Base: refound.hh, refound_test.cc (close-cut), refound_mutants.py, refound.md and
   `flush_around_commits` exist only on xapiand's quest/xapiand/strata-refound-build (in review,
   not on strata main). The quest branch merged its head strata:411c5956 (merge strata:1579303a),
   so this quest lands only after xapiand:strata-refound-build does: order it
   `--after xapiand:strata-refound-build`. Options: (a) that order (recommended: the file set and
   A1's baseline strata:9748b770 are that branch's); (b) hand the fix to strata-refound-build.
2. Journal pin: my edit of CMakeLists.txt's journal pin (a2f10bf to 10168c3013f4) was refused by
   this session's permission check, so the jobs pass journal 10168c3 as a ref
   (`-DFETCHCONTENT_SOURCE_DIR_JOURNAL`). The bump should also add `group_refound_test close-cut`
   to ctest and drop the crash-plain exit-77 gate. Found while checking it: at journal 10168c3,
   `group_close_mode_test modes` fails its commit_closes relation (6 staged records: host 9 syncs,
   bound 7) with or without this fix (my change touches no clean close); group_close_mode_test.cc
   is outside this file set. Lead: bump it, or let this contributor (with that test in the set).
3. The ordinary checkpoint's hazard (A2 versus the Outcome). `checkpoint-cut 16` (a write, an
   ordinary `checkpoint()`, then a clean close, power cut, two disks): 10 FAIL of 128 with the
   fix, both directions ("index older" seeds 3, 4, 5, 7, 11, 14; deferred 7, 9; "journal older"
   seed 16 now and deferred). The clean close flushes nothing (A2), so the ordinary checkpoint's
   unordered commit is still exposed when the close returns; refound.md already names this
   quest for it. Options: (a) every checkpoint flushes both devices around its commit (a clean
   close stays flush-free, A2 holds literally for closes; ordinary checkpoints pay 2 device
   flushes; also covers a cut while running); (b) a close flushes journal then index when the
   index's last commit is unflushed (cheapest; A2's "clean close flushes nothing" holds only for
   a close over a flushed commit); (c) leave it out (Outcome unmet for that case). Recommend (a)
   if plain-mode power cuts while running must reopen too (D193), else (b).
4. A3's bench: strata has no close-cost bench; bench/** is outside the file set. Recommend adding
   a `close` mode to bench/refound/refound_cost.cc (real PosixIO directories, counted syncs and
   flushes) to the file set.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | pending round 1 |
| A2 | pending round 1 |
| A3 | blocked (Blocked on 4) |
| A4 | pending round 1 |

Local (not evidence): with the fix and journal 10168c3, close-cut 16: 256 cases ok, 0 FAIL;
device flushes per close on two disks: clean 0/0, with a write 1/1 (journal/index), both modes.

## Result

strata:6a70be46: `sync_and_commit` flushes the journal's device before strata's commit and the
index's after it whenever `closing_` is set; `flush_around_commits()` and `flush_around_` are gone
(the re-found's close is a close). close-cut checks each close's flushes by value and runs deferred
closes; `checkpoint-cut` holds the open hazard (Blocked on 3). Docs: strata
docs/mechanisms/group-close.md "Two devices", refound.md, CHANGELOG.md.

## Rulings I made

1. Base on strata-refound-build's head (411c5956), not 9748b770: its later commits carry the
   mutant runner by case (`refound_mutants.py`), which A2's mutants need.
2. The flag is `closing_` read once per `sync_and_commit`, not a second flag: every close orders,
   and a checkpoint racing the close's start flushes both sides or neither.
3. Flushes in every mode: completion's IO does not name its mode, and the re-found already paid
   them in full mode. Full mode's dirty close: +1 host and +1 directory sync (group-close.md).
4. Mutants retargeted to the new lines: `close-unbarriered` (journal before), `close-index-unflushed`
   (index after, one line now), `close-flush-early` (journal flushed once at close's start).

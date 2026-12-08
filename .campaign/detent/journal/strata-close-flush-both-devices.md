# strata-close-flush-both-devices: journal

State: waiting on jobs 261208-112924-c9b45b 261208-112933-9bccc8 261208-112937-128495 261208-112941-4451ad 261208-112945-8d1929 261208-113006-9ede8d 261208-113010-765444 (round 3 ready for review at strata:2e2194fc; strata:894eb94c adds A4's numbers, docs only)
Quest: .campaign/detent/quests/strata-close-flush-both-devices.md (the lead's; never edit it)

## Doing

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

## Next

1. Evidence at strata:2e2194fc (jobs below), then the whole-mechanism re-review.

## Evidence (round 3, strata:2e2194fc, journal pin 804b671)

| Criterion | Evidence |
|---|---|
| A1 | 261208-112920-9b3079 (done: close-cut 16 256 cases ok, 41 656 ok, 0 FAIL, 0 holds-no-group); fails-without 261208-112957-fb397a (9748b770, journal 804b671: exit 1, 7 "two disk, a write" FAIL) |
| A2 | 261208-112920-9b3079 (checkpoint-cut 16: 128 cases ok); fails-without 261208-113002-9ba721 (7720186a, journal 804b671: exit 1, 10 FAIL); D196's base run 261208-102151-27eeac (941e2e7a: 19 "index older than the journal") |
| A3 | 261208-112920-9b3079 (flushes by value); mutants 261208-112933-9bccc8 (close-unbarriered), 261208-112937-128495 (close-index-unflushed) |
| A4 | 261208-113018-144d52 (strict, done): checkpoint 6 -> 49 ms, checkpointing close 5 -> 32 ms, head-moving release 0.9 -> 22 ms per group, flushes 2/2/1; group-close.md at strata:894eb94c |
| A6 | group-close.md "strata's head never passes the journal's flushed log", table at strata:4878322a |
| A7 | 261208-112924-c9b45b (release-cut 8, running-cut 8); mutants 261208-112941-4451ad (release-unflushed), 261208-112945-8d1929 (install-unflushed) |
| A5 | 261208-113006-9ede8d (crash seed=1-41 plain); suite 261208-113010-765444 |

## Messages

- msg-1 (lead, merge xapiand's refound head strata:418c8bb6, group_close_mode_test's fixed bound): merged at strata:4374193a, before the round's suite (the suite at a6e6973b failed group_close_mode_modes, job 261208-090455-a21c2c).
- Lead's F2 ruling (the base run 261208-102151-27eeac fails the same 3 of 8 "turn log lost this
  group", k 0, coin end): pre-existing and journal-side, quest journal-running-cut; not fixed
  here. running-cut is in ctest with that failure counted apart, and 27eeac (19 "index older" and
  the journal-older refusals at the base) is D196's fails-without for it.

## Blocked on

1. The catalog's `commit` hook (catalog_transitions.hh:437, 510, 530, 637) commits a group's index
   bare and can move P_H past the journal's flushed log with the group running (A6's last row).
   It is the host's hook (catalog.hh, group-catalog.md, group_catalog_test.cc), outside the file
   set, and the contract says no new API. Options: (a) the group exports its ordered commit
   (`group::commit()`, commit_at around `ix.commit()`) and group-catalog.md tells a group's host to
   set the hook to it; (b) a core hook in `basic_index::commit` before a head move, which the group
   sets on the borrowed index; (c) defer to its own quest. Recommendation: (a), a follow-up quest;
   only test hosts use a group under the catalog today (no Detent host does).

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

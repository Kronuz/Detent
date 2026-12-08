# strata-close-flush-both-devices: journal

State: round 3: sweep and tests committed (strata:ecea6bb8); waiting on probes 261208-104112-c02956 261208-104246-79fbdd 261208-104249-ef1899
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
- Probes queued: 261208-104112-c02956 (release-cut 2, running-cut 2), 261208-104246-79fbdd
  (bench release mode), 261208-104249-ef1899 (release-cut at release-unflushed).

## Next

1. Read the probes; fix; then evidence at the head: A1-A3 values + A7 + running-cut, mutants
   (close-unbarriered, close-index-unflushed, release-unflushed), A5 crash 1-41 and the suite,
   A4/F3 release measurement (strict, <= 10 min).
2. F3: A4's numbers into group-close.md (job 7b6ee0, one device).

## Messages

- msg-1 (lead, merge refound head 418c8bb6 before the final suite): merged at strata:4374193a.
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
2. `campaign job cancel` was denied by the permission classifier: superseded jobs at a6e6973b
   (15b3e7, e40512, 8eeabc, 7dd318, a21c2c) are still queued/running; the lead cancels them.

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
8. No index flush after a release or an install: only a checkpoint's publication moves the
   journal's base; a lost release leaves P_H at a head the base never passed, and a lost install
   leaves the complete stage the binding accepts (group-close.md).
9. A6's table went in first (strata:102e319a) without a separate design-check stop: the lead's
   assignment ordered table, then sweep.

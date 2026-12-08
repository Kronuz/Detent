# strata-close-flush-both-devices: journal

State: waiting on jobs 261208-090341-15b3e7 261208-090401-d24cea 261208-090426-e40512 261208-090439-8eeabc 261208-090450-7dd318 261208-090455-a21c2c 261208-090507-7b6ee0 261208-083134-8f6bbf
Quest: .campaign/detent/quests/strata-close-flush-both-devices.md (the lead's; never edit it)

## Doing

Round 2 at strata:a6e6973b (base strata:941e2e7a merged at strata:4f06a409; journal 804b671 from
the tree's pin, so no --ref except at older commits):
- 261208-090341-15b3e7 A1, A2, A3 (values): close-cut 16, close-cut 41, checkpoint-cut 16; 0 FAIL,
  0 "holds no group"; each close's and the ordinary checkpoint's device flushes checked by value
- 261208-083134-8f6bbf A1 fails-without (kept): close-cut 16 at strata:9748b770, journal 10168c3
- 261208-090401-d24cea A2 fails-without: checkpoint-cut 16 at strata:7720186a, journal 804b671
  (replaces 261208-083213-ed4fa6, cancelled: the tool has no tag command, and it ran journal 10168c3)
- 261208-090426-e40512 A3 fails-without: mutant close-unbarriered (journal flush before the
  commit dropped), close-cut 16
- 261208-090439-8eeabc A3 fails-without: mutant close-index-unflushed (index flush after the
  commit dropped), checkpoint-cut 16
- 261208-090450-7dd318 A5: crash seed=1-41 plain
- 261208-090455-a21c2c A5: check suite (`campaign verify`), ctest now with close-cut and
  checkpoint-cut 16
- 261208-090507-7b6ee0 A4 measurement (strict): refound_cost 50 checkpoint plain, base 941e2e7a
  with this bench file vs the fix, two runs each, alternated
- group_close_mode_test pre-existing question: xapiand's 261208-084326-ec54b1 (ctest at
  941e2e7a, journal 804b671, no fix) answers it with a21c2c; no probe of my own.

## Next

1. Read the jobs; fill Evidence; A4's numbers into group-close.md and its journal row.
2. If group_close_mode_test fails at ec54b1 too: "pre-existing, xapiand's pin move".

## Blocked on

Nothing. Round 1's four items were ruled by the lead (base order, the pin in the base, D196,
the bench in the file set).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261208-090341-15b3e7; fails-without 261208-083134-8f6bbf |
| A2 | 261208-090341-15b3e7; fails-without 261208-090401-d24cea |
| A3 | values 261208-090341-15b3e7; mutants 261208-090426-e40512, 261208-090439-8eeabc |
| A4 | [artifact] pending 261208-090507-7b6ee0 |
| A5 | 261208-090450-7dd318, 261208-090455-a21c2c |

Local (not evidence) at journal 804b671 with the fix: checkpoint-cut 16 128 cases ok, close-cut
16 256 cases ok; refound_cost 10 checkpoint plain (loaded machine): 2 device flushes per
checkpoint and per checkpointing close, ~45 ms per group inside them.

## Result

strata:53827a41: `sync_and_commit` (run only for a fresh checkpoint, a new artifact) flushes the
journal's device before strata's commit and the index's after it, every time (D196); a clean
close commits and flushes nothing. checkpoint-cut checks the ordinary checkpoint's 1/1 flushes;
close-cut and checkpoint-cut 16 in ctest. strata:a6e6973b: refound_cost `checkpoint` mode (A4).
Docs: strata docs/mechanisms/group-close.md "Two devices: every checkpoint commit flushes both",
refound.md, CHANGELOG.md.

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

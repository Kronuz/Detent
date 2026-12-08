# strata-close-flush-both-devices: journal

State: working
Quest: .campaign/detent/quests/strata-close-flush-both-devices.md (the lead's; never edit it)

## Doing

Reproducing close-cut's "two disk, a write" FAILs at the quest branch (strata-refound-build's head
merged in) with journal 10168c3 through `-DFETCHCONTENT_SOURCE_DIR_JOURNAL` (a `git archive` of
journal:10168c3 under ~/.scratch/detent/strata-close-flush-both-devices/), before the fix.

## Next

1. Fix: every close's checkpoint flushes the journal device before its strata commit and the
   index device after it (the re-found's `flush_around_commits` folded into `close`).
2. Mutants (journal-before, index-after) in refound_mutants.py; docs group-close.md and refound.md.
3. A3 cost, strict, plain, two disks, before and after.

## Blocked on

The lead, two items (work continues meanwhile):

1. Base: refound.hh, refound_test.cc (close-cut), refound_mutants.py, refound.md and
   `flush_around_commits` exist only on xapiand's quest/xapiand/strata-refound-build (in review,
   not on strata main). The quest branch merged its head strata:411c5956 (merge strata:1579303a),
   so this quest lands only after xapiand:strata-refound-build does: order it
   `--after xapiand:strata-refound-build` (campaign check already warns of the overlap). Options:
   (a) that order (recommended: the quest's file set and A1's baseline strata:9748b770 are that
   branch's); (b) hand the fix to strata-refound-build's next round.
2. Journal pin: the pin bump to journal:10168c3 in CMakeLists.txt was refused by this session's
   permission check, so the jobs pass journal 10168c3 as a ref (`FETCHCONTENT_SOURCE_DIR_JOURNAL`).
   Lead: bump strata's pin (CMakeLists.txt line 33, a2f10bf to 10168c3013f4) or allow this
   contributor to.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | <no evidence yet> |
| A2 | <no evidence yet> |
| A3 | <no evidence yet> |
| A4 | <no evidence yet> |

## Result

None yet.

## Rulings I made

1. Base on strata-refound-build's head (411c5956), not 9748b770: its later commits carry the
   mutant runner by case (`refound_mutants.py`), which A2's mutants need.

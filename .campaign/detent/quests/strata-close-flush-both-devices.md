# strata-close-flush-both-devices: A plain close on two disks survives a power cut

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status strata-close-flush-both-devices`.

## Outcome

A plain-mode power cut after a `group::close` whose index and journal sit on two disks reopens the
group: it is never refused as "index older than the journal" (strata's durable head P_H below the
recovered log's base) or "journal older than the index" (P_H past the recovered log's end).

Found by journal-record-order's close-cut probe (its journal, "Proposed follow-up quest"):
`group_refound_test close-cut 16` at strata:9748b770 fails 7 "close cut, two disk, a write" seeds
with journal:8ffd0ea (job 261207-181256-760a42), and the same class at journal main 518a209 (job
261207-233339-dc5dd0, seeds 2 and 10). Cause, read from the source and not yet shown with a mutant:
a re-found's close flushes the journal device before each checkpoint's strata commit and the index
device after it (`group::flush_around_commits`, set by `refound()`); a plain `group::close` does
neither, and each drive orders only its own cache.

## Acceptance criteria

- A1 `group_refound_test close-cut 16` and `close-cut 41` at the quest's journal pin (journal-record-order's landed commit): 0 FAIL lines and 0 "holds no group" refusals; the same command at strata:9748b770 with that journal prints the "close cut, two disk, a write" FAIL lines (a fails-without job).
- A2 The flush is the minimum: only a close that commits a checkpoint with a new artifact flushes; a clean close, deferred or not, writes and flushes nothing (docs/mechanisms/group-close.md's table); a mutant dropping either flush (journal before, index after) fails close-cut: one fails-without job per mutant.
- A3 [artifact] The close's cost in plain mode on two disks, before and after, strict, in `docs/mechanisms/group-close.md`: one device flush per side per checkpointing close.
- A4 The suite and the refound sweeps (crash seeds 1-41, plain) pass at the landed code.

## Contracts

Consumes journal's close ordering at journal-record-order's landed commit (R4: the journal's close
is durable on return). Provides no new API; `group::close`'s durability statement in
group-close.md gains the two-device ordering.

## Decisions

- Lead: the fix is strata-side (flush around the close's checkpoint commits). A journal-side fix (a
  close record ordered after the caller's files on another device) would undo journal-record-order's
  ruling 7 and is the owner's; not taken.
- The first step bumps strata's journal pin to journal-record-order's landed commit.

## May land early

None: it is a durability change; everything waits for the review.

## Tasks

None: one contributor.

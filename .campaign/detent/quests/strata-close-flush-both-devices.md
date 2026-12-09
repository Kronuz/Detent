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

Widened by D196 (2026-12-08): the contributor found the same hazard after an ordinary checkpoint
(a write, a checkpoint, a power cut: `checkpoint-cut 16` fails 10 of 128 at strata:7720186a, probe
261208-083213-ed4fa6). Every checkpoint commit that adds an artifact flushes both devices, not only
the close's.

- A1 `group_refound_test close-cut 16` and `close-cut 41` at the quest's journal (journal:804b671, passed by `--ref`): 0 FAIL lines and 0 "holds no group" refusals; the same command at strata:9748b770 prints the "close cut, two disk, a write" FAIL lines (a fails-without job).
- A2 `checkpoint-cut 16` (an ordinary checkpoint, then a power cut, plain, two disks) passes: 0 FAIL; it fails at strata:7720186a (a fails-without job).
- A3 The flush is the minimum: a checkpoint or close that commits a new artifact flushes the journal device before strata's commit and the index device after it; a clean close, deferred or not, writes and flushes nothing (docs/mechanisms/group-close.md's table, checked by value); a mutant dropping either flush fails close-cut or checkpoint-cut (one fails-without job per mutant).
- A4 [artifact] The cost in plain mode on two disks, before and after, strict: per checkpoint and per checkpointing close, in `docs/mechanisms/group-close.md` (bench/refound/refound_cost.cc).
- A6 [artifact] The commit-site table (D197, V5 table-first): every place strata's head moves (checkpoint, close, `release_superseded`, the stale release queued at recover, `release_pins_held` at a deferred close, and any other the sweep finds), each with the journal device flush before it and the index flush after, in `docs/mechanisms/group-close.md`, one row per site with file:line.
- A7 A release cut: a multi-node plain two-disk cut that moves strata's head by a pin release passes (0 FAIL, 0 "journal older than the index" refusals); it fails without the release's journal flush (a fails-without job at a mutant dropping it).
- A5 The suite and the refound sweeps (crash seeds 1-41, plain) pass at the landed code.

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

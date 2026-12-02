# journal-clean-close: A close over superseded hard-state batches keeps the closed hard state in the table, and a shutdown's closes commit once

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status journal-clean-close`.

## Outcome

D176, Xapiand's clean close (docs/mechanisms/clean-close.md at Xapiand:fb31d5454, sections (b) journal part and (c), durability review APPROVE). Today Store::close requires a checkpoint covering every batch (journal.h:359), so a group whose only batches above its checkpoint are hard-state-only (an election's ballot) is released, not closed into the table; and every close commits its own table record, one sync per group. After this quest: (1) Store::close accepts batches above the base that hold only hard state superseded by the close, and the table entry's manifest carries the closed hard state (a format field; greenfield, no old-format reading); recovery takes the later of the checkpoint's and the record's hard state. (2) Store::close(deferred) stages the record on the host; Host::commit_closes() closes every record still staged and forgets their logs in one commit; the staged window follows the design's five rules (reopen withdraws, park skips, commit writes a staged entry open, commit_closes takes only still-staged records, delete or loss withdraws), and a failed commit_closes leaves each entry open and in doubt.

## Acceptance criteria

- A1 A close over hard-state-only batches closes into the table, its record holds the batches' latest hard state, and the log forgets them; a close with any log mutation above the base is still released (value tests).
- A2 Recovery from such a record, in the same process and in a new one, and after a kill before the next batch, takes the later hard state; a mutant that takes the checkpoint's fails.
- A3 A table of the staged window (the design's cases 1-5 plus a failed commit_closes and a crash between staging and commit), each row with a host test that checks values; mutants that skip the withdraw on reopen and that let park take a staged group are killed.
- A4 One commit_closes over N staged closes issues one sync (counted through the sync seam), against N today.
- A5 [artifact] The close and the staged window in journal's `docs/mechanisms/`.
- A6 The suite, ASan, TSan and CI pass.

## Contracts

Provides journal:close: Store::close over superseded hard-state batches, Store::close(deferred), Host::commit_closes(), and the manifest's closed hard state (format). consensus-lazy-noop-close consumes it; Xapiand pins it through consensus.

## Decisions

D176 (owner yes, 2026-12-01). Greenfield (D43): the manifest field is required, no old-format path.

## May land early

Tests and behavior-preserving refactors.

## Tasks

None: one contributor.


# journal-delete-flush-by-mode: The delete flushes the device only where a sync stays in the drive's cache

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status journal-delete-flush-by-mode`.

## Outcome

From journal-delete-power-atomic's durability re-review N4 (risk 4): the delete's device flush (D1) is redundant in full mode, whose syncs are already F_FULLFSYNC (probe 261207-*-ecc688 passes every case without it), and on Linux, where it costs a whole-filesystem syncfs per delete. It costs about 21 ms per full-mode delete on APFS (106 -> 128 ms median). After this quest Host flushes before a delete only when a sync stays in the drive's cache (plain mode on macOS), through a completion API that tells Host its flush mode (journal-delete-power-atomic's Ruling 9).

## Acceptance criteria

- A1 Full-mode deletes on macOS cost what they did before journal-delete-power-atomic (strict, before/after with an A/A band), and plain mode keeps D1's flush.
- A2 The crash cases of journal-delete-power-atomic (plain and full, the late-close kinds) still pass at every cut; a mutant that drops the plain-mode flush fails them.
- A3 completion's API for the flush mode is documented in completion and consumed by journal; a CHANGELOG line in each.
- A4 The suite and CI pass in completion and journal.

## Contracts

None beyond the quest's own repository.

## Decisions

Lead, 2026-12-07: a cost follow-up, not a defect; the completion API is a contract (a completion-side task or quest, the lead's to order).

Lead, 2026-12-26 (durability review D1): A1 is measured at the median: head 109.4 ms against 108.0 ms before journal-delete-power-atomic in exclusive job 261226-194312-68574e, inside the 2.0 ms A/A band. host-delete.md's Cost section also states the mean (118.8 against 108.7 ms) and the p90, and that about one delete in five takes about 150 ms with its cause unknown; the flush's removal is not that cause (tail probe 261226-194959-609f73: without the flush the mean is 17-37 ms lower in 6 of 6 paired rounds). The tail's cause is a hunt row, not this quest.

## May land early

Tests only.

## Tasks

None: one contributor.

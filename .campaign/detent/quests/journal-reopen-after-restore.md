# journal-reopen-after-restore: A shared Store restores a closed group's checkpoint before it reopens the group in the table

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status journal-reopen-after-restore`.

## Outcome

On the shared Host, `Store::recover_shared` reopens a closed group in the table only after the
caller has accepted everything the group's records hold: `admit` judges the table's checkpoint
record (it already runs first), then the checkpoint artifact is restored through the caller's
`restore`, and only then does `host_->reopen_group` change the table and the checkpoint record get
staged. A refusal from `admit` or `restore` (consensus-compat's `Unsupported` for an RFTBCKP or
RFTHARD version it does not know, or a `Corruption`) leaves the table entry, the group's closed
status and every file byte-identical, through a later table commit and a Host restart. Today
`reopen_group` runs between `admit` and `restore_checkpoint` (journal.h:704-711), so a refused
checkpoint leaves the group reopened (consensus-compat correctness review F3, probe P2).

## Acceptance criteria

- A1 A shared Store's closed group whose `restore` refuses: the table entry and its closed status
  are unchanged and the Host's files byte-identical right after the refusal, after the next table
  commit by another group, and after a Host restart; a test by value that fails without the change
  (--fails-without at main).
- A2 The same for an `admit` refusal, and for a closed group with no checkpoint artifact (the hard
  state judged by `admit`): tests by value.
- A3 A mutant that moves `reopen_group` back before `restore_checkpoint` is killed.
- A4 A refused-then-accepted recovery (the caller's second attempt accepts) reopens the group
  exactly once and recovers its state by value.
- A5 The suite and CI pass.

## Contracts

`Store::recover_shared`'s order is the contract consensus relies on: every judge runs before the
table changes. No signature changes. consensus-compat consumes it through Detent's consensus pin
(journal pin bump in consensus by the lead after this lands).

## Decisions

- Lead (2026-12-16): split from consensus-compat's review F3; consensus-compat lands after it.

## May land early

None.

## Tasks

None: one contributor (implementation, strong, high).

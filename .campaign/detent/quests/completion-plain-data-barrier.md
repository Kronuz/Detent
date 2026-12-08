# completion-plain-data-barrier: macOS plain sync_data orders the turn (F_BARRIERFSYNC)

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status completion-plain-data-barrier`.

Release (D193): no lost data. D198: journal-running-cut found that on macOS plain mode a turn's
`sync_data` is a bare fsync, which leaves the turn in the drive's cache unordered against later
turns; a power cut can keep turn N+2's sector and drop turn N's, and recovery reads that as damage
and loses the group (journal:8c9e116, docs/mechanisms/record-order.md).

## Outcome

On macOS in plain mode, `File::sync_data` (`SyncSite::data` in `sync_call`) issues
F_BARRIERFSYNC, so each turn reaches the device ahead of every later write. Full mode, Linux and
other platforms issue the calls they issue today. Still one call per turn.

## Acceptance criteria

- A1 `sync_call(SyncSite::data, FlushMode::plain, SyncPlatform::macos)` returns `barrier_fsync`; a test checks the whole table by value (every site, mode and platform) and fails at the mutant that restores fsync (a fails-without job).
- A2 [artifact] `docs/mechanisms/flush-mode.md` states what plain mode's `sync_data` orders and why (D198), and CHANGELOG.md names the change.
- A3 [artifact] The cost: F_BARRIERFSYNC against fsync per plain `sync_data` on this host, strict, before and after, in `docs/mechanisms/flush-mode.md` (p50 and p99 per call).
- A4 The suite passes.

## Contracts

Provides completion's sync-call table, consumed by journal and strata through `IO`. Changes no
format and no API.

## Decisions

- D198, by the lead.

## May land early

None.

## Tasks

- T1 The table change, its test and mutant, the doc and the cost (implementation, strong, high).

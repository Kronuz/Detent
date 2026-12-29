# completion-sync-flush-query: IO says whether its syncs need a device flush

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status completion-sync-flush-query`.

## Outcome

completion answers whether a sync in a given flush mode may leave its writes only in the drive's
cache, so they survive a power loss only after `flush_device()`: true for macOS plain, false for
macOS full (F_FULLFSYNC), Linux and elsewhere. The platform table lives once, beside `sync_call` in
`posix_sync.h`; `IO` exposes it as a virtual query that defaults to true (a caller that skips the
flush on false never skips one it needs), and `PosixIO` answers by its mode.

## Acceptance criteria

- A1 `syncs_need_device_flush(FlushMode, SyncPlatform)` holds the table for every mode and platform, checked by static_asserts, and `PosixIO` in each mode answers that function: a test in the suite, with a fails-without at a mutant that answers false for macOS plain.
- A2 [artifact] completion's flush-mode docs carry the query's row and the CHANGELOG a line: `CHANGELOG.md`: "syncs_need_device_flush"
- A3 The suite and CI pass.

## Contracts

Provides `completion:sync-flush-query`:
`constexpr bool syncs_need_device_flush(FlushMode mode, SyncPlatform platform = host_sync_platform) noexcept`
in `include/completion/posix_sync.h`, and `virtual bool IO::syncs_need_device_flush() const noexcept`
(default true; `PosixIO` overrides by its sync mode; a wrapper IO forwards). The exact text is in
journal-delete-flush-by-mode's journal, "Blocked on".

## Decisions

Lead, 2026-12-26: option (a) of journal-delete-flush-by-mode's journal: completion owns the predicate and its table; faultlab models it (faultlab-sync-flush-model); a HostOptions field was rejected (the mode would be chosen twice).

## May land early

None: the query is public API.

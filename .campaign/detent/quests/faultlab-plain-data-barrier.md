# faultlab-plain-data-barrier: faultlab models macOS plain sync_data as a barrier

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status faultlab-plain-data-barrier`.

Release (D193): no lost data. D198: faultlab's `call_for` mirrors completion's `sync_call`; it
must model completion-plain-data-barrier's change so journal and strata power-cut tests see the
calls the host issues.

## Outcome

faultlab's `call_for(sync_site::data, flush_mode::plain, sync_platform::macos)` is
`barrier_fsync`, a push that closes an ordering epoch and does not persist, exactly as
completion issues it. Everything else in the table is unchanged.

## Acceptance criteria

- A1 A test checks `call_for` by value for every site, mode and platform, and one power-cut case shows a plain macOS `sync_data` ordering its write ahead of a later write (the later write survives only if the earlier one does); it fails at the mutant that restores fsync (a fails-without job).
- A2 [artifact] faultlab's docs name the change and D198; CHANGELOG.md names it.
- A3 The suite passes.

## Contracts

Provides faultlab's model of completion's sync calls, consumed by journal and strata tests.

## Decisions

- D198, by the lead.

## May land early

None.

## Tasks

- T1 The table change, its tests and mutant, the doc (implementation, strong, high).

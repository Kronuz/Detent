# faultlab-sync-flush-model: faultlab models whether a sync needs a device flush

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status faultlab-sync-flush-model`.

## Outcome

faultlab's simulated filesystem answers `syncs_need_device_flush()` from its own persistence model,
so a journal test running on `fl::io` takes the no-flush path in full mode exactly where the real
`PosixIO` would.

## Acceptance criteria

- A1 `filesystem::syncs_need_device_flush()` is `!persists(call_at(sync_site::file), platform_)` under its lock and `io::syncs_need_device_flush()` forwards to it; a test checks its answer equals completion's `syncs_need_device_flush` for every mode and platform, with a fails-without at a mutant.
- A2 [artifact] A CHANGELOG line: `CHANGELOG.md`: "syncs_need_device_flush"
- A3 The suite and CI pass.

## Contracts

Consumes `completion:sync-flush-query` (completion-sync-flush-query).

## Decisions

Lead, 2026-12-26: option (a), see completion-sync-flush-query.

## May land early

None: the query is public API.

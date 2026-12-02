# faultlab-flush-device: journal

State: waiting on jobs 261201-182016-b638e0 261201-182023-b8ac8c 261201-182025-aed8ac 261201-182027-97e372
Quest: .campaign/detent/quests/faultlab-flush-device.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Code at faultlab:08dcfcb (quest branch): op::flush_device, io::flush_device, recorder::flush_device,
tests in model_test and recorder_test, docs/CHANGELOG, completion pinned at 9ca83cc. Jobs submitted
for A1, A2, A4 (ids in Evidence).

## Next

1. When the jobs pass, push the branch; re-pin completion to main's hash when the lead gives it.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | jobs 261201-182016-b638e0 (model+faultfs at faultlab:08dcfcb), 261201-182025-aed8ac (fails-without at mutant faultlab:983bf7e) |
| A2 | job 261201-182023-b8ac8c (recorder test) |
| A3 | docs/mechanisms/crash-model.md#device-flush, docs/api.md, CHANGELOG.md 2026-12-01 at faultlab:08dcfcb |
| A4 | suite 261201-182027-97e372; CI after push; completion pinned at 9ca83cc |

## Result

faultfs and the recorder implement completion's flush_device (docs/mechanisms/crash-model.md#device-flush,
docs/api.md, CHANGELOG 2026-12-01).

## Rulings I made

- Plain mode only: flush_device settles pushed file bytes (settle_staged) and pushed directory names
  (log entries a plain sync_directory marks `pushed`), not names no directory sync covered. Full mode
  does nothing since every sync already flushes the device.
- op::flush_device counts as a mutation and a sync (`syncs()`).
- Mutant for A1: faultlab:983bf7e on branch mutant/faultlab-flush-device (flush_device a no-op in plain mode).
- completion's PosixIO now needs an explicit FlushMode; recorder_test builds it with `full` (the shadow's default).

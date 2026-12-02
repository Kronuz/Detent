# faultlab-flush-device: journal

State: waiting on jobs 261201-183357-7486fa 261201-183400-fffe32 261201-183337-05e14d 261201-183341-5ec097 261201-183344-7c5f2e 261201-183404-bca20d
Quest: .campaign/detent/quests/faultlab-flush-device.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Review round 1 fixed at faultlab:038223e (F1, F2; N2 done, N1 and N3 left). Round 0 code at faultlab:08dcfcb: op::flush_device, io::flush_device, recorder::flush_device,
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
| A1 | jobs 261201-183357-7486fa (model+faultfs at faultlab:038223e), 261201-183337-05e14d (fails-without: the F1/F2 tests at 08dcfcb's filesystem.h, faultlab:4d263d4 on mutant/faultlab-flush-device-r2); earlier 261201-182025-aed8ac at mutant 983bf7e |
| A2 | job 261201-183400-fffe32 (recorder test at 038223e) |
| A3 | docs/mechanisms/crash-model.md#device-flush, docs/api.md, CHANGELOG.md 2026-12-01 at faultlab:08dcfcb |
| A4 | suite 261201-183404-bca20d; CI after push; completion pinned at 9ca83cc |

Review round 1 (correctness, CHANGES at 08dcfcb): F1=261201-183357-7486fa F2=261201-183357-7486fa
Fix: flush_device applies the pushed names to durable_names_ in log order (F1) and no longer skips full mode (F2).
Tests: model_test rename, remove, recreate, overwrite (F1) and "flush_device in full mode settles the pushes" (F2); they fail at 08dcfcb's filesystem.h (261201-183337-05e14d).
Probes rerun at the fix: 261201-183341-5ec097 (control, rename, remove, recreate, overwrite), 261201-183344-7c5f2e (switch-flush).
N1 (one device-flush routine for persisting syncs) not done: the lead's call. N2 done. N3 left.
completion-flush-device landed at 9ca83cc, the pin; no re-pin.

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

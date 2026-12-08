# faultlab-plain-data-barrier: journal

State: waiting on jobs 261208-115708-9890b9 261208-115710-0dff75 261208-115712-6dc76d
Quest: .campaign/detent/quests/faultlab-plain-data-barrier.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 code at faultlab:1e9cf69 (mutant faultlab:52a288b1, refs/mutants/faultlab-plain-data-barrier-fsync: call_for's data row back to fsync). Pushed. Jobs: A1 9890b9 (model_test at head), A1 fails-without 0dff75 (mutant), A3 suite 6dc76d.

## Next

1. Read the round's jobs whole; fill the Evidence table.

## Blocked on

Nothing. msg-975 (the file set lacked filesystem.h and file.h): the lead widened it to include/faultlab/faultfs/**.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | pending |
| A2 | `docs/mechanisms/crash-model.md`, "Plain and full syncs": "A plain `File::sync_data` on macOS is F_BARRIERFSYNC, as completion issues it (D198)"; `docs/api.md`: "set_flush_mode(flush_mode, sync_platform = host_platform)"; CHANGELOG.md 2026-12-08 "macOS plain `sync_data` is a barrier in the model" |
| A3 | pending |
- Lead: 261208-120318-eb4e6b and 261208-120320-237ee1 (the durability reviewer's consumer probes) exit non-zero on 3 journal_sync_mode tests "Not Run": the probe built only named targets; its base run shows the same 3, so they say nothing about this change.

## Result

Pending the round's jobs.

## Rulings I made

- A plain macOS `sync_data` closes an epoch exactly as `order_files_and_directory` does: its mark is at the log's end, so namespace ops logged before it are ordered too (the model's device-wide barrier, one shape for every ordering point). It does not hide the journal's reclaim class (journal record-order.md L5): a turn written into a renamed segment is staged at the same epoch as the rename's cut, so a cut at that epoch still keeps the write and drops the rename.
- The barrier pushes `synced()` bytes (mapped stores stay unmapped, as File::sync leaves them) and counts as one `op::sync`, not a `sync_directory`: it is one call. A fault before its effect closes no epoch; one after it has closed one.
- The power-cut case uses two turns of one file and a later fsync'd write to another file: each later write survives only with every earlier turn, and every prefix (ooo, koo, kko, kkk) is reached over 512 seeds.

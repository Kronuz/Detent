# completion-plain-data-barrier: journal

State: waiting on jobs 261208-115728-401911 261208-115730-302ce6 261208-115418-0270c1
Quest: .campaign/detent/quests/completion-plain-data-barrier.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 code at completion:2d5217a, mutant f1 re-anchored at completion:70f2742 (tools/mutants.py, by the lead's instruction after suite 76b2c2 failed only completion_mutants_anchors). Fails-without 1576bb at mutant completion:b05b2e2d (refs/mutants/completion-plain-data-barrier-fsync) passed: "FAIL sync_call(data, plain, macos) is fsync, want barrier_fsync". A1 2482bc cancelled (superseded by the head's). Pushed 70f2742; A1 401911 and suite 302ce6 at it; A3 0270c1 (strict, at 2d5217a, same headers and probe) stays queued.

## Next

1. Read the round's jobs whole; fill A3's numbers into docs/mechanisms/flush-mode.md "Cost" (COST_PENDING) and the Evidence table.

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | pending |
| A2 | `docs/mechanisms/flush-mode.md`, "`sync_data` in plain mode: a barrier per turn": "On macOS in plain mode `File::sync_data` ... issues `F_BARRIERFSYNC`, still one call per turn (D198)"; CHANGELOG.md 2026-12-08 "macOS plain mode orders each turn" |
| A3 | pending |
| A4 | pending |

## Result

Pending the round's jobs.

## Rulings I made

- A `sync_data` barrier does not raise the barrier warning: a `PosixFile` cannot reach its backend's `note_barrier_volume` without growing the 16-byte file or changing the API; the volume warns at the backend's first ordering point. Stated in barriers.md "Limits".
- A3's probe is test/sync_data_cost_probe.cc, built by test/sync_data_cost.sh against each tree through a generated CMake project (bench/ and CMakeLists.txt are outside the file set). Turns overwrite a preallocated, synced file, 4 KiB each, as a preallocated turn log does.
- timing_calls' macOS seam now slows `fcntl` too (the turn's SyncData is now an fcntl), and timing_flush_device checks the timed call on macOS as well.
- tools/mutants.py is outside the file set; the lead directed f1's re-anchor (msg in this session). f1 now restores fsync at the data row and expects killed on every platform: table_rows checks the macOS row by value everywhere.
- errno_rule covers the sync_data barrier's failure (errno, no full flush), unsupported fallback (full flush) and EINTR retry: the transitions the new call site adds.

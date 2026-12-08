# completion-plain-data-barrier: journal

State: waiting on jobs 261208-115410-2482bc 261208-115412-1576bb 261208-115418-0270c1 261208-115420-76b2c2
Quest: .campaign/detent/quests/completion-plain-data-barrier.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 code at completion:2d5217a, pushed (mutant completion:b05b2e2d, refs/mutants/completion-plain-data-barrier-fsync: the data row back to fsync). Jobs: A1 2482bc (tests at head), A1 fails-without 1576bb (mutant), A3 0270c1 (strict, before 718aa37 vs after), A4 suite 76b2c2.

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
- errno_rule covers the sync_data barrier's failure (errno, no full flush), unsupported fallback (full flush) and EINTR retry: the transitions the new call site adds.

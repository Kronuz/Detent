# completion-plain-data-barrier: journal

State: waiting on jobs 261208-122754-d793df 261208-122749-dfc09e
Quest: .campaign/detent/quests/completion-plain-data-barrier.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Session 2 (after a context-limit stop). Review durability: CHANGES, R1 fixed at completion:70f2742 (suite 302ce6 passed; the lead accepts). A3 job 0270c1 was invalid: both arms printed "sync_data issues barrier_fsync". Cause: its build read `$JOB_REF_base`, unset (the runner exports `$JOB_REF_BASE`), and `cd ""` left the before tree at the head's checkout. completion:5481b63 fixes test/sync_data_cost.sh (refuses a missing or repeated tree; each probe includes its own tree's posix_sync.h by path; the run fails when both trees name the same call) and the probe (records through the seam the call each timed sync_data issues; "FAIL arm" and exit 1 when it is not the one its table names), plus R2 (README.md:80) and R5. A3 rerun d793df (strict, 16 x 1000, ref base=718aa37); negative probe dfc09e (both arms at the head, must print "FAIL arm").

## Next

1. Fill A3's numbers from d793df into flush-mode.md "Cost"; commit; push; `campaign verify --for A4` at the final head.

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

# completion-plain-data-barrier: journal

State: ready for review
Quest: .campaign/detent/quests/completion-plain-data-barrier.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Session 2 (after a context-limit stop). Review durability: CHANGES, R1 fixed at completion:70f2742 (suite 302ce6 passed; the lead accepts). A3 job 0270c1 was invalid: both arms printed "sync_data issues barrier_fsync". Cause: its build read `$JOB_REF_base`, unset (the runner exports `$JOB_REF_BASE`), and `cd ""` left the before tree at the head's checkout. completion:5481b63 fixes test/sync_data_cost.sh (refuses a missing or repeated tree; each probe includes its own tree's posix_sync.h by path; the run fails when both trees name the same call) and the probe (records through the seam the call each timed sync_data issues; "FAIL arm" and exit 1 when it is not the one its table names), plus R2 (README.md:80) and R5. A3 rerun 261208-122754-d793df (strict, 16 x 1000, ref base=718aa37): before table=fsync issued=fsync p50 34.2 us p99 96.5 us; after table=barrier_fsync issued=barrier_fsync p50 245.0 us p99 1779.4 us. Negative probe 261208-122749-dfc09e (both arms at the head) exits 1: "FAIL arm: both trees name barrier_fsync; nothing to compare". Numbers in flush-mode.md "Cost" at completion:9289796 (pushed).

## Next

1. Lead: correctness review and CI run 48155127670 (queued) at completion:9289796.

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261208-123444-8c3144; fails without: 261208-115412-1576bb |
| A2 | `docs/mechanisms/flush-mode.md`, "`sync_data` in plain mode: a barrier per turn": "On macOS in plain mode `File::sync_data` ... issues `F_BARRIERFSYNC`, still one call per turn (D198)"; CHANGELOG.md 2026-12-08 "macOS plain mode orders each turn" |
| A3 | `docs/mechanisms/flush-mode.md` "Cost": fsync p50 34.2 us, p99 96.5 us; F_BARRIERFSYNC p50 245.0 us, p99 1,779.4 us (strict job 261208-122754-d793df, issued call checked per arm) |
| A4 | 261208-123338-190fb4 |

## Result

completion:9289796. Plain macOS `sync_data` issues F_BARRIERFSYNC (include/completion/posix_sync.h); table test test/sync_primitives_test.cc `table_rows`; mutant f1 in tools/mutants.py; docs/mechanisms/flush-mode.md ("sync_data in plain mode", "Cost"), barriers.md, README.md, CHANGELOG.md; cost probe test/sync_data_cost.sh and test/sync_data_cost_probe.cc. Suite 28/28 at the head. Cost: +211 us per turn at p50 (7.2x), +1.7 ms at p99 (18x).



## Rulings I made

- A `sync_data` barrier does not raise the barrier warning: a `PosixFile` cannot reach its backend's `note_barrier_volume` without growing the 16-byte file or changing the API; the volume warns at the backend's first ordering point. Stated in barriers.md "Limits".
- A3's probe is test/sync_data_cost_probe.cc, built by test/sync_data_cost.sh against each tree through a generated CMake project (bench/ and CMakeLists.txt are outside the file set). Turns overwrite a preallocated, synced file, 4 KiB each, as a preallocated turn log does.
- timing_calls' macOS seam now slows `fcntl` too (the turn's SyncData is now an fcntl), and timing_flush_device checks the timed call on macOS as well.
- A3's probe now records the issued call through the test seam and fails ("FAIL arm") when it is not the one its tree's table names, or when both trees name the same call; the build refuses a missing or repeated tree. Lead's msg in this session.
- README.md:80 (R2) and flush-mode.md's blank line (R5) fixed at completion:5481b63; R3 (journal's tests at the pin bump) and R4 (no change) are not this quest's.
- tools/mutants.py is outside the file set; the lead directed f1's re-anchor (msg in this session). f1 now restores fsync at the data row and expects killed on every platform: table_rows checks the macOS row by value everywhere.
- errno_rule covers the sync_data barrier's failure (errno, no full flush), unsupported fallback (full flush) and EINTR retry: the transitions the new call site adds.

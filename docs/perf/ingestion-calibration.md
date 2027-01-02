# Ingestion calibration: the 500k-key seed on three voters

## Question

How long three voters take to seed 500,000 mixed definitions from four producers in transactions
of up to 128 operations, where that time goes on the leader, and what limits throughput. This is
the RC-3 first step: it measures and attributes, and changes no code.

## Harness

`tests/detent_system/run_ingestion_calibration.py` reuses `authority.py` (three voters, one TLS
connection per request, `Connection: close`), `mixed.py` (`MixedWriters`: each producer opens its
session, then submits its ordinals in transactions of 128 serially, one outstanding command per
producer) and the capacity-5000000 profile. Each repeat starts three fresh voters.

Seed boundaries are the client's `time.monotonic_ns()` immediately before `prepare` and after its
last receipt, the final receipt included. Every voter's `/health` is taken twice:

1. Before: once two snapshots 300 ms apart show the same commit, revision and completion counts on
   every voter (the voters are quiet, so no work lies between the capture and the seed start).
2. After: the first snapshot whose capture (reply time minus `snapshot_age_ms`, less 1 ms for the
   age's rounding) follows the final receipt. The gap between the receipt and the capture is
   recorded; it holds no requests.

The leader's phases are the before-to-after deltas:

| Phase | Source | What it includes |
|---|---|---|
| Write, Sync, DirectorySync, other | `io_submitted_to_reaped_ns` by primitive | Queue admission, the call, notification and the owner's reaping |
| Sync calls | `storage_wait_ns` | The sync calls themselves, timed at the call by the journal's sync seam, while the owner sleeps on them |
| Queue and reaping | Sync + DirectorySync occupancy minus sync calls | Worker queueing, notification, reaping, and any sync time while the owner was awake |
| Residual | Seed interval minus storage occupancy | Time the leader's storage is idle: HTTP and TLS, proposal, replication, apply, client |
| Request overlap | `publisher_admitted_to_ready_ns` and client latency sums over the interval | Mean requests in flight; overlapping intervals, never added to storage time |

Occupancy is serial time only while `io_maximum_outstanding` is 1; each table says so. After each
seed, `verify` reads every definition through quorum-backed reads and compares it with the
oracle, and checks every producer's retained receipt.

`--profile` samples the leader with macOS `sample` (2 ms interval, 20 s chunks) through each timed
interval. Per thread it reports running seconds (leaf frames that are not waits), storage-call
seconds (leaves in `fsync`, `fcntl`, `pwrite` and the like) and running hand-off frames (spin,
yield, unfair-lock slow paths). Samples scale to seconds by each chunk's length over its sample
count. `--hot-seconds S` then has each producer rewrite its 5 of 20 hot keys, one transaction per
turn, for S seconds, and verifies the complete state again.

## Decision rules, fixed before data

1. A4: the 10K seed reproduces seeding-waits' 10.084 to 10.363 s when the A/A pair's interval
   widened by its own spread, `[min - spread, max + spread]`, meets that range. Otherwise the 500k
   rows do not count until the difference is explained.
2. A2: the phase sums account for the seed when the residual is stated with what it contains; the
   residual's share is reported, not bounded in advance.
3. A3: a hand-off queue spins when a thread's running samples in spin or yield frames exceed 5% of
   its sampled time, or a thread runs for more than 50% of the seed with no storage work.

## Results

Pending the jobs listed in the quest journal.

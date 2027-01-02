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

The leader's phases are the before-to-after deltas. The leader's journal runs one storage job at
a time (`io_maximum_outstanding` is 1 in every row), so its job times are serial and add:

| Phase | Source | What it includes |
|---|---|---|
| Write | `io` Write primitive time | The `pwrite` calls of each append |
| Sync calls | `storage_wait_ns` | The sync calls (`F_FULLFSYNC` through `SyncCalls::issue`), timed at the call while the owner sleeps on them; a lower bound |
| Other primitives | `io`, every primitive but Write | Scan and Next (directory listing), Sync and DirectorySync primitives, Create, Remove |
| In-job rest | `io_original_drive_ns` minus the above | The driver's own work inside a job |
| Queue and reaping | `io_job_settlement_ns` minus `io_original_drive_ns` | Admission to the driver, notification, the owner's reaping |
| Residual | Seed interval minus settlement | Time the leader's storage is idle: HTTP and TLS, proposal, replication, the followers' journals, apply, client |
| Request overlap | `publisher_admitted_to_ready_ns` and client latency sums over the interval | Mean requests in flight; overlapping intervals, never added to storage time |

The residual's context comes from counters that overlap storage and each other, so they are
reported beside it and never summed: the owner loop's CPU (`owner_turn_cpu_ns`), its wake lateness
(`wake_lateness_ns`), replication responses (`append_emit_to_response_ns`) and each follower's own
settlement.

Seed and verify run as separate jobs: the verify restarts the three voters on the seed's kept
state, so it also checks restart recovery. It then `verify` reads every definition through quorum-backed reads and compares it with the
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

Host: 16-CPU x86_64 Mac, macOS 24.6.0, APFS, strict holds (no core split on macOS), one-minute load
2.4 to 3.7 at each start. The rows come from strict jobs at `Detent:ddfd154a` (main plus this harness;
`detent-authority` RelWithDebInfo), listed in the quest journal; the evidence jobs rerun the same
commands at the quest head, whose source differs only by this page and main's relay tests.

### A4: the 10K baseline is not reproduced

| Repeat | Seed | Receipts/s | Leader jobs | Writes | Sync calls | Directory syncs | Driver | Settlement | Residual |
|---|---|---|---|---|---|---|---|---|---|
| seeding-waits (`Detent:1cc2f38a`) | 10.084, 10.363 s | 7.7 to 7.9 | 1,385 | | 5.963 s (140 file, 70 directory) | 70 | 7.254 s | | |
| 0 | 3.030 s | 26.4 | 1,970 | 84 | 0.986 s | 0 | 1.474 s | 1.536 s | 1.494 s (49.3%) |
| 1 | 3.277 s | 24.4 | 1,950 | 88 | 1.048 s | 0 | 1.613 s | 1.676 s | 1.601 s (48.9%) |

The A/A spread is 0.247 s, so rule 1's interval is 2.783 to 3.524 s, which does not meet 10.084 to
10.363 s: main seeds 10K 3.1 to 3.3 times faster. The counters name the difference. Seeding-waits'
journal ran 70 cycles with two file syncs and one directory sync each, 5.963 s of sync; main's
leader advances its commit 21 to 22 times, issues its sync inside each of 84 to 88 Write jobs
(about 11.5 ms each) and no directory sync while seeding, 1.0 s of sync in all. Main's driver time
is 5.7 s lower (5.0 s of it sync), 81% of the 7.1 s wall difference; the rest lies outside storage,
which seeding-waits did not split. The 12,428 commits between the two builds are not bisected. R1's shared namespace is the
other difference; with syncs gone from the directory path it cannot be separated from this pair.

### A1 and A2: 500,000 definitions, four producers, 128 per transaction

| Run | Seed | Receipts/s | Ops/s | Commit advances | Writes | Write | Sync calls | Other primitives | In-job rest | Queue and reaping | Settlement | Residual | Verify (restart, read) |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| r1 | 180.232 s | 21.7 | 2,774 | 1,036 | 4,685 | 23.418 | 52.115 | 4.366 | 1.895 | 3.737 | 85.531 s (47.5%) | 94.701 s (52.5%) | 34.2 s, 19.4 s |
| r2 | 173.440 s | 22.5 | 2,883 | 1,036 | 4,688 | 21.846 | 48.462 | 3.708 | 2.027 | 3.558 | 79.602 s (45.9%) | 93.839 s (54.1%) | 64.5 s, 48.0 s |
| r3 | 173.675 s | 22.5 | 2,879 | 1,038 | 4,694 | 22.012 | 49.094 | 3.660 | 2.036 | 3.476 | 80.279 s (46.2%) | 93.396 s (53.8%) | 30.7 s, 23.0 s |
| r4 (profiled) | 182.425 s | 21.4 | 2,741 | 1,046 | 4,727 | 22.532 | 49.796 | 4.505 | 2.601 | 3.819 | 83.254 s (45.6%) | 99.171 s (54.4%) | 9.5 s, 10.9 s |

Every run verified all 500,000 definitions and every retained receipt after a restart. The three
unprofiled seeds span 173.4 to 180.2 s (spread 6.8 s, 3.9%); the profiled r4 is 1.2% slower than r1. The verify times vary 3x with the host's other load (light jobs ran beside them); they
are correctness checks, not measurements.

Per commit advance (about 483 operations, 3.8 transactions, one from each producer) the round takes
167 to 174 ms. The leader's serial storage accounts for 77 to 83 ms of it: 4.5 Write jobs of 5.0 ms
of `pwrite` and 10.3 to 11.1 ms of `F_FULLFSYNC` each, plus about 23 Scan and 100 Next jobs listing
the journal directory (3.7 to 4.5 s per seed, 2.5%). Queue and reaping is 3.5 to 3.8 s (2%) over
about 106,000 jobs.

The residual, 52.5 to 54.4% or 90 to 95 ms per round, is stated, not decomposed: the leader's storage
is idle then. The counters that overlap it, per round: owner CPU 27.7 to 29.3 ms, each follower's
own storage settlement 52 to 62 ms (their sync calls 36 to 44 ms), replication responses 5 ms, the
leader's history (checkpoint) drive 58 to 68 jobs and 6.8 to 9.3 s per seed. If each round runs the
leader's journal, then a follower's, then the owner's turns in sequence, 77 + 53 + 28 = 158 ms of
167 to 174 ms would be covered; that ordering is a hypothesis these counters cannot prove, since
they overlap.

### A3: hot rewrites and the leader's profile

Sixty seconds of 20 hot keys rewritten by the four producers (5 keys each, one transaction per
turn) after r4's restart: 2,296 receipts (38.2/s, 191 ops/s), 586 commit advances (102 ms each),
settlement 36.349 s (60.5%: Write 8.660, sync calls 26.101), residual 23.735 s (39.5%); the complete
state verified after it. Small transactions shift the round toward the sync: 43% of the interval is
`F_FULLFSYNC`.

The leader's profile during r4's seed (2 ms samples, 182 s):

| Thread | Running | Storage calls | Top running frames |
|---|---|---|---|
| Owner loop | 50.1 s (27%) | 1.1 s (wake-pipe `write`) | SHA-256 4.0 s, `__thread_selfusage` 2.8 s, `mach_timebase_info` 2.7 s, malloc 2.5 s |
| Journal worker | 1.3 s | 75.0 s: `F_FULLFSYNC` 52.3 s, `pwrite` 22.2 s, directory scans 0.4 s | directory listing |
| Second storage worker | 0.1 s | 9.4 s: syncs 6.8 s, `pwrite` 1.1 s | |
| Reactors 0 to 3 | 2.0 to 2.1 s each | under 0.05 s | OpenSSL bignum (a TLS handshake per request) |

No thread shows spin, yield or unfair-lock frames, and no thread runs more than 50% of the seed
without storage work (the owner loop runs 27%), so by rule 3 no hand-off queue spins: the profile
does not support Xapiand triage #27 here. The hot interval's profile agrees (owner 9.5 s of 60 s,
journal worker 35.2 s in storage calls, no spin frames). The owner's own timing counters
(`__thread_selfusage`, `mach_timebase_info`) take 5.5 s, 11% of its running time.

### The remaining limit

The seed is latency-bound by its closed loop: four producers with one command outstanding each
(overlap 3.86 server, 3.99 client) finish a transaction per 171 to 180 ms from admission to ready,
so throughput is 4 / 0.178 s = 22 receipts/s, 2,750 to 2,880 ops/s. Inside that latency the
leader's journal is busy 46 to 48% of the time, about two-thirds of it in `F_FULLFSYNC` at 10 to
11 ms per write; the other half of each round is spent outside the leader's storage, and
"Round attribution" below places it per round. The 100 directory-listing jobs per round are a
2.5% term.

## Round attribution

### The round trace

A build with `-DCMAKE_CXX_FLAGS=-DDETENT_ROUND_TRACE` compiles a per-voter event trace into
`service_runtime.cc`; a default build compiles none of it (no input, no branch, no file). Each
voter appends 32-byte records (steady-clock ns, kind, three values) from its start and writes them
once at stop to `<journal directory>.round-trace`. All voters share the host's steady clock, so
their events order without mapping.

| Kind | Site | Values |
|---|---|---|
| JobAdmitted, JobEnded | a storage job's admission and its driver's end | first primitive kind; settlement ns |
| Send | the owner's `take_network_actions()` | AppendRequest or AppendResponse; peer; last or matched index |
| Commit | after `node.service`, when `committed()` rises | committed, applied |
| Receipt | a Command's completion | completion index, request id |
| Turn | each owner turn | duration, CPU ns |
| Admitted, Taken, Proposed | HTTP admission, the owner taking the Command from its queue, `propose_prepared` accepted | proposal id, tasks |

`--trace present` reads the three traces and checks every kind on every voter; `--trace absent`
checks a default build writes none. The harness tiles each interval between two leader commit
advances along the round's critical path: the previous commit, the first receipt after it, the
next proposal's HTTP admission, the owner taking it, the proposal, then the quorum's
second-completing branch (the leader's first Write job after the proposal, or a follower's request
send, append job and AppendResponse), and the commit. Segments end at these events, so they
tile the round exactly; a round missing an event is `unplaced`, the residual. Inside each segment
the harness also reports the time the segment's process ran owner turns or storage jobs, and the
time the leader's storage ran; those overlap and are never added.

### Results

Three strict seeds of the trace build at `Detent:b31d0924`, each followed by its restart-and-verify
job on the kept state (all exit 0, all 500,000 definitions and every receipt verified): r1
270102-040915-b04b1f (verify 270102-040918-0c2fb2), r2 270102-040920-2594db (270102-040924-19faab),
r3 270102-040926-a083e4 (270102-040929-cc629b). The trace tests are 270102-040857-bc5071 (trace
build: every kind on every voter) and 270102-040900-c09286 (default build: no trace file).

| Run | Seed | Rounds | Round ms p10 / p50 / p90 / mean | Unplaced |
|---|---|---|---|---|
| r1 | 178.490 s | 1,049 | 130.3 / 151.4 / 213.3 / 170.0 | 0.0% |
| r2 | 179.296 s | 1,048 | 127.2 / 150.9 / 212.9 / 170.9 | 0.0% |
| r3 | 180.340 s | 1,053 | 126.0 / 152.4 / 214.5 / 171.1 | 0.0% |

The traced seeds (178.5 to 180.3 s) fall inside the untraced runs' 173.4 to 180.2 s above; the
trace's cost was not A/B-measured. Every round of the three runs is placed; the rounds cover all
but 0.13 to 0.16 s of each seed (the time before the first commit inside it).

Per round, mean ms (share of the round) and what ran inside it, r1 to r3:

| Part | Segment | ms per round | Share | Busy inside |
|---|---|---|---|---|
| Commit to reply | `receipt`: commit advance to the first receipt | 42.0 to 47.5 (p50 39.7 to 42.8) | 24.6 to 27.9% | leader owner 13.6 to 15.7, leader storage 8.5 to 9.5 |
| Client, TLS, HTTP | `client_and_http`: receipt to the next proposal's admission | 5.4 to 5.6 | 3.2 to 3.3% | client work |
| Batch hold | `batch_hold`: admission to the owner taking it | 3.2 to 4.6 (p50 5.1) | 1.9 to 2.7% | the owner's 5 ms hold |
| Encode and seal | `encode_and_seal`: taken to proposed | 6.9 to 8.0 | 4.0 to 4.7% | leader owner 2.1 to 3.2 |
| Leader storage before the send | `leader_send`: proposed to the AppendRequest | 31.2 to 32.9 (p50 25.1 to 25.2) | 18.4 to 19.2% | leader storage 28.5 to 29.8 (90 to 92%) |
| Transit to the follower | `to_follower`: the send to the follower's append job | 4.1 to 5.8 (p50 0.53 to 0.56) | 2.4 to 3.4% | follower owner 3.4 to 5.1 |
| Follower journal | `follower_write`: its append job | 22.8 to 23.9 (p50 20.5 to 20.7) | 13.4 to 14.0% | follower storage, all of it |
| Follower reap and ack | `follower_reaping`, `follower_ack` | 1.5 to 1.8 | 0.9 to 1.0% | |
| Leader storage after the ack | `to_commit`: the ack to the commit advance | 45.9 to 48.6 (p50 40.2 to 40.3) | 27.0 to 28.4% | leader storage 37.3 to 39.5 (81%), leader owner 7.5 to 7.8 |

The leader's own append is never the second-completing branch: its first Write job after the
proposal settles before either follower acks in every round, so `leader_queue`, `leader_write`
and `leader_reaping` are 0 in all three runs. What the commit waits on after the ack is the
leader's later storage jobs: 81% of `to_commit` is leader storage.

The leader's storage is busy 81.9, 84.6 and 85.2 s inside the rounds, 78.1 to 80.9 ms per round
(45.9 to 47.3%), which is all of its settlement (81.98, 84.71, 85.27 s): none of the leader's
storage runs off the round's path. Only 1.0 to 1.4 ms per round of it overlaps a follower's
journal. The round is serial: the leader's journal (29 ms), then the AppendRequest and a
follower's journal (28.5 to 30.9 ms with transit and ack), then the leader's journal again (37 to
40 ms), then the reply and the next proposal's client, hold and encoding (59 to 64 ms).

Idle on the path, time in which the segment's process runs neither an owner turn nor a storage
job, is 20.3 to 21.5% of the rounds at least and 31.4 to 33.3% at most (the two busy measures
overlap). Client, TLS and the batch hold account for 5.6 to 5.9 points of it by design. The rest
is mostly commit to reply: 19.7 to 22.3 ms per round in which the leader neither turns nor
stores; the trace places that wait after the commit and before the reply but does not name it.

### The largest part

The leader's serial storage on the commit path, 78 to 81 ms of each 170 to 171 ms round (46 to
47%), of which 66 to 69 ms sit between the proposal and the commit (`leader_send` and
`to_commit`) and never overlap the followers' journals. The untraced runs above measure about
4.5 Write jobs per round of 5 ms of `pwrite` and 10 to 11 ms of `F_FULLFSYNC` each, plus the
directory listings; the trace does not say which of them the AppendRequest and the commit advance
wait for, since it records a job's first primitive only.

Two bounds follow from the measured parts. Sending the AppendRequest at the proposal, beside the
leader's journal, removes at most the follower branch's 28.5 to 30.9 ms per round (17 to 18%). One
Write job per round instead of about 4.5 removes at most 3.5 x 15.5 = 54 ms (32%). The second
largest part, commit to reply at 42 to 48 ms, holds the path's unnamed 20 to 22 ms of idle.

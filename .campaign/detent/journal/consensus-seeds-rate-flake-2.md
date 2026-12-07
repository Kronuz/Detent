# consensus-seeds-rate-flake-2: journal

State: ready for review (round 2 at consensus:1b1eaa1)
Quest: .campaign/detent/quests/consensus-seeds-rate-flake-2.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 2 (resumed 2026-12-06): consensus main merged (consensus:4fe9931). Scripts in
/Users/kronuz/.scratch/detent/consensus-seeds-rate-flake-2/: build.sh [PATCH], runs.sh BUILD N
pass|gap [LO HI], flood.py IFACE [LO HI], boundary.py (rate at interval 150 ms, jitter 0).

## Next

1. Local boundary runs at head and base, commit, submit the round's jobs.

## Blocked on

Nothing.

## Round 2: the upper bound under load (lead's item 3)

Which bound: review probe 261202-191431-e3c68a printed every gap at 228bbaa; 2 of 40 plain runs
aborted on the upper bound by 1.1 and 1.3 ms: gaps 151.09 ms and 151.26 ms with the lag 1 ms
(A3's 1 of 50 in ead3f8 printed the same line, lag 1 ms). Cause: the gap is wait (interval +
jitter, up to 150 ms) plus how late the loop's timer fired. macOS coalesces timers: a 150 ms
wait fires up to about 1 ms late, while Lag samples 1 ms sleeps (their leeway is tiny) and floors
to whole ms, so `lagged` never carries that slack. A gap whose jitter is 50 ms (1 in 51) then
exceeds 150 ms + lag. Measured at head: the probe below reports slack up to 711-1008 us per run.
Fix (no bound loosened, D152): the slack is measured per gap. As each datagram is heard, a probe
steady_timer on the same loop is armed for interval + jitter; the source armed its wait before
(its speculative send's completion is queued before the reactor reads the datagram), and asio
fires expired timers earliest first, so the source sends no later than the probe fires. The
check is `gap >= 90ms && gap <= longest + slack[i - 1] + lagged`; the lower bound is unchanged.

## R2: the class, ports shared by concurrent runs

Class: every case's group port comes from run_port() (choose_interface, drops, processes and its
children, unavailable, forged, forged_rotating, rate, recovers, receive_errors, throws), a random
20000..39999 pick; two runs on one host (parallel ctest, or concurrent suites of several
quests) can pick the same one, and every listener on it then hears the other run. Option chosen:
none of the reviewer's three. run_port() now reserves the port: a socket bound to 127.0.0.1:0
takes the kernel's free ephemeral port and stays open until the process exits, so no other
process (or other call) is handed it; Seeds' receivers bind 239.192.168.1:port, so the held
socket neither conflicts nor hears anything; 58880 is skipped. Why not (a) a random cluster:
drops' counters (`received == 4`, `cluster == 1`) count every datagram on the port, so a private
cluster still leaves them exposed. Why not (b) RESOURCE_LOCK: it serializes one ctest, not the
concurrent suites of other quests on this host. (c) defers a real defect. The reservation fixes
the class in its one place and makes the comment at run_port() true.
Test: `processes` now holds 501 run ports and a child process holds 500 more at once; all 1001
distinct, none 58880 (at the old run_port(), 1001 random picks of 20000 collide with
probability 1 - e^-25).

## A1: failed runs

The last 60 failed consensus CI runs (`gh run list --status failure -L 60`, 2026-11-21 to
2026-12-02; logs of every failed job read, 116 seeds_rate executions among them): seeds_rate
failed in one, not ten. The others failed on consensus_mutants (32), rpc_host_fetch (16),
transport_groups_* (6 runs), install_request_*, driver_close and others; seeds_rate passed in each.

| Run | Branch, commit | Platform | Printed line | Bound failed |
|---|---|---|---|---|
| 46895584975 | quest/detent/consensus-stalled-peer-flake 0e740d0 | macos-arm64 | `rate: 21 datagrams in 1.5 s, 14 sent, the host's lag 13 ms`; `Assertion failed: (gap >= 90ms && gap <= 150ms + lagged) ... line 576` | the lower, 90 ms: 7 datagrams beyond the 14 sent sit between the source's, so some gap is under 90 ms; the upper bound cannot fail with more datagrams than sent and a 13 ms lag |

Also seen, not this quest's: run 45575862471 (main 6d710cb, macos-arm64) aborted
consensus_transport_seeds_forged with `local_endpoint: Bad file descriptor` after
`forged: 5 dials of the impostor, 1 of the genuine node, 5 failures, members 1`.

Cause: the rate case's raw listener counted every datagram to 239.192.168.1 on its port, from
any source. The port is `run_port()`, 20000 + random % 20000, private only by chance; ctest runs
the seeds cases in parallel, and in 46895584975 rate's 1.5 s window (14:41:11.52-13.09) overlapped
seeds_recovers (12.34-12.75) and seeds_receive_errors (12.75-13.81), each announcing every 50-70 ms
after a 3-datagram burst on its own random port, plus each process's choose_interface probe on
another. One of those on rate's port adds about 7 datagrams in 0.4 s: the 21 seen for 14 sent.
Reproduced at main: flood.py announces the rate case's cluster from another sender on every
port 20000-39999 while the case runs; 3 of 3 runs abort at line 576, e.g. `rate: 16 datagrams in
1.5 s, 14 sent, the host's lag 1 ms` (local, quiet light; the job is in the Evidence table).

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261202-070749-7f052c (fails without, at main 854507b: rate beside flood.py, 5 runs, expected to abort at line 576); table and cause above |
| A2 | 261202-070753-4d8865 (head 228bbaa beside flood.py, 10 runs: none fail, at least half print datagrams from other sources); 261202-070749-7f052c (the same at the fix's parent fails); 261202-070757-d0cba5 (fails without: mutant c752f19, interval/2 + jitter = 50-100 ms, plain rate 3 runs) |
| A3 | 261202-070803-4e2578 (50 rate runs beside 4 burners at head, strict) |
| A4 | 261202-070808-630ac0 (suite at 228bbaa); CI at the pushed head |

Local, before the jobs (quiet light, not evidence): main beside flood.py 3/3 abort at line 576
(`rate: 16 datagrams in 1.5 s, 14 sent, the host's lag 1 ms`); head 8/8 pass, 1-2 printed from
other sources where the flood reached the port in time (5 earlier head runs printed 0: the
flood's sweep of 20000 ports ran slower than 1.5 s under load, so foreign.sh now fails a trial
where fewer than half the runs heard the foreign source).

## Result

test/transport/seeds_test.cc rate(): the raw listener decodes each datagram and times only those
whose sender is this Seeds' (`seeds.sender()`); others are counted and printed ("N from other
sources"). Bounds unchanged: 90 ms exact below, 150 ms + lag above, burst and count as before.
docs/mechanisms/seeds.md's `rate` line states the case (it still named the old 100 ms slack).
Numbers pending the jobs.

## Rulings I made

- Filter by sender, not by a private port: `run_port()` stays random, since only rate's raw
  listener is unfiltered; every other case's Seeds already drops other-cluster datagrams, and
  a same-cluster foreign sender is a distinct seed key there. A sender filter is exact for any
  port collision, including two runs of the rate case itself (same cluster 'R').
- The foreign count is printed, not asserted: it is the environment's, not the source's.
- The quest's "10 of the last 60 failed runs" did not hold: the 60 failed runs' logs show one
  seeds_rate failure (46895584975); the table names it. Runs whose failed attempt was rerun
  green are not in `--status failure`, so earlier failures may be uncounted.

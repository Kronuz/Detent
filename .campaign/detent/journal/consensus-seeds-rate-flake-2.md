# consensus-seeds-rate-flake-2: journal

State: ready for review (A1 b0542b: 0 of 10 runs failed beside flood.py, each run heard 2-3 datagrams from other sources)
Quest: .campaign/detent/quests/consensus-seeds-rate-flake-2.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 2 (resumed 2026-12-06): consensus main merged (consensus:4fe9931); fix at
consensus:1b1eaa1, pushed. Scripts in /Users/kronuz/.scratch/detent/consensus-seeds-rate-flake-2/:
build.sh [PATCH] (a patched build goes to .scratch/build-<patch>, the file restored after),
runs.sh BUILD N pass|gap [LO HI] (gap: exits 1 only when a run aborted at the gap check and no
run failed otherwise, the R1 fix), procs.sh BUILD N pass|shared (the same for processes'
distinct-ports check), flood.py IFACE [LO HI], boundary.py, mutant.py REPO BASE NAME. Mutants at
1b1eaa1, kept by refs/mutants/seeds-rate-flake-2/*: half-interval consensus:91ecd84, late
consensus:c3c9658, random-port consensus:ca22764.

## Next

1. When the jobs finish: read each log whole, fill the Evidence rows, then the correctness
   review's re-check (`campaign accept ... --confirm R1=... R2=...` is the lead's).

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
| A1 | 261207-035706-b0542b (the same reproduction passes at head); 261206-223702-c24b88 (fails without, at main consensus:b2c59c5, which has no sender filter: rate beside flood.py on 20000-39999, exits 1 only if a run aborts at the gap check, R1); table and cause above |
| A2 | 261206-223702-c24b88 (the parent fails); 261206-223708-edce23 (head beside flood.py on its ephemeral ports: all pass, half hear it); 261206-223716-38662c (fails without: the bound at 4fe9931); 261206-223724-c9203c (the bound at head, 20 pass); 261206-223731-7f7ace (fails without: mutant half-interval); 261206-223737-2e0e68 (fails without: mutant late); 261206-223742-240217 (fails without: mutant random-port, R2); 261206-223747-9819e8 (processes at head, 10 pass) |
| A3 | 261207-034214-d2edd0 (50 rate runs beside 4 burners at head, light; strict runs 261206-223759-c157be and 261207-030651-b6660a passed every run but met the CPU speed limit) |
| A4 | 261206-223751-2c9b86 (suite at 1b1eaa1); CI at the pushed head |

Local, before the jobs (quiet light, not evidence): main beside flood.py 3/3 abort at line 576
(`rate: 16 datagrams in 1.5 s, 14 sent, the host's lag 1 ms`); head 8/8 pass, 1-2 printed from
other sources where the flood reached the port in time (5 earlier head runs printed 0: the
flood's sweep of 20000 ports ran slower than 1.5 s under load, so foreign.sh now fails a trial
where fewer than half the runs heard the foreign source).

Other jobs examined (round 1, at 228bbaa, superseded by 1b1eaa1's code): 261202-070749-7f052c
(vacuous, R1), 261202-070753-4d8865 (failed: one plain upper-bound abort, the round 2 cause),
261202-153715-fe8be4 (head beside flood.py, 10 pass), 261202-070757-d0cba5 (mutant at 228bbaa),
261202-070803-4e2578, 261202-180124-f81465 and 261202-192421-ead3f8 (A3, timeouts: the host's
CPU speed limit; ead3f8's one failure is the upper bound), 261202-070808-630ac0 (suite at
228bbaa). Review probes: 261202-191431-e3c68a (every gap printed: 2 of 40 plain runs over the
upper bound by 1.1 and 1.3 ms), 261202-071805-4bbfc2 (an 85 ms gap aborts 10 of 10),
261202-071810-72cdf2 (siblings beside floodK: 0 failed; a 20000-port sweep rarely lands in drops'
few-ms window, so it did not show the exposure; the round's random-port mutant does),
261202-102414-adc2e9 and 261202-105543-08091a (R1's vacuity).
Local at 1b1eaa1 (quiet light, not evidence): processes passes ("1001 run ports held at once by
two processes, all distinct"), drops and forged_rotating pass, rate 3 of 3 pass with "its
timers' slack up to 711-1008 us".

## Review findings (correctness, CHANGES at 228bbaa)

- R1 (fails-without vacuous): runs.sh `gap` exits 1 only when some run aborted at the gap check
  (rc 134 and `gap >= 90ms` in its log) and none failed otherwise, so a run that never reached
  the check reads as a pass of the base, i.e. the fails-without job fails. Resubmitted as
  261206-223702-c24b88 at main consensus:b2c59c5. The same rule carries every fails-without of
  this round (the bound, both mutants; procs.sh `shared` for R2).
- R2 (siblings): fixed for the class, see "R2: the class" above; test: processes' distinct-ports
  check, fails-without 261206-223742-240217 at mutant random-port, head 261206-223747-9819e8.
- R3 (CI red on macos-x86_64 at 228bbaa, groups fetch-alongside, also red on main): the lead's;
  CI runs again at the pushed 1b1eaa1.
- N1: folded into runs.sh and procs.sh (each names the assertion that fired).
- N2: the flood jobs run exclusive (c24b88, edce23).
- N3: not done: test/transport/seeds_mutants.py is outside this quest's file set; the round's
  mutants are made by mutant.py (scratch). Adding half-interval, late and random-port there is a
  one-line entry each for whoever owns that file.

## Result

consensus:228bbaa (round 1): rate's raw listener times only datagrams whose sender is this
Seeds'; others are counted and printed ("N from other sources").
consensus:1b1eaa1 (round 2), test/transport/seeds_test.cc: run_port() reserves the kernel's free
ephemeral port on 127.0.0.1 for the process's life (close-on-exec), never 58880; processes checks
1001 ports held by two processes are distinct; rate arms a probe timer for interval + jitter on
each heard datagram and bounds each gap by `longest + slack[i - 1] + lagged`, lower bound 90 ms
unchanged; it prints "its timers' slack up to N us". docs/mechanisms/seeds.md states the run port,
the processes check and the rate bound with its measured slack. Numbers pending the jobs.

## Rulings I made

- Round 1's ruling that `run_port()` could stay random did not hold (R2: drops' counters count
  every datagram on the port). Round 2 reserves the port (see "R2: the class"); rate keeps its
  sender filter, since what it times is this source's rate whatever else reaches the port.
- R2's option: a reserved port, none of the reviewer's three; the reasons are under "R2: the
  class". Its cost: one held descriptor per run port.
- The upper bound adds the probe's measured slack rather than a constant (D152); it adds nothing
  where timers fire on time (Linux's 50 us slack), and the late mutant (20 ms over) still aborts.
- The foreign count is printed, not asserted: it is the environment's, not the source's.
- The quest's "10 of the last 60 failed runs" did not hold: the 60 failed runs' logs show one
  seeds_rate failure (46895584975); the table names it. Runs whose failed attempt was rerun
  green are not in `--status failure`, so earlier failures may be uncounted.

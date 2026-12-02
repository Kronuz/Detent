# consensus-seeds-rate-flake-2: journal

State: ready for review
Quest: .campaign/detent/quests/consensus-seeds-rate-flake-2.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Fix written (rate's raw listener times only its own source's datagrams, by sender); building and
running the reproduction at head locally; then commit, jobs, push.

## Next

1. Commit the fix; submit A1 (main, fails-without), A2 (head, foreign source; mutant), A3, A4.

## Blocked on

Nothing.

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
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

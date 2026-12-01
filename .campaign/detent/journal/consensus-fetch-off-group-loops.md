# consensus-fetch-off-group-loops: journal

State: ready for review (A6 waits only on ci / macos-arm64 of CI run 46710631488; the lead cites ci:ci once green)
Quest: .campaign/detent/quests/consensus-fetch-off-group-loops.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Resumed by a fresh contributor (the previous one's context grew too large). Lead's three
problems, root-caused:

1. readmitted (0ea3f2 at d8bc4e6: call ended 5 = timed_out, Bulk links 1 then 1): the test
   admitted node 2 without a pin. Under the pins policy NodePins::admit drops a removed node's
   pin when none is given (node_pins.h admit: `entry.pin && (entry.removed || pin) && entry.pin
   != pin` resets it), so current() is false and no link of node 2 is ever reserved: every dial
   ends lost, the call waits to its deadline. The bulk loop's ordering was right. Fix
   consensus:4c9346f: admit_node(2, address, pin_of("two")); assertion unchanged. 0ea3f2 also
   showed flood 8 of 8 passing at the fix (f=3 counted the bulk-loops runs only; ctest prints
   no output for a pass, hence 7 lines).
2. A2 jobs e4fc6a/a6a162 ran nothing: `$(seq $N)` was expanded empty at submit (double quotes).
   Resubmitted with literal counts, in parts (exclusive caps at 10 minutes).
3. fetch_bench FAILED at main: the gap run kept 32 MiB undelivered across 4 groups, past each
   group's 8 MiB data_queue, so frames dropped, `uploaded == total` never held and the run
   waited out 60 s (61,245 ms). Not a check of main. consensus:ee1b665: 16 MiB in flight, reports
   what arrived and frames dropped, exits 1 only when a fetch is not exact.

Also found in CI run 46683141350 (94ee870): every job failed on bulk-loops readmitted only;
linux-tsan also failed fetch-stall: heartbeats' longest gap 1,290 ms of 1,006, host 2's
Control loop turned in 1,006 ms, 1,656 frames dropped, the fetch 15,999 ms. Cause: host 2's
Control link to node 1 is on group loop 0 (loop_of_node(1) = 0 with L = 2; splitmix slot 1385),
the uploader's loop; the stall no longer holds it, so it queued a 32 MiB burst every 200 ms for
the whole 16 s fetch, each burst a chain of 1 MiB frames, and a heartbeat post waits one frame
per live chain. consensus:a3871ee caps the stall test's uploads at 256 MiB (CI's case) as a
group's window bounds them; bound and plain fetch unchanged. A5: consensus:fb85b05.

d534ef at a3871ee: flood 8 of 8 ok; readmitted 8 of 8 failed, now with a new Bulk link (1, then
2) but the call ended 2 (cancel): call_of never consumed the response, so an answered echo
never finished and the lane cancelled it at its deadline (deadline_exceeded); the first call
too. So readmitted could never pass. consensus:fcc8f45: call_of consumes; readmitted prints the
first call's outcome. Jobs at a3871ee superseded and cancelled.

Pushed consensus:fcc8f45 (CI). Jobs at fcc8f45: 233c2e (flood x8, bulk-loops x8), mutants
2c73d9 remove-table-late, 3e2884 accept-by-node, fc262e remove-control-only, c28b09
bulk-on-group-loops (fetch-stall), TSan 899ef6, A2 exclusive after 233c2e: 62cc38 b848fb
c19e5c 5c13e4 effda0 (fetch 5x10), b64683 (fetch-stall x10); A3/A4 866573 (main 901b677 vs
fix, ABAB); campaign verify.

233c2e at fcc8f45: flood 8 of 8 ok ("node 2 answers after each of 12 drops"); readmitted 8 of
8 ok (first call 0, call after 0 on bulk loop 2, Bulk links 1 then 2). 3cda02 (a3871ee,
bulk-on-group-loops with the 256 MiB cap): fetch-stall fails, gap 3,023 ms of 1,001. CI run
46710631488 at fcc8f45.

## Next

1. Lead: `gh run view 46710631488 -R Kronuz/consensus` (macos-arm64 in progress; the other 8 jobs green); `gh run watch -i 120` if watching; cite `ci:ci` on A6.
2. Review.

## Blocked on

Nothing (links.h and CMakeLists.txt named to the lead, msg-520 and msg-523; the brief still
lists them outside the file set).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | `docs/mechanisms/host-transport.md`: "Bulk loops: what a kernel wait on a bulk send can hold" |
| A2 | A2 at fcc8f45 (exclusive): rpc_host fetch 5 x 10 runs 261201-100600-62cc38, 261201-100601-b848fb, 261201-100603-c19e5c, 261201-100606-5c13e4, 261201-100608-effda0 all ok (50 of 50), heartbeats' gaps ~102-104 ms; fetch-stall x10 261201-100610-b64683 ok (record held 3,000 ms in SSL_write, longest gap 107 ms of 1,001); bulk-loops and flood x8 261201-100529-233c2e ok (8 of 8 each); TSan 261201-100541-899ef6: transport 37 of 37, fetch-stall x3 longest gaps 106-109 ms of 1,001. Fails without: stall test at main 901b677 (A1: 3,042-3,053 ms of 1,001, 261201-065253-375dba) and at the bulk-on-group-loops mutant 261201-100539-c28b09 (gap 3,027 ms of 1,002, exit 8), 261201-095807-3cda02 (a3871ee, 3,023 ms of 1,001); bulk-loops mutants each fail: 261201-100531-2c73d9 remove-table-late, 261201-100534-3e2884 accept-by-node, 261201-100536-fc262e remove-control-only. Earlier: 261201-072623-5361bc, 261201-072647-56ff75 at f61f136 |
| A3 | 261201-100612-866573, exclusive ABAB, main 901b677 vs fix fcc8f45 (test/transport/fetch_bench.cc): without a send stall this host shows no gap difference (p99 13.5-16.8 ms in both arms, max <= 16.8 ms; the half election timeout is 500 ms); a 16 MiB fetch beside 256 MiB of uploads takes 767-827 ms at main, 689-706 ms at the fix. The heartbeat difference shows only under a send stall (A2: 3,042-3,053 ms at main in A1, 105-109 ms at the fix) |
| A4 | 261201-100612-866573: fetch rate, 16 MiB median 269 MB/s main vs 257 fix; 48 MiB 260 vs 264; both within the arms' own spread, so throughput is unchanged within noise |
| A5 | [artifact] docs consensus:fb85b05 (docs/mechanisms/, where fetch replies run and why heartbeats never wait behind them) |
| A6 | CI run 46710631488 at consensus:fcc8f45: linux-x86_64-gcc, linux-x86_64-clang, linux-arm64-gcc, linux-tsan, linux-asan-ubsan, macos-x86_64, freebsd-x86_64 green; ci / macos-arm64 in progress (an earlier attempt was cancelled with no runner assigned); `ci:ci` to cite once green |

A1 measurement (main 901b677, before the fix): 261201-065253-375dba (main 901b677, rpc_host fetch under sendstall: one >=16 KB send sleeps 3,000 ms, 4 runs): 4 of 4 fail; heartbeats' longest gap 3,051, 3,042, 3,048, 3,053 ms of 1,001 allowed; the Bulk sends (338 MiB) and the Control heartbeats come from one thread (host 2's loop_of_node(1)), and each long gap starts 6 ms before the 3,024 ms Bulk send; host 2's link loop's longest turn 3,026-3,037 ms; the reply built in 9-10 ms (not the reader). 261201-065257-15584f (no stall, 4 runs): 4 of 4 pass, gaps 106-113 ms, link loops' longest turn 3-10 ms (the job itself is invalid: CPU speed limit 92%, exit 124 after the runs). 261201-064415-252fc3 (10 runs beside 6 burners): 10 of 10 pass, gaps 103-120 ms. 261201-064413-899973 cancelled. CI's cause: consensus-macos-x86-loop-kernel-wait's spindump (`__sendto < BIO_write < SSL_write < Connection::flush`, sosend M_WAIT) and CI job 142340140930: host 2's link loop 8,709 ms without turning, gap 9,084 ms

## Result

Fetch replies are built and written on a dedicated bulk loop per host (`HostTransport(loops, bulk, ...)`), off the group loops that carry heartbeats and Control. At main a stalled Bulk send (SSL_write in the kernel) on host 2's group loop delayed heartbeats by the full stall (3,042-3,053 ms, A1); at the fix the same stall leaves the longest gap at 105-109 ms (A2). Without a stall the host shows no heartbeat gap difference and fetch throughput is unchanged within noise (A3, A4). Docs: consensus:fb85b05. Code: consensus:fcc8f45 (pushed). Also fixed in the file set: remove_node closes the call table at once (Rulings).

For the reviewer: the stall test's uploads are capped at 256 MiB (consensus:a3871ee) after a TSan CI failure (1,290 ms gap of 1,006, run 46683141350) caused by the test's own uploader on the group loop (host 2's Control link shares loop 0 with it, and the stall no longer holds it). The bound is unchanged and the mutant still fails (261201-095807-3cda02: 3,023 ms of 1,001; at fcc8f45 261201-100539-c28b09: 3,027 ms of 1,002). Brief's "main changed 3 files" asks for merge-main before landing.

## Messages

- msg-1 (lead, D173; answered, nothing open): built as ruled: `HostTransport(loops, bulk, ...)`, B >= 1, empty refused;
  benches widened as named; A2's stall test is `rpc_host_test fetch-stall` with
  `--fails-without` at mutant bulk-on-group-loops.

## Rulings I made

- remove_node's bulk half closes the call table at once (close_rpc) instead of at the aborted
  link's end: with the half posted, a call queued behind it otherwise took the stale link.
  Class: transitions whose effect on the bulk loop is posted while a link they abort ends
  later. remove_node is the only one (admit_node's route only adds; reload, stop and drain post
  to every loop as on main, and abort on the loop that holds the link). Test: bulk-loops
  readmitted; control: mutant remove-table-late.
- A3/A4 run test/transport/fetch_bench.cc, which uses only rpc_hosts.h's common API, built
  against main through fetch_bench.cmake with CONSENSUS_FETCH_BENCH (no edit at main).

- The stall test's kernel wait is a TLS message callback on host 2's context that sleeps 3 s in
  the first >=16 KB record's header callback after the fetch is asked: inside `SSL_write`, on the
  thread of the loop that writes it, one frame above the BIO's `send`. Portable (Linux, macOS,
  sanitizers) and no hook in the library; the DYLD interposer stays a probe.
- `--fails-without` runs at the `bulk-on-group-loops` mutant (bulk_loop_of_node returns
  loop_of_node: Bulk back on the group loop, main's placement), since the test cannot compile at
  main (the constructor changed). The A1 sendstall jobs show main itself fails the same way.
- Test harnesses (rpc_hosts.h, groups_test, admission_nodes_test) and benches run one bulk loop
  per host; `Host::at(peer)` in rpc_hosts.h runs on the bulk loop (calls), `control(peer)` on the
  Control loop (admit_node, remove_node).
- readmitted admits node 2 at its pin (consensus:4c9346f) and call_of consumes its response
  (consensus:fcc8f45): the test's setup, not the remove_node fix, made it fail; the assertion is unchanged and remove-table-late still must
  fail it.
- fetch-stall stops its uploads at 256 MiB (consensus:a3871ee): an open-loop uploader that the
  stall no longer holds outruns TSan on host 2's Control loop. The plain `fetch` case keeps its
  unbounded uploads and D152 thresholds.
- fetch_bench reports and exits 1 only on an inexact fetch; uploads paced to 16 MiB in flight.

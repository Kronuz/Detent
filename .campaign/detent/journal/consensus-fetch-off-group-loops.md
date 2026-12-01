# consensus-fetch-off-group-loops: journal

State: working
Quest: .campaign/detent/quests/consensus-fetch-off-group-loops.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

D173 (lead, design lens) passed the design (consensus:e8dec2c). Implementation at
consensus:7731ae4: `HostTransport(loops, bulk, ...)`, B >= 1; Bulk link, call table, fetch reader
and reply on `bulk_loop_of_node(node)`; accept reads the hello on loop 0, then moves to the lane's
Links (`Links::owner(node, lane)`); `remove_node` posts `Links::unroute` + `fail` to the bulk loop
(shared pins untouched). Harnesses and benches give each host a bulk loop. Build job
261201-071919-cfa34b.

Files outside the set, named to the lead: include/consensus/transport/links.h (msg-520: the accept
row of D173's table needs it), CMakeLists.txt (msg-523: the `fetch-stall` ctest entry).

## Next

1. Build (261201-071919-cfa34b); then the transport suites (rpc_host, groups, admission_nodes,
   hello, links, idle) as one light job; netlab node and flow_bench builds.
2. Events-table tests (values: which loop ran it, what a call ends with): remove_node during an
   in-flight fetch, a Bulk link ending with calls outstanding, stop()/drain() with a bulk loop
   mid-send, admit_node route posted, accept moves by lane.
3. A2: rpc_host_fetch 50/50 exclusive at the fix; fetch-stall at the fix and --fails-without at
   the bulk-on-group-loops mutant (rpc_mutants.py). TSan of test/transport, light.
4. A3/A4 exclusive before (main 901b677) / after; A5 docs (host-transport.md, rpc-lane.md); A6 CI.

## Blocked on

Nothing (links.h and CMakeLists.txt named, msg-520 and msg-523; push held until they are in the
file set).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261201-065253-375dba (main 901b677, rpc_host fetch under sendstall: one >=16 KB send sleeps 3,000 ms, 4 runs): 4 of 4 fail; heartbeats' longest gap 3,051, 3,042, 3,048, 3,053 ms of 1,001 allowed; the Bulk sends (338 MiB) and the Control heartbeats come from one thread (host 2's loop_of_node(1)), and each long gap starts 6 ms before the 3,024 ms Bulk send; host 2's link loop's longest turn 3,026-3,037 ms; the reply built in 9-10 ms (not the reader). 261201-065257-15584f (no stall, 4 runs): 4 of 4 pass, gaps 106-113 ms, link loops' longest turn 3-10 ms (the job itself is invalid: CPU speed limit 92%, exit 124 after the runs). 261201-064415-252fc3 (10 runs beside 6 burners): 10 of 10 pass, gaps 103-120 ms. 261201-064413-899973 cancelled. CI's cause: consensus-macos-x86-loop-kernel-wait's spindump (`__sendto < BIO_write < SSL_write < Connection::flush`, sosend M_WAIT) and CI job 142340140930: host 2's link loop 8,709 ms without turning, gap 9,084 ms |
| A2 | |
| A3 | |
| A4 | |
| A5 | |
| A6 | |

## Result

<When ready for review.>

## Rulings I made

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

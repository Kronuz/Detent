# consensus-fetch-off-group-loops: journal

State: waiting on jobs 261201-073458-56096a 261201-074059-0ea3f2 261201-074115-e3d8f3 261201-074120-e7a0f5 261201-074124-3d3354 261201-074129-6a9d66 261201-074155-e4fc6a 261201-074201-a6a162 261201-074423-48a1ac
Quest: .campaign/detent/quests/consensus-fetch-off-group-loops.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

D173 implemented: consensus:7731ae4 (bulk loops), consensus:292fe64 (fetch-stall registered, docs),
consensus:f61f136 (bulk-loops: the Events table as values), consensus:88a361c (docs, CHANGELOG),
consensus:936fd09 + consensus:d8bc4e6 (readmitted: remove_node closes the Bulk call table at
once), consensus:94ee870 (test/transport/fetch_bench.cc for A3/A4, builds at main too).

Found at consensus:88a361c: admission_nodes flood failed 8 of 8 (261201-073455-39fbcd: "node 2
answers after each of 12 drops" FAILED, echoes ending in under 25 ms). Cause, by reading: the
bulk half of remove_node is posted, so admit's route and the next call reach the bulk loop before
the aborted Bulk link ends, and the call takes the stale link. readmitted reproduces it
deterministically (bulk loop held 200 ms): before the fix (consensus:936fd09, 261201-073959-db2dba)
it fails 3 of 3, the call ending connection_aborted (4) with no new Bulk link (1, then 1).
261201-074059-0ea3f2 runs flood x8 and bulk-loops x3 at the fix. Pushed consensus:94ee870; CI run
46683141350.

## Next

1. Read: 261201-074059-0ea3f2 (flood and
   bulk-loops at the fix), 261201-073458-56096a (flood x8 at main 901b677), the four mutants
   (e3d8f3 remove-table-late, e7a0f5 accept-by-node, 3d3354 remove-control-only, 6a9d66
   bulk-on-group-loops at fetch-stall), A2 exclusive (e4fc6a fetch x50, a6a162 fetch-stall x10),
   fetch_bench smoke 48a1ac.
2. A3/A4 exclusive with fetch_bench: main, fix, main, fix in one job (--ref MAIN=901b677).
3. Full transport suite + groups TSan at the head; push; A6 CI.

## Blocked on

Nothing (links.h and CMakeLists.txt named to the lead, msg-520 and msg-523; the brief still
lists them outside the file set).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261201-065253-375dba (main 901b677, rpc_host fetch under sendstall: one >=16 KB send sleeps 3,000 ms, 4 runs): 4 of 4 fail; heartbeats' longest gap 3,051, 3,042, 3,048, 3,053 ms of 1,001 allowed; the Bulk sends (338 MiB) and the Control heartbeats come from one thread (host 2's loop_of_node(1)), and each long gap starts 6 ms before the 3,024 ms Bulk send; host 2's link loop's longest turn 3,026-3,037 ms; the reply built in 9-10 ms (not the reader). 261201-065257-15584f (no stall, 4 runs): 4 of 4 pass, gaps 106-113 ms, link loops' longest turn 3-10 ms (the job itself is invalid: CPU speed limit 92%, exit 124 after the runs). 261201-064415-252fc3 (10 runs beside 6 burners): 10 of 10 pass, gaps 103-120 ms. 261201-064413-899973 cancelled. CI's cause: consensus-macos-x86-loop-kernel-wait's spindump (`__sendto < BIO_write < SSL_write < Connection::flush`, sosend M_WAIT) and CI job 142340140930: host 2's link loop 8,709 ms without turning, gap 9,084 ms |
| A2 | at consensus:f61f136, 261201-072623-5361bc: bulk-loops and fetch-stall 3 of 3 each; fetch-stall: one record held 3,000 ms in SSL_write on host 2's bulk loop (2), heartbeats' longest gap 105-106 ms of 1,001-1,003; the fetch 4,192-4,202 ms. TSan 261201-072647-56ff75: 37 of 37 (rpc_host incl. fetch, fetch-stall, bulk-loops; admission_nodes; links; hello; connection). Transport suite 261201-072241-b177db: 88 of 89, admission_nodes_flood failed (see Doing) |
| A3 | |
| A4 | |
| A5 | |
| A6 | CI run 46683141350 at consensus:94ee870 (queued) |

## Result

<When ready for review.>

## Messages

- msg-1 (lead, D173): built as ruled: `HostTransport(loops, bulk, ...)`, B >= 1, empty refused;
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

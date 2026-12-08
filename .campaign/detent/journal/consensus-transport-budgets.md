# consensus-transport-budgets: journal

State: waiting on CI at consensus:dacab03 (run 48070873025: macos-arm64 rerun, GitHub cancelled it unrun); every criterion met, correctness accepted at dacab03
Quest: .campaign/detent/quests/consensus-transport-budgets.md (the lead's; never edit it)

## Doing

Round 1 at consensus:1f3f228 (99016dc budgets and send bound, 775a356 FetchFile and charged
replies plus fuzzer op 5, d6bcabf docs and CHANGELOG, 4da1ebf bench/gap_drops.sh, 06369d0 and
1f3f228 compile fixes: clang refuses one `auto` deducing two types). Iteration 4bed1b at 1f3f228:
build all + flow_bench, the new cases pass, gap 2 MiB rows x3 per lane drop 0.

Failed iterations, read whole: 8bf25d (rpc_host_test.cc:1511 auto deduced two types, fixed in
06369d0); 7c7c2b (gap_drops.sh ran with no build: exit 127); aaf3fe and d9d300 (`cmake --build -k 0`
is not cmake's flag, so nothing rebuilt; rpc_host tests "Not Run"); ebcaf2 (flow_bench.cc:789 same
auto error, fixed in 1f3f228; its 11 tests passed).

## Next

0. Session 2 (resumed after the previous contributor stopped). CI run 48049955908 at 1f3f228:
   macos-x86_64 groups fetch-alongside-consensus and -leader-sync each 15 of 16 exact, one fetch
   "Resource temporarily unavailable". Cause (R9): node 1's second fetch of a round waits on its
   lane for the 1 MiB `calling` pool the first holds whole; a machine-wide stall (both processes
   failed within 0.3 s of wall time, 12:25:03.76 and 12:25:04.03 on the runner; journal operations of
   2.9-6.0 s; rpc-lane.md's CI shape, a sendto held 5.2 s on macos-15-intel) ended the Bulk links
   (links established 6/5/5 against 4/3/3 in passing runs, probe 261208-044821-72e696: three
   links re-established, 0 Control links gone). The sent fetch ended connection_aborted at
   both ends (1 and 1) and was asked again; the waiting one ended not_processed at node 1 (its
   server counted 0 aborted), reported try_again, never asked again. Not the new `overloaded`:
   node 3 serves 2 x 8 MiB a round of its 64 MiB pool (probe 72e696: high water 16 MiB on nodes 2
   and 3 over 12 passing runs at 1f3f228). ask()'s done is unchanged from main
   83cb64e: pre-existing, exposed by the stall. Fix consensus:dacab03 (adds no mechanism: one
   predicate in ask()'s done; the review has not seen it, the lead decides whether it goes back).

1. Round 2 at consensus:dacab03, read whole: 4970ac passed (fetch-waiting: dead 1, asked again 2,
   reads 2 and 1, both exact; fetch-alongside both x3 pass); 970818 at mutant
   fetch-waiting-not-asked-again consensus:2172c05 fails as CI did (asked again 1, second read 0
   times, "Resource temporarily unavailable"); e81f7a passed (budgets, post-bound, fetch-budget,
   fetch, stress x10); 4c87ca at fetch-uncharged consensus:14ea5a9 fails (256 read, 0
   overloaded). Remaining: A2 rerun 41ad63, A8 rerun ac03b0, A3 tagged ffa3b8 (164d83 carried no
   criterion), CI run 48070873025.
2. R9 changes ask()'s done, code the correctness review saw; it adds no mechanism (one predicate).
   The lead decides whether it goes back to the reviewer.

## Blocked on

Nothing.

## Messages

- msg-932 (mine to the lead): answered by the lead. The file set now holds CMakeLists.txt,
  fuzz/rpc_fuzz.cc and fuzz/rpc_fuzz.sh, and the quest has A7 and A8 (Detent:c218899a). CMakeLists.txt
  carries only the new ctest entries (groups `budgets`, `post-bound`; `bulk_loops_stress`); A7 and
  A8 are taken in this quest.

## Evidence

At consensus:1f3f228 (pending until the jobs end). Mutants from test/transport/mutant_commit.py
at 1f3f228: payload-budgets consensus:9210404, post-unbounded consensus:1ae992f, fetch-uncharged
consensus:c193098.

| Criterion | Evidence |
|---|---|
| A1 | 261208-053011-e81f7a (groups_budgets at dacab03) |
| A2 | 261208-053808-41ad63 (rerun of 113cd9 at dacab03, base 83cb64e: leader dropped 20 before, 0 after) |
| A3 | 261208-064053-a8ec8a (groups_budgets at dacab03); 261208-063607-4d78ea (fails-without at payload-budgets consensus:c23085d, with --build; ffa3b8 and 164d83 failed the same way but built inside the command, so the tool does not count them) |
| A4 | 261208-053011-e81f7a (groups_post-bound); 261208-032709-8b5305 fails-without at post-unbounded |
| A5 | 261208-053011-e81f7a (bulk_loops_stress x10, release); TSan in CI |
| A6 | CI at dacab03 (run 48070873025; macos-arm64 rerun after GitHub cancelled it unrun); R9's test 261208-053005-4970ac; fails without: 261208-053008-970818 |
| A7 | 261208-053011-e81f7a (rpc_host fetch-budget); fails without: 261208-053015-4c87ca (and 21dae9 at 1f3f228) |
| A8 | 261208-053808-ac03b0 (rerun of 0ab474 at dacab03: 0 crashes; refusal close 1, reserved_ 17, ++slots_ 141) |

Also examined: 261208-054257-57d5b7, the correctness reviewer's first re-ask probe at dacab03, failed
only on the probe's own deadline assumption; its rerun 261208-061147-72480f passed 18 of 18 (round 2,
APPROVE).

## Result

<pending>

## Rulings I made

- R9 A fetch's connection ends under it whether its Call left (connection_aborted) or still
  waited on the lane for `calling` credit when the lane closed (not_processed with
  `peer.lane` gone and the host not draining); a drain's refusal keeps the lane and still ends
  try_again, and an ask past its one retry or deadline ends connection_aborted, as rpc-lane.md's
  table says. The test is rpc_host_test fetch-waiting, in `fetch`'s ctest case (fetch_ends), with
  mutant fetch-waiting-not-asked-again; groups_test is unchanged (D152).

- R1 Default sizing: the lead's "N x (rpc_bytes + header)" read as N x the largest data frame a
  node of default limits sends, `data_frame_bound() = frame_header + control_frame_bound(Limits{})`
  (25 + 108 + 32 x 256 + 2 MiB = 2,105,477 B). An append carrying rpc_bytes of entries also carries
  its codec (108 B plus 32 per entry), so rpc_bytes + 25 would hold one full append and not two.
  window = 2 x 2,105,477 = 4,210,954 B, data_queue = 8,421,908 B. An rpc_bytes frame (2 MiB + 25)
  fits wherever the largest does; A1's test sends the largest.
- R2 "Wire bytes" are the transport's frames whole (header included), as main's enqueue, feed,
  credit and receive bound already counted them: only the defaults were sized in payload. The
  connection's 4-byte length prefix and TLS records are the connection's own and stay uncounted
  at both ends, so credit stays symmetric.
- R3 F1's bound (A4) covers every post between loops, Control too (one shape): per group and
  connection, the same rule as the connection's queues (data_queue bytes, one frame when none is
  held; control_queue frames), counted on the group loop when it sends, released when the
  connection's loop queued the post (a post back, as the receive bound's grant). It so never drops
  a frame the connection's queue would have taken from the same post. A frame dropped there counts
  in the group loop's `dropped`.
- R5 A7 needs the size before the read, so `FetchReader` returns `FetchFile{size, read}`
  (fetch.h) for HostTransport and Peers alike (one shape; Detent is greenfield, and no caller
  outside consensus builds a FetchReader: Xapiand/src has none). `in_memory(bytes)` wraps bytes;
  the tests' readers go through `bytes_reader` (rpc_hosts.h, groups_test.cc), which builds the
  bytes at lookup as before, so their timing (sleeps, SIGSTOP in the reader) is unchanged. A read
  whose size differs from the file's answers handler_failed. `overloaded` maps to
  resource_unavailable_try_again at the fetcher (it was io_error, which reads as a failed reader).
- R6 groups_test fetch-alongside set `serving_bytes` to its 1 MiB budget beside 8 MiB replies;
  with replies charged that would answer `overloaded`. It now sizes `serving_bytes` to the replies
  a node serves at once (8 x 8 MiB: `fetches` 4 from each of two peers); outgoing and calling stay
  1 MiB, and every check is unchanged (D152).
- R7 A8's "A4's bound" read as the bound that closed security F1 in rpc.h (consensus:9bbd632: an
  ended served call keeps its slot until its last small frame goes, line `++slots_;`). The refusal
  close is `the peer does not read its refusals`, the outgoing wait `reserved_ += c.reserved = size;`.
  Counted by `fuzz/rpc_coverage.sh` over the run's corpus, plus a grep of its rpc.txt for
  `++slots_;` (rpc_coverage.sh is outside the file set). Lead confirmed: A8 now names rpc.h's
  per-lane bound (`++slots_`, security F1), Detent:de1f5589.
- R8 The fuzzer's op 5 toggles reading (op = byte % 6); every checked-in corpus record uses ops
  0-4, so the replay corpus keeps its meaning.
- R4 flow_bench gap's top_up keeps per group its window's frames and one more undelivered (it
  checks the data queue admits that) instead of a total over four groups, and "leader dropped"
  sums every loop of node 1 (main's summed the group loops only, missing the bulk loop's).

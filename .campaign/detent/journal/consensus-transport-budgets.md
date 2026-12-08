# consensus-transport-budgets: journal

State: working
Quest: .campaign/detent/quests/consensus-transport-budgets.md (the lead's; never edit it)

## Doing

Round 1 code for A1-A8 at consensus:4da1ebf (99016dc budgets and send bound, 775a356 FetchFile
and charged replies plus fuzzer op 5, d6bcabf docs and CHANGELOG, 4da1ebf bench/gap_drops.sh).
Iteration jobs: 261208-024929-8bf25d (build all, new and neighbouring cases), 261208-025050-7c7c2b
(A2 smoke: main vs head, 2 runs). 261208-024243-d3e4af cancelled (superseded).

## Next

1. Read 8bf25d and 7c7c2b; fix what fails.
2. Round evidence: State "ready for review"; `campaign verify --for A1`; fails-without at mutants
   payload-budgets (A3, groups budgets), post-unbounded (A4, groups post-bound), fetch-uncharged
   (A7, rpc_host fetch-budget); A2 strict job (gap_drops.sh, 12 runs, --ref base=83cb64e); A5
   release runs of bulk_loops_stress (10 x 300 rounds); A8 light fuzz job (rpc_fuzz.sh 1200, then
   rpc_coverage.sh and the `++slots_;` line); push for A6.

## Blocked on

Nothing.

## Messages

- msg-932 (mine to the lead): answered by the lead. The file set now holds CMakeLists.txt,
  fuzz/rpc_fuzz.cc and fuzz/rpc_fuzz.sh, and the quest has A7 and A8 (Detent:c218899a). CMakeLists.txt
  carries only the new ctest entries (groups `budgets`, `post-bound`; `bulk_loops_stress`); A7 and
  A8 are taken in this quest.

## Evidence

| Criterion | Evidence |
|---|---|
| A1-A8 | none yet |

## Result

<pending>

## Rulings I made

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
  `++slots_;` (rpc_coverage.sh is outside the file set). Lead: say if A4 meant another bound.
- R8 The fuzzer's op 5 toggles reading (op = byte % 6); every checked-in corpus record uses ops
  0-4, so the replay corpus keeps its meaning.
- R4 flow_bench gap's top_up keeps per group its window's frames and one more undelivered (it
  checks the data queue admits that) instead of a total over four groups, and "leader dropped"
  sums every loop of node 1 (main's summed the group loops only, missing the bulk loop's).

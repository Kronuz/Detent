# consensus-transport-budgets: journal

State: working
Quest: .campaign/detent/quests/consensus-transport-budgets.md (the lead's; never edit it)

## Doing

Round 1 code for A1-A5 at consensus:99016dc; iteration job 261208-024243-d3e4af (build, budgets,
post-bound, stress and neighbours). Next: A7 (fetch replies in the serving budget) and A8 (fuzzer
non-reading peer), then the round's evidence.

## Next

1. Read job 261208-024243-d3e4af; fix what fails.
2. A7: serve_fetch charges a reply's size to `serving_` before reading; `overloaded` when it does
   not fit; over `fetch_bytes` refused before reading; test with a non-reading peer and 256 fetches;
   mutant charging only queued frames.
3. A8: rpc_fuzz op that skips draining `next()`; coverage counters for the refusal close, a
   `reserved_` wait and A4's bound; 20-minute run.
4. Docs: host-transport.md (budgets in wire frames, the send bound, Tables, Checks rows),
   rpc-lane.md (A7); CHANGELOG.
5. Round evidence: suite (A1), A3/A4 fails-without at mutants payload-budgets and post-unbounded,
   A2 strict A/B job, A5 release runs, push for A6.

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
- R4 flow_bench gap's top_up keeps per group its window's frames and one more undelivered (it
  checks the data queue admits that) instead of a total over four groups, and "leader dropped"
  sums every loop of node 1 (main's summed the group loops only, missing the bulk loop's).

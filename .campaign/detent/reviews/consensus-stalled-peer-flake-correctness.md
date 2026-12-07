# consensus-stalled-peer-flake review: correctness

Commit: consensus:0e740d0ac3dd1cfbcc27438034172aedd4e2dfb9 (fix consensus:d726a50)
Verdict: APPROVE
Date: 2026-12-02

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261202-050530-cbe6bb (suite at 0e740d0): 201 of 201 pass; stalled-peer passes in 10.36 s.
- 261202-050522-8acb49 (stalled-peer 3x at 0e740d0): 3 of 3 pass in 10.38-10.41 s. Each run
  prints "send ... held 6000 ms yes (its loop 2, node 2's bulk loop 2); the stopped calls all ok".
- 261202-050525-3e5ba0 (control stalled-peer-default-dead, consensus:466a1a3, 15 s line deleted):
  fails as it should, and fails for the documented reason. It prints CI's line ("the stopped
  calls NOT ok; pools freed: yes FAILED") in 11.06 s. All four held calls end with outcome 4
  (connection_aborted) at 10,010-10,015 ms. Host 2 counts dead 1 and host 1 counts failed 2.
- CI 46887534487 at d726a50 (the TEMPORARY 30-loop CMakeLists): macos-x86_64 passes 227 of 227.
  That includes 31 stalled-peer runs, 10.50-15.78 s each. This satisfies A2. linux-tsan failed
  bulk-loops; see F1.

## What I checked myself

Scripts are under `.scratch/detent/review-consensus-stalled-peer-flake-correctness/`.

- P1 `p1-no-queue-cap.sh`, job 261202-051418-31bdc7, at rpc_mutants.py `rpc-no-queue-cap` over
  the head (c026830). It passes. The edited case still kills A3's control for A3's reason: "the
  echo to host 3 took 9432 ms, after host 2 resumed", while every other check holds.
- P2 `p2-head-parallel.sh`, job 261202-051421-d37888, at the head. It ran 4 concurrent copies for
  3 rounds: 12 of 12 pass in 11 s each, and the hold fired on node 2's bulk loop every time.
- P3 `p3-stop-mid-send-tsan.sh`, a macOS TSan build running bulk-loops 4 at a time, 24 runs per
  commit. Job 261202-055203-0f31d0 at main (854507b): 0 of 24 failed. Job 261202-055151-86503d
  at the head: 0 of 24 failed. stop-mid-send drained 1,505-1,521 ms after stop() and its fetch
  ended connection_aborted in every run.
- Identity checks. The `SendStall` struct, `stop_mid_send()` and `bulk_loops()` are byte-identical
  at main and the head. `git diff main 0e740d0` touches only rpc_host_test.cc
  (`stalled_peer()` and its header comment) and host-connection.md. No `include/`,
  `CMakeLists.txt` or `rpc_hosts.h` change.
- CI logs. Four failures of the old case are all ~10 s with the same line: 45575862471 (11.14 s),
  45585508335 (9.87 s), and 46809477108 twice (10.12 s, 10.43 s). None of them carries the
  f441e0b diagnostics. I also surveyed the failed jobs of the 10 most recent failed consensus CI
  runs for stop-mid-send.

Answers to the lead's questions:

1. Precondition, not loosening (D152). The case's subject is A3: the queue cap lets a call to
   another peer go on. No check was dropped, and `send_held` was added. A 5 s kernel hold ending
   Bulk is the transport's designed answer to a silent peer. host-transport.md (Bulk loops) puts
   bulk sends on their own loop so that such a hold stops Bulk, not consensus. fetch-dead already
   asserts a held Bulk loop past dead_after ending the link dead, with values. A keepalive on the
   blocked Bulk stream is impossible mid-SSL_write. Taking liveness from Control would let a
   wedged Bulk loop live forever. Whether macOS x86 deserves a longer default is the owner's call
   (N1).
2. Partly. The case that holds 6 s under a 15 s dead_after is deterministic and checked by value:
   it fired, it ran on node 2's bulk loop, all calls ok, the pools freed (8acb49, P2). The hold
   past dead_after is not its own suite case. It is checked through the control's failure (3e5ba0
   shows the values above) and by existing cases: fetch-dead (held loop ends the link dead) and
   bulk-loops (a call on a Bulk link that ends gets connection_aborted). That is enough for this
   quest (N2).
3. The cause is supported. The forced 5.2 s hold reproduces CI's line and its ~10 s duration, and
   the control reproduces it at 11.06 s. A silent host 2 would fail at ~5.1 s, so the timing rules
   that path out. Which side held after the resume is inferred, not observed (N3), and the fix
   covers both sides.
4. Yes. The four TEMPORARY commits touch only CMakeLists.txt. f654c53 reverts them, and
   `git diff main 0e740d0 -- CMakeLists.txt` is empty.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | no | gap | CI 46887534487 linux-tsan failed `bulk-loops` at stop-mid-send: "the fetch ended bytes", drained 1583 ms after stop(). This is pre-existing, not this quest's. Everything the bulk-loops process runs is byte-identical at main and the head: SendStall, stop_mid_send, product headers, CMake. SendStall's statics are per-process, and each ctest case is its own process. In that CI log, stalled-peer (#157) finished before bulk-loops (#163) started. The failure does not reproduce locally at either commit: 0 of 24 at each under macOS TSan. It has not been seen in the surveyed CI history. Likely a stop-mid-send race: after the 1.5 s held record, host 1 reads the rest of the 4 MiB reply before host 2's stop() aborts the connection. Linux's larger loopback buffers make that plausible. | CI log job 143482536099; P3 jobs 0f31d0 (main), 86503d (head); test/transport/rpc_host_test.cc:1732-1763 | Lead: file a stop-mid-send flake quest (Linux TSan). A3 needs green CI at the landing commit, so push the head and rerun. |
| F2 | no | gap | rpc-lane.md:213, the `stalled-peer` row, still describes the case without the 6 s send hold and the 15 s dead_after. Its controls column lacks `stalled-peer-default-dead`. The file is now in the quest's set. | docs/mechanisms/rpc-lane.md:213 | Add: "once host 2 resumes, host 1's send is held 6 s against a 15 s dead_after and the calls end ok". Add the control `stalled-peer-default-dead` to the last column. |
| F3 | no | nit | The control `stalled-peer-default-dead` exists only as a local hand-made ref, refs/mutants/stalled-peer-default-dead (consensus:466a1a3, not on origin). It is not in rpc_mutants.py, where the other rpc_host_test controls live, so nobody else can regenerate it from the tree. | `git ls-remote origin 'refs/mutants/*'` | Add it to rpc_mutants.py as a `(test file, search, "")` edit if the lead widens the set; otherwise keep the job record as its proof. |

Non-blocking notes:

- N1 (owner's call, options): In production, a kernel send hold of 5 s or more on a macOS x86
  bulk loop ends Bulk and aborts in-flight calls (connection_aborted), while fetches are asked
  again. The options are:
  1. Keep this behavior, as designed and documented.
  2. Give Bulk a longer default dead_after than Control.
  3. Have Bulk read liveness from Control, which needs a separate wedge bound.

  Keeping it is reasonable.
- N2: The past-dead_after behavior is checked by value only through the control's output and
  through fetch-dead plus bulk-loops, not by a dedicated suite case.
- N3: CI's failing runs predate f441e0b's diagnostics, so host 1 holding (the journal's cause)
  versus host 2 holding after the resume is inferred from who sends the bulk. All three hosts take
  15 s, so either side is covered.
- N4: With B=1, nodes 2 and 3 share host 1's bulk loop 2, so `send_held`'s loop check cannot tell
  them apart. The echo to host 3 ends before the arm, so this is harmless.
- N5: The slowest CI pass was 15.78 s against ~10.4 s typical. The case keeps about 9 s of
  margin: 15 s minus the 6 s hold.

## Not run

- Linux TSan at main or at the head. Locally only macOS TSan was available, so F1's
  pre-existence rests on code identity and the CI timeline, not on a Linux reproduction.
- CI at 0e740d0 (not pushed yet).
- A separate reproduction of the old failure with host 2 as the side whose send is held (N3).

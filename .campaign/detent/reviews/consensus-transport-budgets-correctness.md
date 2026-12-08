# consensus-transport-budgets review: correctness

Commit: consensus:1f3f22843d598ec33e118e4723a4b2f5d7cf4982
Verdict: APPROVE
Date: 2026-12-08

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

This verdict comes from reading the code at 1f3f228 and from iteration 261208-032421-4bed1b. My
probe 261208-033648-f975b2 was still queued when I wrote this. If it prints any FAIL line, this
review becomes CHANGES with that line as a blocking finding. The criteria's own jobs (0d0655,
164d83, 8b5305, 21dae9, 113cd9, 0ab474) were also still queued or running, so land still waits on them.

## Evidence I relied on

- 261208-032421-4bed1b (light, at 1f3f228, exit 0). groups_budgets, groups_post-bound,
  rpc_host_fetch-budget, bulk_loops_stress and fuzz_rpc_replay pass. Six gap 2 MiB rows (3 x 2
  lanes) show "leader dropped 0". I read the log for these lines. The criteria's own jobs are
  still pending, and the lead must read them in full.

## What I checked myself

1. Wire-frame symmetry (Q1), by reading host_transport.h at 1f3f228. Every site counts the whole
   frame, header included:
   - enqueue charges `f.frame.size()` (:1020-1023).
   - feed moves `frame.size()` from queued to outstanding (:1131-1133).
   - The receive bound charges `frame.size()` (:1272-1276).
   - The owed credit is `frame_header + payload` (:1376), and the credit frame releases exactly
     that (:1240).
   - reset clears outstanding (:995).
   - The send bound charges in hold_post and releases in flush's runs, both using `frame.size()`
     for data and 1 per control frame.
   No path charges payload and releases frame. With the defaults (2 and 4 x data_frame_bound),
   the `budgets` case checks by value that 2 frames go out, 4 are queued and the 7th drops.
   flow_bench's top_up keeps at most (in_window + 1) = 3 frames undelivered per group. It
   asserts 3 frames fit the 4-frame queue, and it sends again only after delivery.
2. Send bound (Q2), at :909-943 and flush. It mirrors the queue's rule and is released by a post
   back after `enqueue`, whatever enqueue did with the frames. No wake is involved: the next send
   after the release is admitted, so nothing can be lost and nothing spins. post-bound checks
   4/6/6 drops and the order by value. stop() while a post is stalled is safe: the posted and
   release closures only touch `loops_[k].posted` on k. After `Loop::join` (io.stop), the pending
   handlers are destroyed without running.
3. Charged fetch replies (Q3), at :1660-1718. Size and fetch_bytes are checked before anything
   is charged. The pool is charged (`try_acquire(n, n)`, and the serving pool has no waiters)
   before `read()`. `overloaded` is answered when the reply does not fit. Release happens in
   `done`, and `rpc::Lane::finish` runs `done` for every end: ok, error, cancel, expire→stop and
   close() (rpc.h:474-493, 891-922). `Charge` is RAII inside the shared `State` as a fallback.
   Probe 261208-033648-f975b2 runs the ends fetch-budget does not: a deadline, a read that throws
   or returns another size after the charge, and connection loss. Each must bring the server's
   pool back to 0.
4. Tests check values (Q4): budgets, post-bound and fetch-budget assert exact counts, the delivery
   order and the pool's high water. Each mutant breaks its case's asserted value by construction:
   - payload-budgets: `out1 == 2*frame` fails.
   - post-unbounded: `stopped == 4` fails.
   - fetch-uncharged: `reads_held == 2` fails.
   The kill jobs are pending. The stress test asserts never/twice/disorder/bad == 0.
5. Fuzzer op 5 (Q5): the op only gates `next()` in settle. The final check sets `reading = true`
   before close() and settle(), so "ended once" and "pools at 0" are unchanged. None of the 29
   records in the checked-in corpus changes meaning under `% 6` (local check of the op bytes).
   Probe 261208-033723-eccb62 records rpc_coverage.sh's counts for the checked-in corpus alone,
   as a control for A8's counts.

Scripts: `.scratch/detent/review-consensus-transport-budgets-correctness/` (charge_ends.cc,
charge_ends.sh, cov_base_corpus.sh).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| N1 | no | gap | A7's case runs only the success and cancel ends of a charged reply. Deadline, a failed read after the charge, and connection loss are covered only by finish()'s structure. | probe 261208-033648-f975b2 (pending) | Adopt charge_ends.cc's three cases into fetch-budget if the probe passes |
| N2 | no | gap | A8's job counts coverage over the whole corpus. Counts reached by ops 0-4 alone would pass it without op 5 contributing. | probe 261208-033723-eccb62 (pending) | Compare A8's counts with the control's |
| N3 | no | nit | `rpc.fetch_bytes > rpc.serving_bytes` is accepted. A file between the two then answers `overloaded` (try_again) forever, the hazard R6 hit in fetch-alongside. | host_transport.h:422-427 | Reject it in the constructor, or document it |
| N4 | no | nit | The defaults use `Limits{}`, not `options.links.limits`. A host with a larger rpc_bytes holds fewer than two frames in the window. This is documented ("a node of default limits"). | host_transport.h:342 | None needed |
| N5 | no | nit | `in_memory`'s `read` returns a copy while the FetchFile still holds the original, so memory is twice the file until it goes. fetch.h's comment says a server counts the bytes, which Peers does not. | fetch.h:21-31, peers.h:455-461 | `mutable` and move; reword the comment |

## Not run

- TSan and CI (A5, A6) are CI's. The A2 strict job was still running.
- I did not review the stress test's churn patterns line by line beyond its assertions.
- Mixed window settings across hosts (receive-bound overrun) are pre-existing and out of scope.

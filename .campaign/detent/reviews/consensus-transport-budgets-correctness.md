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

# Round 2: the fetch re-ask fix (consensus:1f3f228..dacab03)

Commit: consensus:dacab0368eebbde2e9936fa8c0f7502a1384c686
Verdict: APPROVE
Date: 2026-12-08

The fix is in a lifecycle, so this round reviews the whole fetch re-ask mechanism: fetch, ask, the
re-ask closure, ended_under, end, place, fail, fail_again, open_rpc, close_rpc, remove_node,
drain, stop and expire_rpc in host_transport.h, plus rpc::Lane's call, close, drain, not_processed,
finish and granted in rpc.h. It does not review only the diff. Round 1's probes 261208-033648-f975b2
and 261208-033723-eccb62 both ended exit 0.

## Evidence I relied on

- 261208-053005-4970ac (dacab03, exit 0): fetch-waiting is ok (dead 1, asked again 2, reads 2 and
  1, both exact), and groups fetch-alongside-consensus and -leader-sync each pass 3 times.
- 261208-053008-970818 (mutant consensus:2172c05, exit 1): it fails as CI run 48049955908 did
  (asked again 1, second read 0 times, "Resource temporarily unavailable"). The test fails
  without the fix.
- 261208-053011-e81f7a (dacab03, exit 0): budgets, post-bound, fetch-budget, fetch (with
  fetch_ends) and bulk_loops_stress x10 pass.

## What I checked myself

Probe 261208-061147-72480f (dacab03, exit 0, 18 of 18 ok) runs
`.scratch/detent/review-consensus-transport-budgets-correctness/reask_ends.sh` (reask_ends.cc).
Each case uses host 1 with a 1 MiB `calling` pool. A first fetch holds the pool while its read
holds host 2's bulk loop for 1.5 s, and a second fetch waits on the lane. Each case checks the
outcomes by value, that each done runs exactly once, fetches_asked_again, the reads, and all six
pools at 0 once settled. Each runs 3 times.
Its first run, 261208-054257-57d5b7, failed only the deadline case's `waiting == 0`. The root
cause is the probe's assumption, not the code. The second fetch's deadline is about 8 ms after the
first's, so the first's cancel frees the credit and the second's Call leaves. The rerun shows
this: host 1's calls ended `cancel` 2 and `timed_out` 0. The values were right in both runs.

1. **Risk 1, bound.** keep-dying (every read held past dead_after): both fetches are asked again
   once (asked again 2). At the second death both end connection_aborted (at about 2.3 s), with
   the reads at 2 and 0. `asked_again` is set before the second `place`, so a fetch is asked at
   most twice (host_transport.h:1578-1580). The re-ask reuses `state->deadline`, and an ask past
   it ends connection_aborted. A peer gone for good: fail_again ends the second ask (fetch-gone,
   suite). Shutdown: `stopped` and `removed` end both fetches connection_aborted at 0 ms and do
   not ask again. fetch has no cancel token. Its only cancel is the internal message_size stop,
   which ends `cancel`, not ended_under.
2. **Risk 2, budgets.** At close, finish withdraws a waiting call's calling ticket (rpc.h:900).
   A grant already posted is released by `granted`, because the lane was destroyed at the end of
   close_rpc (`alive` has expired). A Call that never left had no serving charge at the peer.
   A re-ask takes fresh credit on the new lane. On the server, open_rpc runs close_rpc(peer) before the new
   lane takes any call, so the old serve's charge returns first. Every probe case ends with both
   hosts' serving, calling and outgoing pools at 0. `end` is the only path that decrements
   `fetching`, and it runs once.
3. **Risk 3, the predicate.** I traced every path that ends a fetch's call not_processed:
   - place() while draining, and drain()'s fail(): `here.draining` is set, so try_again.
   - Lane::drain from start_drain: the lane is still present, so try_again (local-drain: the
     second ends try_again at 0 ms and the first ends connection_aborted at drain_deadline,
     300 ms).
   - The peer's Drain (drained_by_peer): the lane is still present, so try_again (peer-drain:
     second try_again, first exact, asked again 0).
   - Lane::close from close_rpc (death, D3 malformed, replacement in open_rpc, remove_node,
     stop): peer.lane was moved out before close() runs, so the fetch is asked again. The posted
     closure then ends it connection_aborted when the host is stopping, draining or unrouted.
   finish calls done inline (rpc.h:916), so the lane state that ended_under reads is the state at
   the end. Deadline: timed_out on both the waiting and the sent path. Cancel and message_size
   end `cancel`. overloaded ends `error`. None of these is ended_under.
4. **Risk 4, exactly once.** The old lane is destroyed in close_rpc, so it cannot run a body or
   done for the old call again. `state->bytes` is cleared before the re-ask, and `state->call` is
   replaced by the new call. The old connection's frames after close_rpc find no lane
   (rpc_lane). Every probe case has once=1 for both fetches after a 2.5 s settle, and the
   suite's exact checks (fetch-waiting, fetch-partial) hold.
5. **Risk 5, rpc-lane.md.** The tables match the code and the probe for every row I ran: death
   (asked again), local drain, remove_node, stop() (connection_aborted at once, not asked again),
   and the second death (connection_aborted). See N6 and N7 for two wording gaps.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| N6 | no | nit | ended_under asks again any Call that never left: one waiting for `calling` credit, `outgoing` bytes, or the connection's room. The comment, fetch's doc and the table say only "`calling` credit". | host_transport.h:1594-1603; rpc.h:493; rpc-lane.md:146, 176 | Say "its Call not yet sent" |
| N7 | no | nit | The table's drain row gives only `connection_aborted` at drain_deadline. A fetch still waiting on the lane at `drain()` ends `resource_unavailable_try_again` at once, which only the paragraph at :143-145 says. | probe 261208-061147-72480f local-drain | Add it to the row |
| N8 | no | gap | The suite has no case with a waiting fetch under keep-dying (both asks die), stop(), remove_node, local drain or the peer's drain. The probe shows all of them right. | probe 261208-061147-72480f | Adopt reask_ends.cc's cases into fetch_ends |
| N9 | no | nit | Two functions are named `fetch_waiting`: `()` waits for calling credit and `(bool)` is a second ask waiting for its connection. Lines at rpc-lane.md:146-147 and rpc_host_test.cc:37 pass the wrap width. | rpc_host_test.cc:1208, 1379 | Rename one, rewrap |
| N10 | no | nit | Pre-existing and out of scope: a Call and its Cancel that arrive in one read still have the file read and charged by serve_fetch before the Cancel ends it. | probe deadline case: `waiting` read 1 with host 1's calls ended cancel 2 | None for this quest |

## Not run

- TSan, sanitizers and CI run 48070873025 are CI's. A2 (41ad63), A3 (ffa3b8) and A8 (ac03b0)
  were still pending, and land waits on them.
- I did not test a re-ask across a peer that refuses this node's boot or wire version (the
  redial-every-`redial` row).
- I did not test a fetch pending on a lane the peer had drained, whose redial then fails. That
  path is unchanged by this fix.

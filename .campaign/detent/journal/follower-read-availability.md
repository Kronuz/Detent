# follower-read-availability: journal

State: in review at db609b5
Quest: .campaign/detent/quests/follower-read-availability.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2026-12-26 session 6: round 5's jobs read whole (Evidence); all pass, every fails-without
  shows test FAIL lines. A2 fails-without resubmitted at bbc86e9 (branch
  mutant/detent/follower-read-availability/core-at-main: db609b5 with core.h at main) 6e4a95.
  CI 51950790159 red: attribution reruns queued (CI below); failed jobs rerun (attempt 2).
- 2026-12-26 session 6, end: 6e4a95 (A2 fails-without) failed as it should; tsan rotate held
  828bc0/a1e879 fail 5/5 at branch and main; peers x5 573159/a0ad85 pass 5/5 at both. Lead's
  message: re-review running at db609b5; State "in review", no code, no new jobs.

## A1: the cause, per path (docs/mechanisms/read-lease.md "Reads while persisting")

The mechanism: a ReadIndex read needs no storage at any step, yet each step ran only at a full
step, which a persist holds. The one place that already runs while a Core persists is the lease
step (`Core::lease_step`, `Core::lease_tick`), which the Worker calls for every frame and Tick it
cannot step whole; every row moves there. No new slot or state: the only other shape would be a
second storage-free entry point beside the lease step, two places deciding "steps while busy".

| Row | At main | Fix | Test | Mutant |
|---|---|---|---|---|
| Probe send | probe waits for the drive after the persist; keepalives carry none | keepalive carries `needed_probe` | read-answers | keepalive-no-probe |
| Probe ack | `acknowledge_read` only at the full step; completing answers held (credit_answer not done), keepalive answers done unacked | `credit_answer` acks an answer of the term echoing this start, success or refusal (F1) | read-answers, reopen | ack-at-full-step, refusal-unacked, refusal-any-start, success-any-start |
| Busy return | `ready_reads` returns while busy (leader answer, follower completion, Applied) | runs except during install; Applied runs it | read-follower, read-answers | reads-wait-persist, applied-waits-persist |
| Read limit | one answer confirms one read (exact probe, oldest first): 100 reads/s vs ~10 frames/s fill limits.reads -> Busy | ack of p confirms every probe <= p; send the newest | read-overlap | probe-exact |
| Deadline (class sweep) | `expire_reads` only in drive: 2413 ms > election_max at main | lease_tick expires; next_deadline reports it | read-follower | deadline-waits-persist |

Class: "a read's storage-free step waits for a persist". Sites: the five rows above; the Read
event itself (Core and Worker refuse it Busy while persisting) is the sixth, Blocked on 2.

## F1 class sweep (V5)

Class: "a read's or lease's credit comes only from an answer to a frame of this start, in this
term". Sites that credit an answer toward a read or a lease:

| Site | Identity checked | Value test | Mutant |
|---|---|---|---|
| Leader read ack, `credit_answer` -> `acknowledge_read` (core.h:1771) | term (callers) + start; was term + success alone (F1) | follower_read `reopen`; read_lease `read-answers` (success and refusal of another start) | success-any-start, refusal-any-start |
| Leader lease credit, `credit_answer` `ours` -> `echo`, `credit` anchor | term + start (held_, start_) | read_lease `identity` "an answer naming another start credits nothing" | token-alone |
| Follower grant, `take_grant` ring match | (rpc, start) in the ring, current leader and term | read_lease `grants` "a grant naming another start's rpc adds nothing", "an rpc answered under another start" | (none named; value checks) |
| Follower forwarded read answer, `receive_message(ReadIndexResponse)` | start + token + leader + term | follower_read `restart`, `identity` | start-ignored, any-peer, any-term |
| Leader forwarded read (`ReadIndexRequest` -> `admit_read`) | answered through site 1; response echoes the follower's (start, token) | follower_read `identity` | |
| `answered_` (CheckQuorum, hand-off target) | term alone | not a read or lease credit: a stale answer only delays a step-down; reads and leases go through sites 1-2 | |

F2 (main's exact-token variant of the same hole) closes with site 1's rule.

## Next

1. The lead's correctness re-review at db609b5: no code changes on the branch until it rules.
   Still queued, attribution only (no criterion): df5d1c/c89a75 (peers fetch-failures beside
   load, branch/main). Both pass or both fail: the macOS peers failure is not this branch's
   (a hunt row beside 102); only the branch fails: this quest's defect.
2. `campaign accept follower-read-availability correctness --confirm F1=<suite be4e5b>` is the
   lead's; F2 and N4 are hunt candidates for the lead (hunt.md rows).
3. Detent's test_relay_read_lease stopped() 503 (hunt row 79): unproven bearing; no Detent run.

## Blocked on

None. 1 (consensus_test.cc's keepalive check) ruled A plus the non-voter check (Detent:c9659695).

Earlier: msg-1558 ruled (quest Decisions, Detent:9eb47034): (1) the bound is the read's deadline,
election_max; each arm 3 runs at 3 seeds, the share within l_L reported; (2) append_overlap_test.cc
and follower-read.md joined the file set; (3) the Read refused Busy while persisting is a hunt row
for a follow-up quest, left unchanged here.

## Messages

- Lead (session 5): plain A1/A2 at 612b25f cancelled; resubmitted at db609b5 (Evidence).
  a1a342 cancelled by the tool; F1's fails-without is success-any-start at the fix head, the
  reviewer's probe.sh at the fix head the plain confirm: done.
- msg-1558: answered by the lead's ruling; applied: harness edit committed with the election_max
  check and l_L report, A2 jobs at 3 seeds per arm, Busy admission untouched.
- Lead (session 6, item 3): hunt row 102 read; CI failures checked against it (CI below).
- Lead (session 6, re-review at db609b5): State set "in review at db609b5"; no code
  changed, no job submitted after it; findings recorded above.

## Evidence

Round 5 at consensus:db609b5, read whole (session 6):
- A1 plain: read cases 970e29 (read-answers, read-follower, read-overlap, leader-answers ok);
  consensus_consensus_test 4849eb (40017 checks, 0 failures); follower_read all e12f0a (reopen
  ok, randomized 30 seeds 4855 reads); compile 337bf8/a6777e. 835e47 and 40596b (exit 125, the
  slot) were superseded by 970e29 and 4849eb.
- F1 confirm: the reviewer's corrected probe 8fb858 at db609b5 passed (review-cross-start,
  review-stale-term with the control echoing the start). e6cc82 (my run of the first probe.sh)
  failed only its stale-term control ("FAIL probe control: the same answer in the term confirms
  it": the control echoed another start, which db609b5 rightly refuses); 8fb858 supersedes it,
  the lead waives e6cc82 at landing.
- A1 fails-without (each a test FAIL line, exit 1): ac688a success-any-start "FAIL an answer to
  probe 86 of the previous start confirms no read of the reopened start: ready at 3, below W at
  5"; 1a8921 "FAIL a success echoing another start confirms nothing (F1)"; a58a80
  lease-step-unready "FAIL read 78: admitted at the lease step, done"; 127399
  busy-deadline-unarmed "FAIL read 902's deadline is the next while entry 2 persists:
  18446744073709551615"; a0aefa refusal-unacked, 6f5614 ack-at-full-step "FAIL a refusal of its
  own start ... confirms the read"; e89dc9 refusal-any-start "FAIL a refusal echoing another
  start confirms nothing"; fed25e busy-no-deadline "FAIL 1 sends a granting keepalive each
  heartbeat while it persists: 0"; 8172a4 read-counts-non-voters "FAIL: a learner's answer
  echoing the probe confirms no read (D4)"; 11cb0f probe-exact "FAIL read 901 completes within
  120 ms: 135". Round-1 lines still count: 910c0b 0eb64a 559b54 220ced.
- A2 at seeds 20261213 1 2 (taken/ready, within election_max, within l_L, read p95/max ms):
  - 100-200 d47d1d: 47/47 47 47 509/628; 43/43 43 43 453/580; 51/51 51 51 501/612.
  - 300-600 c24954: 9/9 9 6 1389/1389; 12/12 12 11 1077/1077; 10/10 10 8 1495/1495.
  - 100-200 checkpoint bde83d: 165/165 165 165 573/767; 149/149 149 146 538/1669;
    157/157 157 154 493/1447.
  - 300-600 checkpoint a1fbea: 126/126 126 107 1150/1250; 116/116 116 115 114/1549;
    138/133 133 128 950/1183 (5 rejected reason 1).
  Every ready read within election_max; leader lease 0 passes lapsed; 0 frames refused.
  Fails-without 6e4a95 at bbc86e9 (core.h at main on db609b5): "FAIL at least 95% of the
  followers' reads are ready within election_max: 2 of 138" (138 taken, 2 ready, read delay
  1745 ms, 0 within l_L; 136 rejected); it replaces the cancelled 4b189d.
- A3: suite be4e5b (248 of 248 passed); crash models 1fe8c0 (pipeline 1, 200 seeds, 0
  failures), b97a44 (pipeline 4, 200 seeds, 0 failures).
- Review: 8d9ce2 (reviewer's main twin) done.

CI at db609b5, run 51950790159 attempt 1 (attempt 2 rerunning the failed jobs):
- linux-tsan: rotate_held-caller and -server failed, "A1: every echo, before and during the
  drain, at each end, is answered ok: FAILED" (657 and 2331 of ~14550 echoes not ok, p99 5 s
  outside the rotation). Main 9093b49's CI 51857835957 linux-tsan failed rotate_held-server the
  same way (2268 of 14139 echoes not ok, the same A1 line): hunt row 102. rotate_test runs HostTransport echoes
  (rpc_hosts.h); no Core steps in it.
- macos-x86_64: consensus_transport_peers fetch-exact "FAIL peers_test.cc:1245 retried fetch:
  error 60 Operation timed out, 0 of 2097152 bytes, after 1634 ms"; passed at main's CI run.
- macos-arm64: cancelled with no runner and no steps.
- Attempt 2 (rerun of the failed jobs): linux-tsan rotate_held-caller and -server failed again
  (2003 and 2018 of ~14000 echoes not ok); macos-x86_64 consensus_transport_peers failed again
  in fetch-failures (peers_test.cc:1245, "retried fetch: error 57 Socket is not connected ...
  after 0 ms"); macos-arm64 passed. Every other job passed both attempts.
- rotate_held is pre-existing (hunt row 102): consensus_transport_rotate_test includes no
  core.h or worker.h (host_transport.h -> codec, fetch, hello, links, rpc), and the branch
  changes only core.h, tests outside it and docs, so its binary builds from main's sources.
  Local TSan (macOS x86_64, CI flags) x5 failed 5 of 5 at the branch 828bc0 and 5 of 5 at
  main a1e879, the same A1/A2 lines (a 64 MiB stream outside the rotation fails first: this
  host's TSan is slower than CI's). Main's own CI: 51857835957 rotate_held-server,
  51951034013 rotate_stream-both, 51606337709 founding.
- peers: whole binary x5 at RelWithDebInfo -O2 passed 5 of 5 at the branch 573159 and 5 of 5
  at main a0ad85. fetch-failures alone, 20 rounds of 4 at once (CI-shape load), branch
  df5d1c, main c89a75: pending. No earlier consensus CI run failed peers; 612b25f's
  macos-x86_64 passed it. peers_test.cc notes the macOS x86_64 CI VM stops the process
  mid-fetch (fetch-alongside-consensus is skipped there for it).
- Cancelled 07ad77 (branch) and 409a79 (main): they ran fetch-exact, but CI's failing CHECK
  (peers_test.cc:1245, "frozen peer" then the retried fetch) is in fetch-failures, the
  scenario after it; df5d1c/c89a75 replace them with fetch-failures.

| Criterion | Evidence |
|---|---|
| A1 | 970e29 4849eb e12f0a 8fb858 (e6cc82 superseded by 8fb858: lead waives); fails without ac688a 1a8921 a58a80 127399 a0aefa 6f5614 e89dc9 fed25e 8172a4 11cb0f, 910c0b 0eb64a 559b54 220ced |
| A2 | d47d1d c24954 bde83d a1fbea; fails without 6e4a95 |
| A3 | be4e5b 1fe8c0 b97a44 |

## Result

Contract: consensus:rpc-lane is unchanged (worker.h, rpc-lane.md untouched; wire format the
same). Core's behavior a peer sees: every keepalive, a snapshot peer's included, carries
`read_probe` (the newest unanswered), and any same-term success or own-start answer confirms reads.

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

6. One rule for read acks, success or refusal: `response.start == start_` (the lead's direction
   for F1). Without leases a refusal of this start now confirms too (before, only with leases);
   compacted_replication's check, which pinned the opposite, now checks it by value. With nonce 0
   every start echoes 0 and starts are not told apart (as at main, F2); the contract (types.h)
   says the host never gives 0, and read-lease.md says so.
7. The F1 test lives in follower_read_test.cc (in the file set), not the reviewer's
   lazy_noop_test.cc injection (outside it); the reviewer's probe script runs at the fix head as
   the plain F1 confirm.

1. A refusal answer confirms a read only when it echoes this Core's start: an answer of another
   start may answer a frame of an earlier incarnation, whose tokens restart, so only its success
   counts (read-lease.md "Reads while persisting", why each is safe).
2. ready_reads still skips during an install (the host's state machine is being replaced), not
   during a persist.
3. The deadline row (expire while persisting) is in the class sweep, though the harness never hit
   it after the fix: at main a ready read took 2413 ms, past election_max.
4. The Read event refused Busy while persisting is left as is (Blocked on 3): it changes the
   Worker's admission contract.
5. Late-append's head twin is e886a7 at ded49bf: 612b25f changes only test/consensus_test.cc,
   which consensus_transport_peers_test does not compile, so a rerun would run the same code.

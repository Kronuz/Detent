# follower-read-availability: journal

State: ready for review
Quest: .campaign/detent/quests/follower-read-availability.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2026-12-26 session 3: suite 9a52ce at 5aeff6f failed 2 of 248 (log
  ~/.scratch/campaign/jobs/261226-021501-9a52ce/a1/log): (1) consensus_consensus, 14 x "source
  and transfer delays keep periodic contact even when replies are dropped" (consensus_test.cc:1638,
  snapshot_sender_keepalive_pacing; also CI asan-ubsan and tsan, run 51909967456); (2)
  consensus_transport_peers late-append "5 ms hog: commits FAILED, slowest 2006 ms" (peers_test.cc:1355;
  passes on CI's Linux runs). (1)'s cause: the check asserts `!keepalive->read_probe` on a snapshot
  peer's keepalives with 10 reads pending; the fix's Probe-send row gives every keepalive
  needed_probe, so the check pins main's design, not a safety property (a same-term answer from
  any voter confirms leadership; etcd counts heartbeat acks from snapshot-state peers the same way).
  (2) is a 2 s timing bound under a 5 ms executor hog; the change touches no path without reads.
  Attribution jobs: consensus_consensus_test at main 6cfe69; late-append x10 at main 37f4b0, at
  5aeff6f 44ee72. Drafted the strengthened check (uncommitted, consensus_test.cc is outside the file
  set, Blocked on 1), probe c38688 (unversioned, not evidence).
- msg (lead, Blocked on 1 ruled A plus a non-voter check, Detent:c9659695): consensus:ded49bf
  replaces the check with values: the same newest probe on each keepalive; a learner's answer
  echoing it readies no read (D4; the fixture takes an optional learner 4); one voter answer
  readies all 10. Mutant read-counts-non-voters (read_lease_mutants.py; acknowledged() counts
  every ack) at consensus:6b26bc2, ref refs/mutants/read-counts-non-voters.
- 2026-12-26 session 4: suite f65deb at ded49bf failed to compile (consensus_test.cc:1720, :1738
  call `SnapshotSenderFixture::state()`, which lost its no-argument form). consensus:612b25f gives
  `learner` the default false (the constructor's). Mutant read-counts-non-voters rebuilt on it:
  consensus:643feab (ref moved). The new head's submit cancelled d55f05 fd374b and the four A2
  arms; fbe073 (old mutant) cancelled by hand. Late-append: main 37f4b0 0 of 10 failed (slowest
  194-287 ms), ded49bf e886a7 0 of 10 failed (slowest 194-227 ms); 612b25f changes only
  consensus_test.cc, outside consensus_transport_peers_test, so e886a7 is the head's twin (ruling 5).
- 2026-12-26 session 5 (fix round 1, correctness review CHANGES at 612b25f): consensus:db609b5.
  F1: `credit_answer` acks a probe on one rule, `response.start == start_` (success or refusal;
  the term is the callers'). Test `follower_read_test reopen` (the reviewer's cross-start probe in
  the suite: Host gained checkpoint + reopen), read-answers "a success echoing another start
  confirms nothing (F1)". Local: all pass; mutant success-any-start (c69d200, restores
  `response.success ||`) fails reopen "an answer to probe 86 of the previous start confirms no
  read of the reopened start: ready at 3, below W at 5" and read-answers. consensus_test's
  compacted_replication pinned "a compacted refusal contributes no read quorum"; under the one
  rule it confirms (ruling 6), check rewritten by value. N1 stale-term check added; N2 prints
  reads asked; N3 mutants lease-step-unready, busy-deadline-unarmed; four mutants whose search
  text no longer matched rebuilt (busy-no-deadline had been broken since 1ec1bb3). All eight
  mutants fail their case locally (.scratch/follower-read-availability/mutants.sh, not evidence).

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

1. Read round 3's jobs whole (Evidence); paste `campaign brief`'s table. A2: per seed, taken,
   ready, within election_max, within l_L from each log into Result. 8172a4's log must show
   "FAIL: a learner's answer echoing the probe confirms no read (D4)".
2. late-append: both 10/10 ok outside the suite (37f4b0 main, e886a7 head). If d5ea22 fails it
   again, run it x10 at main under the same suite load before attributing.
3. A mutant that survives: fix its case, new mutant commit, new fails-without job.
4. Detent's test_relay_read_lease stopped() 503 (hunt row 79): whether this fix bears on it is
   unproven; no Detent run made.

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

## Evidence

Round 4 at consensus:612b25f (queued 05:08-05:14, each A1/A2 job --after compile check 275df5):
A1 read cases fc57a9; consensus_consensus_test 65df8a; fails-without read-counts-non-voters
(consensus:643feab) 8172a4. A2 arms at seeds 20261213 1 2: 300 600 1838f3, 100 200 ca25db,
300 600 checkpoint 1288b8, 100 200 checkpoint e13381; fails-without 4b189d (consensus:3d5b37b)
kept. A3 suite d5ea22; crash model reruns 2388b7 (pipeline 1), f4a0a6 (pipeline 4).
Attribution: consensus_consensus_test at main 6cfe69 passed; late-append x10 main 37f4b0 0/10
failed, ded49bf e886a7 0/10 failed (ruling 5). Superseded at ded49bf: d55f05 fd374b fbe073
189e26 58c0f0 5e135d fa9997 (cancelled), f65deb failed to compile (fixed by 612b25f).
- A1 fails-without at each mutant commit (read_lease_mutants.py 1ec1bb3 NAME, queued round 1,
  still count: core.h unchanged since): keepalive-no-probe 910c0b, ack-at-full-step 39e656,
  refusal-unacked 05c661, refusal-any-start 4185f3 (read-answers); reads-wait-persist 0eb64a,
  applied-waits-persist 559b54, deadline-waits-persist 220ced (read-follower); probe-exact 11cb0f
  (read-overlap). All 261226-0019xx / 0018xx.
  Read whole (session 3), each exit 1 with FAIL lines of the target case, no build error:
  910c0b "a keepalive sent while 1 persists carries the read's probe: 0" (Probe send);
  39e656 "its success confirms the later read at the lease step" (Probe ack); 05c661 "a refusal
  of its own start ... confirms the read" (Probe ack, refusal); 4185f3 "a refusal echoing another
  start confirms nothing" (Probe ack, ruling 1); 0eb64a "the Applied of 1, while entry 2
  persists, completes read 900" and "read 901 ... completes at once" (Busy return); 559b54 "the
  Applied of 1 ... completes read 900" (Busy return, Applied); 220ced "read 902 is refused
  NotLeader at its send plus election_max, still persisting" (Deadline). 11cb0f (Read limit)
  still queued.
- A2 arms, each at seeds 20261213 1 2: 300 600 reads 261226-003337-b405c7, 100 200 reads
  261226-003348-a1c07b, 300 600 checkpoint reads 261226-003353-3b0be2, 100 200 checkpoint reads
  261226-003357-9b60fc; fails-without at consensus:3d5b37b (core.h at main) 261226-003402-4b189d.
- A3 suite 261226-003423-a12d30; crash model R11 (review r5's run_core.sh) pipeline 1
  261226-003415-556cc7, pipeline 4 261226-003419-1c7cc8.
- Local (not evidence), seed 20261213: 300 600 9/9 ready (p95 1389, l_L 6), 100 200 47/47 (l_L
  47), 300 600 checkpoint 126/126 (p95 1150, l_L 107), 100 200 checkpoint 165/165 (l_L 165).

| Criterion | Evidence |
|---|---|
| A1 | pending: fc57a9 65df8a; fails without 910c0b 39e656 05c661 4185f3 0eb64a 559b54 220ced (FAIL lines read), 11cb0f 8172a4 pending |
| A2 | pending: 1838f3 ca25db 1288b8 e13381; fails without 4b189d |
| A3 | pending: d5ea22 2388b7 f4a0a6 |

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

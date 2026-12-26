# follower-read-availability: journal

State: waiting on jobs 261226-065428-337bf8 261226-065428-835e47 261226-065428-40596b 261226-065429-a1d412 261226-065429-43b07e 261226-065429-5892c6 261226-065430-696480 261226-065430-1fe8c0 261226-065430-b97a44 261226-065442-e12f0a 261226-065445-e6cc82 261226-065449-ac688a 261226-065453-1a8921 261226-065456-a58a80 261226-065501-127399 261226-065506-a0aefa 261226-065511-6f5614 261226-065516-e89dc9 261226-065521-fed25e 261226-065525-be4e5b 261226-051322-8172a4 261226-001959-11cb0f 261226-003402-4b189d 261226-062409-8d9ce2
Quest: .campaign/detent/quests/follower-read-availability.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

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

1. Read round 5's jobs whole (Evidence). ac688a's log must show "FAIL an answer to probe ... of
   the previous start confirms no read of the reopened start"; e6cc82 (probe.sh) must pass
   review-cross-start and review-stale-term; 8d9ce2 (reviewer's main twin) read for F2's probes.
   A2: per seed, asked/taken/ready, within election_max, within l_L into Result.
2. Then `campaign accept follower-read-availability correctness --confirm F1=<suite be4e5b>`
   is the lead's; F2 and N4 are hunt candidates for the lead (hunt.md rows).
3. A mutant that survives: fix its case, new mutant commit, new fails-without job.
4. Detent's test_relay_read_lease stopped() 503 (hunt row 79): unproven bearing; no Detent run.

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

Round 5 at consensus:db609b5 (fix round 1; queued 06:54-06:55):
- A1: read cases 835e47 (read-answers read-follower read-overlap leader-answers);
  consensus_consensus_test 40596b (N1 stale term, learner, compacted refusal); follower_read all
  e12f0a (F1 `reopen`); F1 confirm, the reviewer's probe.sh plain at the fix head, e6cc82.
  Fails-without at mutants on db609b5: success-any-start c69d200 reopen ac688a, read-answers
  1a8921 (F1); lease-step-unready 199dfba a58a80, busy-deadline-unarmed f601b7e 127399 (N3);
  refusal-unacked 3d549b5 a0aefa, ack-at-full-step 32b402c 6f5614, refusal-any-start fda14cd
  e89dc9, busy-no-deadline 5365832 fed25e (search text rebuilt). Kept: probe-exact 11cb0f,
  read-counts-non-voters 8172a4 (643feab); round-1 FAIL lines still count for keepalive-no-probe
  910c0b, reads-wait-persist 0eb64a, applied-waits-persist 559b54, deadline-waits-persist 220ced
  (their lines unchanged).
- A2 arms at seeds 20261213 1 2: 300 600 a1d412, 100 200 43b07e, 300 600 checkpoint 5892c6,
  100 200 checkpoint 696480; fails-without 4b189d (consensus:3d5b37b, core.h at main) kept.
- A3: suite be4e5b (campaign verify --for A1); crash model 1fe8c0 (pipeline 1), b97a44 (4).
- Compile check (rerun with the slot) 337bf8.
- Review probes: 7a8229 and a1a342 (at 612b25f) cancelled by the tool when the head moved; F1's
  failing evidence is ac688a. Main twin 8d9ce2 queued (the reviewer's).
- Superseded at 612b25f: fc57a9 65df8a 1838f3 ca25db 1288b8 e13381 (cancelled by the lead);
  d5ea22 2388b7 f4a0a6 passed there. Earlier rounds: journal history.

| Criterion | Evidence |
|---|---|
| A1 | pending: 835e47 40596b e12f0a e6cc82; fails without ac688a 1a8921 a58a80 127399 a0aefa 6f5614 e89dc9 fed25e 11cb0f 8172a4, 910c0b 0eb64a 559b54 220ced (FAIL lines read) |
| A2 | pending: a1d412 43b07e 5892c6 696480; fails without 4b189d |
| A3 | pending: be4e5b 1fe8c0 b97a44 |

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

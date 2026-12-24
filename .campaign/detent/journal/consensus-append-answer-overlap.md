# consensus-append-answer-overlap: journal

State: waiting on jobs 261215-051058-729fc9 261215-051135-0e74e9 (and the round 7 set under Evidence)
Quest: .campaign/detent/quests/consensus-append-answer-overlap.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Session 9 (round 6, consensus:d72befb..95f3ad9): B6 fix 1 (held slot stepped before checkpoint
preparation and source operations), fix 2 (read-lease.md's bound), fix 3 (checkpoint-arm stall
bound), N9, N12, N13 (busy Core's Tick is `lease_tick`).

Session 10 (round 7: CI 49522254643 fails on every platform in consensus_simulation's driver
section, "driver seed 1: node 3 loop 1 spins").
- Cause (by reading, probes confirm): B6 fix 1 put `steps_held()` ahead of preparation, but
  `steps_held()` gated on `waits()` only with leases. The Driver runs no leases and its seeds batch
  follower appends (D15): a chain held while a follower's checkpoint capture holds the Core was
  stepped, held again at once (`hold`: Core busy), and the turn returned Idle with `runnable()`
  true; preparation never ran again and the Driver's loop spun. N13 is behavior-equivalent
  (`handle(Tick)` busy path: clock + lease_heartbeat, as before).
- Fix (consensus:d6c8a9f): `steps_held()` = held and `!waits()` for both modes (rule 4, one rule).
  Test: worker_test --lease-held "held chain, capture" (no lease, D15, chain held through a
  follower's capture: checkpoint completes, entry 2 answered 2, 0 spinning turns). Mutant
  held-chain-ungated (round 6's gating); held-while-waiting re-pointed.
- Class (a turn that steps nothing yet reports work left: a held frame stepped while the Worker
  waits): lease slot while waiting (held-while-waiting, --lease-slot rows, since round 4); D15 chain
  while the Core persists or captures ("held chain, capture"). The Core-persist state is reached
  only through persist_/io_job_/completion_ branches ahead of the slot; the capture is the one
  open transition. read-lease.md's D15 paragraph names it.
- Probes (read whole by the lead): P1 261215-043120-13158b at d6c8a9f passed (--lease-held,
  --lease-slot, driver section 20 seeds, 995 commits); P2 261215-043122-1bf823 at 95f3ad9 failed,
  "driver seed 1: node 3 loop 1 spins" (the driver's fails-without); P3 261215-043126-7eebfa at
  64978ed (95f3ad9 with round 5's order, N13 kept) passed: N13 is cleared.

Table (V5): every transition of the slot mechanism, expected outcome, the test that checks it by
value; "new" rows are round 5's, fails-without at the round-4 code or the named mutant.

| # | Transition | Expected | Test (by value) |
|---|---|---|---|
| L1-L7 | follower lease step, leader's appends (keepalive, heartbeat with or without a commit to learn, entries, all present, log-check failure, below the base), each persist state | as read-lease.md's follower table (answer min(v, D); done or held) | read_lease_test lease-table (round 4) |
| L8-L13 | leader lease step, answers (keepalive's, early, completing, failure in flight, superseded) | as the leader table (credited; done or held) | read_lease_test leader-answers (round 4) |
| L14 new | follower, ReadIndexResponse of its term, Worker waiting, an append held | stepped whole, done: Ready -> ReadReady once applied (at once here), NotLeader -> Reject at once; the held append stays and steps whole later | worker_test --lease-slot "slot, reads"; mutant reads-held |
| L15 new | leader, ReadIndexRequest of its term while persisting, a completing answer held | stepped whole, done: admitted; its probe goes at the next drive; answered Ready after the persist; the held answer stays | --lease-slot "slot, leader"; mutant reads-held |
| L15b new | leader persisting, a peer with no flight out, a ReadIndexRequest | admitted, nothing sent until the persist ends (the probe would carry the non-durable entry); then the probe goes and the read is answered Ready at the commit it arrived to | read_lease_test leader-answers "read:"; mutant admit-probes-busy |
| L16 new | PreVoteRequest while the Worker waits | answered at once (guard), done | --lease-slot "slot, storage" (refused at once); mutant prevote-held |
| L17 new | ReadIndexResponse of a later term | not done (its step persists the term): held, replacing | --lease-slot "slot, reads" (term 2 after the step) |
| L18 | vote, TimeoutNow, InstallRequest, Gone, PreVoteResponse, VoteResponse, SnapshotResponse, a term not yet durable | not done: held | --lease-slot "slot, link", lease-cover |
| S1 | slot empty, done frame | Accepted, slot empty | round 4 rows |
| S2 | slot empty, frame not done | held, Accepted | round 4 rows |
| S3 | slot holds F, done frame | Accepted, passes F, F stays | round 4 rows ("keepalive behind it") |
| S4a | holds append F, later append of F's term | replaces F | round 4 rows |
| S4b new | holds append F (term 1), append of term 2 | replaces F; stepped whole in term 2 | lease-cover "another term" (was Busy) |
| S4c new | holds append F, TimeoutNow; then an append | TimeoutNow replaces F, the append replaces the TimeoutNow; it never steps (term 1, follower) | --lease-slot "slot, link"; --lease-install (was Busy) |
| S4d new | leader holds a completing success, a failure from its sender | the failure replaces it; stepped whole: rewind, resend | --lease-slot "slot, leader" (was Busy); mutant held-same-kind |
| S4e new | leader holds a failure, a success | the success replaces it; no rewind | --lease-slot "slot, leader" |
| S4f | holds a success, a covering success | replaces | round 4 "slot, leader" |
| S5 | not ready, or output waits for the host | Busy (the host keeps it) | round 4 "slot, own batch" output row |
| S6 | another sender | its own slot | round 4 rows |
| S7 B6 | the Worker's first turn that does not wait (`waits()`) | the held frame steps whole, before the next checkpoint or source operation; Pressure drops it. It waits out back-to-back persists and a captured phase | --lease-slot "slot, preparation"; mutant held-after-preparation; append_overlap checkpoint stall <= 20 x persist_max |
| S8 | crash | held frames lost, as on the wire | round 4 overlap-crash |
| S9 | install (no lease part) | every frame held, any later one replacing | --lease-install |
| S10 B3 | held frame stepped whole after an install, turns ticking below its receipt | the guard runs from its receipt (1020): pre-vote refused at 1119, granted at 1120 | --lease-install at 1000; mutant held-unstamped |
| T1 | maintenance op out, nothing owed | maintenance Tick: drive | "slot, maintenance" |
| T2 | application owed | stepped at once | "slot, maintenance"; application-waits-maintenance |
| T3 | Core busy (persist, completion, capture) | Tick: keepalives each heartbeat | "slot, leader", overlap-leader |
| T4 new | maintenance op out, cutover owed, Core idle | heartbeat step: a keepalive to each peer each heartbeat, no commit or entries, lease held | --lease-slot "slot, cutover"; mutant cutover-no-heartbeat |
| T5 | output not taken | nothing | "slot, own batch" |
| O1 new | append_overlap with each follower reading every 20 ms; checkpoint arm with the leader checkpointing too | A1's checks hold (no lapse, aging < 3 heartbeats, answers on arrival, grants leave a lease, every write applied) | append_overlap `reads`, `checkpoint`; fails without at consensus:a0a9561 |


(Sessions 1-7 and rulings 1-21: .campaign/detent/journal-history/consensus-append-answer-overlap.md on main.)

## Next

1. Read round 7's jobs whole (Evidence) and CI on d6c8a9f; fill the table; then ready for review
   naming the B6 confirm jobs (A1 checkpoint arm 729fc9, suite 0e74e9).

## Decisions

- Round 4 (D219, lead 2026-12-14): B1 a compacted keepalive is done (`entries.empty()`); B2 option
  (a), the newest same-term append takes the per-sender slot, covering or not; read-lease.md states
  the property for checkpoints as well as persists; B3 kill or retire the clock mutants by value;
  F5 attribute the macOS abort.

## Blocked on

Nothing.

## Evidence

Rounds 1-4 (consensus:37bd30b through a0a9561): this journal at Detent:07b1d996 (git history).
Round 5 at consensus:2a396f7 (tree of c27a248): A1 arms 261214-203710-1278d8 (300 600),
261214-203713-56be80 (100 200), 261214-203716-16c47b (300 600 checkpoint), 261214-203719-9777b7
(100 200 checkpoint), 261214-203722-0a6883 (300 600 reads), 261214-203725-55d4b5 (100 200 reads);
fails-without main 39edcd, e0a05c, round 4 cb7bf6, 3cd25d, 236e0b; A2/A3 261214-203744-f99baf;
54 mutants 261214-203748-732d2f through 261214-204043-639561; suite 261215-003351-9ee04d (210/210).
The durability review r5 read each (its section 2).

Round 6 probes (4b2804 at the mutant, 283fd5, 4dfc6f): this journal at Detent:84b06dda.

Round 6 evidence at consensus:95f3ad9 (pushed), the B6 confirm jobs:
- A1: 300 600 261215-024624-f881b2, 100 200 261215-024627-2bbefc, 300 600 checkpoint
  261215-024630-11509a, 100 200 checkpoint 261215-024632-e6b2b2, 300 600 reads 261215-024634-528a25,
  100 200 reads 261215-024636-34a049.
- B6 fails-without (mutant held-after-preparation): append_overlap 300 600 checkpoint
  261215-024642-757a9b, 100 200 checkpoint 261215-024644-3b27ff; worker_test --lease-slot
  261215-031759-ceb400 (cb489c lost its runner).
- A2/A3 261215-024639-a9d25a; R11 crash model (review r5 run_core.sh) pipeline 1
  261215-024649-625741, pipeline 4 261215-024653-889608, ack-stepped must fail 261215-024657-f6de6a
  (r5's 261215-004343-91173e failed as required: 55 failures, the oracle's teeth).
- A5: warm build 261215-024659-1458df, suite 261215-032046-17a591 (1b3ef8 timed out at its 30-minute
  deadline at load ~97: 2 of 7 mutant tests timed out at 600 s, none failed; requeued); CI run
  49522254643 on 95f3ad9, in progress.


Round 7 evidence at consensus:d6c8a9f (pushed), the B6 confirm jobs: A1 checkpoint arm
261215-051058-729fc9 (300 600 checkpoint), suite 261215-051135-0e74e9.
- A1: 300 600 261215-051053-0713ca, 100 200 261215-051056-d013f0, 300 600 checkpoint
  261215-051058-729fc9, 100 200 checkpoint 261215-051101-080415, 300 600 reads 261215-051103-882c32,
  100 200 reads 261215-051106-9f8404; fails without B6 (held-after-preparation) 261215-051117-b2a928,
  261215-051120-a82a77.
- A2/A3 261215-051109-d444a2; mutants held-chain-ungated (--lease-held) 261215-051114-94b78e,
  held-after-preparation (--lease-slot) 261215-051123-957ffd; R11 p1 261215-051125-709338, p4
  261215-051128-21e984. A2's ack-stepped f6de6a holds (code unchanged).
- Driver section 261215-051111-321386 (fails without: P2 1bf823 at 95f3ad9).
- A5: warm build 261215-051130-e434bd, suite 261215-051135-0e74e9, CI run 49547967835 on d6c8a9f (queued 13:11Z; 54 jobs queued at 05:12 local).

| Criterion | Evidence |
|---|---|
| A1 | f881b2, 2bbefc, 11509a, e6b2b2, 528a25, 34a049; fails without 757a9b, 3b27ff (and round 5's) |
| A2 | a9d25a; fails without f6de6a, 91173e, round 5's ack-stepped 7f799c, ack-batch 02ad1b |
| A3 | a9d25a, R11 625741, 889608; fails without ceb400 and round 5's mutants |
| A4 | [artifact] consensus `docs/mechanisms/read-lease.md` "The lease step" (bbdafb4, held slot bf80672, the slot's bound b37502b); append-pacing.md pointer |
| A5 | suite 17a591; CI 49522254643 on 95f3ad9 |

## Result

<pending>

## Rulings I made
22. (Withdrawn in round 5: the reviewer's R9 kills it with turns ticking below the receipt;
   `--lease-install` now does.) held-unstamped is equivalent under the host contract (Receive::at never runs ahead of the
   Tick clock), so it is retired: a held frame's `at` moves the clock only if its lease step did not
   (core.h: an install in progress), and the Core leaves an install only at InstallActivated, which
   the Worker steps after a Tick at the turn's time, at or after every receipt it was handed. By
   value: `--lease-install` holds appends through an install and the guard runs from the held
   one's receipt; its job at the mutant passes.
23. B2's class (a held frame waits out a long wait and its link's next non-done frame is refused),
   by state: own batch, commit, maintenance, checkpoint preparing, checkpoint captured, install;
   one `--lease-slot`/`--lease-install` row each. What still waits behind a held append: a frame
   of another term or kind from its sender (a TimeoutNow, an InstallRequest, a vote): none has a
   lease part answered at once, and a TimeoutNow ends the term's leases. With pipeline > 1 a later
   flight replacing a held one fails its log check and the leader rewinds (a refusal, then a
   resend): throughput while the Worker waits, never safety; Detent runs pipeline 1.
24. N4 (Peers::admit ends its pass at a Busy frame) is in peers.h, outside the file set: read-lease.md
   now says so; after B1 and B2 a leader's frames to a follower are Busy only behind another kind.
25. Round 5 (B5): the newest non-done frame of a sender replaces its held one whatever the kinds
   (D219's same-term rule goes). Dropping a never-stepped frame is a message lost on the wire; the
   doc's cost table names each sender's recovery (a dropped TimeoutNow aborts the transfer, the
   leader steps down). Read frames and pre-votes are stepped whole at their lease step (no storage),
   so they never displace and are never displaced. Busy only while not ready or output waits.
26. B4: `Core::lease_tick` (named so, not `heartbeat`, beside `lease_heartbeat`) is a Tick's clock and
   a busy-shaped keepalive step: no drive, no CheckQuorum, no commit; the capture persists first.
27. A leader admitting a read at a lease step sends no probe while it persists (`!busy()` guard in
   admit_read): replicate sends up to last_index(), which includes the persisting batch.
28. B6 bound: the leader's commit stall while its own checkpoint is active <= 20 x persist_max, the
   arm's existing per-checkpoint bound ("a dozen operations, each may wait out a persist"). Kills
   c27a248's order in both arms (13,094 > 12,000; 4,326 > 4,000); the fix leaves 8,195 and 3,042.
   The tighter bound (step the slot at each completion, before the Core takes its staged batch) is a
   scheduling change outside the table fix: not done.
29. N13: one entry point in code (a busy Core's Tick calls `lease_tick`), not a reworded decision:
   the decision is the lead's. The quest decision's "nothing is held past one storage operation"
   should read as read-lease.md now states it: a slot steps at the Worker's first turn that does not
   wait, before the next checkpoint or source operation; for the lead to reword.
30. Evidence scope (lead's assignment): A1 arms, the B6 fails-without, A2/A3, R11, suite; the 54
   round-5 mutants are not rerun.

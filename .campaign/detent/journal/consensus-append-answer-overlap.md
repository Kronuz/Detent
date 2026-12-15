# consensus-append-answer-overlap: journal

State: waiting on jobs 261215-024624-f881b2 261215-024627-2bbefc 261215-024630-11509a 261215-024632-e6b2b2 261215-024634-528a25 261215-024636-34a049 261215-024639-a9d25a 261215-024642-757a9b 261215-024644-3b27ff 261215-031759-ceb400 261215-024649-625741 261215-024653-889608 261215-024657-f6de6a 261215-032046-17a591
Quest: .campaign/detent/quests/consensus-append-answer-overlap.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Session 9 (fix round 6: durability review r5 at max, CHANGES at consensus:c27a248, B6 inside the
class; nits N9, N12, N13; N8 the owner's, N11 a new quest's: not acted on).
- B6 fix 1 (consensus:d72befb): `Worker::turn()` checks the slot (`steps_held`) before checkpoint
  preparation and source maintenance. Test: worker_test --lease-slot "slot, preparation": a leased
  leader holds both answers completing x while y persists, reserves a checkpoint; x commits before
  the checkpoint's second operation. Mutant held-after-preparation (consensus:b360fd0, c27a248's
  order).
- B6 fix 2 (consensus:b37502b): read-lease.md rule 4, the slot table, the Worker-owes table and "How
  long a frame stays held": a slot steps at the Worker's first turn that does not wait (`waits()`),
  before the next checkpoint or source operation; it waits out back-to-back persists and a
  checkpoint's captured persistence (cutover to publication), not one storage operation.
- B6 fix 3 (d72befb): append_overlap's checkpoint arm checks the leader's commit stall while its own
  checkpoint is active (R18's measure) <= 20 x persist_max, one checkpoint's bound (12 s at
  300-600, 4 s at 100-200; review: 13.1 s and 4.3 s at c27a248, 8.2 s and 3.0 s with fix 1).
- N9 (b37502b): drop table rows VoteRequest, SnapshotResponse, InstallRequest/Response, later-term
  read frames; InstallRequest and InstallRequestResponse swapped in the two tables.
- N13 (d72befb): a busy Core's Tick is `Core::lease_tick` (`handle(Tick)` calls it): one entry point.
- N12: Evidence below rewritten.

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

1. Read round 6's jobs whole (grep -a FAIL) and CI on 95f3ad9; then State ready for review and
   `campaign accept consensus-append-answer-overlap durability --confirm B6=<suite job>` is the lead's.
2. Round 6 evidence at the fixed head: A1 six arms, fails-without (main; the B6 mutant on the
   checkpoint arm and --lease-slot), A2/A3, the mutants, R11 crash model, warm build, verify; push;
   CI; State ready for review naming the B6 confirm jobs.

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

Round 6 (B6), probes before evidence:
- 261215-021851-4b2804 at the held-after-preparation mutant (consensus:d985334 on b360fd0), failed
  as required: "slot, preparation" commit 1 at both operations (x 2); commit stall 13,094 ms
  (300-600) and 4,326 ms (100-200) over the bounds 12,000 and 4,000; leases 0 lapsed.
- 261215-022425-283fd5 at consensus:b37502b: stall 8,195 ms and 3,042 ms, both arms pass; 3 lease-slot
  FAILs, the tests': "slot, checkpoint" expected the follower's resend held through the checkpoint
  (B6's behavior), and "slot, preparation" ran no clock for y's commit. Fixed at consensus:95f3ad9.
- 261215-023619-4dfc6f at consensus:95f3ad9 passed, read whole (0 FAIL): read_lease_test 21 ok;
  worker_test lease-cover 20/0, lease-slot 119/0, lease-install 16/0, lease-held 6/0, whole 96378/0;
  append_overlap six arms passed, 0 lapsed, checkpoint stall 8,195 ms (300-600) and 3,042 ms (100-200).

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

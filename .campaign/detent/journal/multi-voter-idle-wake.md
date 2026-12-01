# multi-voter-idle-wake: journal

State: waiting on jobs 261201-041326-ff4916 261201-041301-0a6a24 261201-041334-f10439 and the suite (fix for the retained-input poll at Detent:91d95f86)
Quest: .campaign/detent/quests/multi-voter-idle-wake.md (the lead's; never edit it)

## Doing

Session 3 (2026-12-01): merged main at Detent:24e58ef5 (consensus pin 00207af carries
`PeerOptions::wake` and `Worker::next_deadline`: no pin bump is left). Build and suite at the
merge: job 261201-014655-a6a438. Test tests/detent_authority/test_multi_voter_idle.py written:
three daemons idle 10 s; per voter, owner turns <= 2 x (admitted frames + health and heartbeat
deadlines) + 50 (A1), and <= 5% of admitted frames wait above 16 ms (A2).

Session 4 (2026-12-01): the suite at head (261201-015723-6e2089, ctest -j4 under load 48 on 16
CPUs) failed the new test: follower node 1 took 367 turns against a bound of 328, while follower
node 0 took 162 with the same frames (96/97) and deadlines (42). Lead's ruling: the bound stays
(D152); find what spins. Probe commit Detent:857f1731 on branch probe/multi-voter-idle-wake-turns
(not for landing) counts turns by the branch that ended each one and the deadline each idle
sleep chose, in `/v1/health` `probe`; job 261201-025630-35473e runs the test 5x alone and 5x
beside 6 CPU hogs. Hypothesis H1: while the Worker's storage job is in flight, run_one returns
IOPending without taking a due Tick, so `next_deadline()` stays in the past and the idle sleep
ends at once until the I/O settles: a spin whose length is the fsync's, which contention stretches.

Probe 1 (261201-025630-35473e, Detent:857f1731, 10 runs, 5 beside 6 hogs): every run passed; no
follower spun (followers 153-166 turns: one turn per Peers wake plus 42 health deadlines, ~12
1 ms sleeps on Worker::runnable). The leader is the one near its bound: 429-612 turns of 705-745,
and its excess is 1 ms sleeps on a retained input admit() refused (t_retained 85-289 per 10 s,
2-3 per heartbeat round under hogs against ~1 alone). Probe 2 (Detent:ed0ae8f0) splits those by
the Worker's state (runnable, Core persisting, storage or history I/O in flight) and counts
streaks; job 261201-030203-32b63d runs two tests at once, 4 rounds, beside 8 hogs.

Session 5 (2026-12-01): probe 2 (261201-030203-32b63d) reproduced the follower case: the job exits
0 by design, but 2 of its 8 runs failed, both in round 2: b2 node 1 (follower) 425 turns of 328
and a2 node 0 (follower) 448 of 328. Their excess is t_retained 267/292, of which rt_core_busy
265/290 in one streak of 20 or more: a retained input polled at 1 ms through one slow persistence
(Worker::busy(), Core waiting for Persisted). Healthy followers: t_retained 0-5, rt_core_busy 0.
Leaders: rt_core_busy 73-139 in 6 of 8 runs (0 in b3, a4), rt_other 76-89 (one input per admit()
call: a frame's own turn), rt_runnable 3-56 (Worker runnable: transient anyway). H1 (a past
next_deadline) does not hold: s_idle_past 0-1 in every run; a busy Worker's run_one steps the
Tick into the Core while its write is in flight.
Cause: admit() refuses every input while Core::busy() (Worker::submit_retained), and the write in
flight (`active`) wakes the owner on completion, so the 1 ms poll buys nothing. Fix
Detent:91d95f86: a retained input is transient only when not `worker().busy() && active`; polls
taken with one waiting on a persisting Worker count in /v1/health `peer_retained_io_polls`. The
idle test adds a burst (48 producers, 16 concurrent, open + one write each) and requires each
follower's count to be 0; mutant test_multi_voter_idle_mutant_retained_poll.patch restores the
poll and must fail.
Jobs at Detent:91d95f86: idle test 261201-041326-ff4916 (A1, A2); mutant --fails-without
261201-041301-0a6a24 (A1); contention 261201-041334-f10439 (2 concurrent x4 beside 8 hogs, all 8
must pass, A1). Superseded: 261201-041253-d05506 (named a target that does not exist), cancelled.

## Next

0. Read the three jobs at Detent:91d95f86: the mutant must fail on `peer_retained_io_polls` (not
   on something else), the contention run must pass 8 of 8; then the suite (A3) and push.
1. Read the light jobs (ids under Evidence): base run must fail on turns (A1), head run passes
   (A1, A2), the no-wake mutant fails (A2), suite at head (A3).
2. As each holder lands the lead widens the set; then merge main, light build first, and only then
   any exclusive measurement.

Messages: msg-1, msg-2 (lead): answered, B1-B3 resolved as ruled; main merged at Detent:24e58ef5
and built first (261201-014655-a6a438). msg-3 (lead, B4): done as ruled: the owner-loop change and
the add_test are committed on the branch although both files are held; correctness is proved with
light jobs; exclusive runs wait for the widened set and the merge.

## Blocked on

Nothing. B4 (file set, msg-492) ruled in msg-3: commit now, the set widens as the holders land.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | <no evidence yet> |
| A2 | <no evidence yet> |
| A3 | <no evidence yet> |

Queued at Detent:f64123ed (head) and Detent:2bdbc4b3 (test only, main's owner loop), all after
the merge build 261201-014655-a6a438:
- A1 base, --fails-without: 261201-015147-3ecf0c (2bdbc4b3; must fail on turns).
- A1/A2 head: 261201-015718-6c39c7.
- A2 mutant (no Peers wake), --fails-without: 261201-015721-8d609b.
- A3 suite at head: 261201-015723-6e2089; CI after the push.
Cancelled (superseded by the commit): probe 261201-015551-147f45.

Probe jobs (not evidence): 261121-131854-a90774 (build, consensus a73c6e3 cascade),
261121-131855-852b66 (check_pins at the same commit): failed, 3 mismatches, as B2 predicts:
completion d8b538c declares task 18eb516, http_lib c813531 and reactor ab69cf2 declare bdafa5f,
the manifest pins 95798a0. The build job failed at configure: `completion::asio` not built (B2).

## Result

None yet.

## Rulings I made

- R2: the fix and its counter edit src/detent_authority/service_runtime.cc, held, under msg-3's
  ruling (owner-loop change committed although held). The condition is `busy() && active`, not
  any I/O in flight: only a busy Core refuses every input until a completion that wakes the owner;
  other refusals (output, maintenance, pressure) can clear within a turn and keep the poll.

- R1: the probe commit Detent:eab1d2d9 edits cmake/dependencies.json, outside the file set, because
  the assignment names the pin bump; it moves journal, completion and task with consensus because no
  consensus main commit past 0acfaff pins the journal Detent pins. Reverted at Detent:810d2d31.

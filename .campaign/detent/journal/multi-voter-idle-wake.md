# multi-voter-idle-wake: journal

State: waiting on jobs 261201-050224-5d9ea9 (build) 261201-050226-1d85ee (A1/A2)
261201-050228-53e14d (mutant) 261201-050242-850dea (contention) and CI run 46653061885 at
Detent:b00d8581; blocked on lead for test_daemon_stop (B5).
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

Session 6 (2026-12-01): results at Detent:91d95f86: idle test 261201-041326-ff4916 passed;
mutant 261201-041301-0a6a24 failed on the counter (node 0: 102 polls, node 2: 17); contention
261201-041334-f10439: turns in bound and 0 polls in all 8 runs, but a4 failed the old burst rule
(16 x 200, 14 x transport failure, 18 x 503) and b3 passed with 39 of 48. Burst rewritten at
Detent:b00d8581: every 503 and every failed connection is retried with the same nonce or contents
until 25 s (a same-nonce open and a same-content transaction return the original outcome), outcomes
named ("503 admission_full", "timeout", the exception's class), no 0; rounds of 48 writes repeat
(<= 8) until each follower's new /v1/health `peer_retained_io_turns` (turns that ended with a
retained input while the Worker persists) is nonzero, which proves the state was exercised;
`peer_retained_io_polls` must be 0. Turn bounds unchanged (D152).
test_daemon_stop (CI run 46644208266, all 7 platform jobs; main green): the lone voter's leader
wait ends before the test's SIGSTOP lands. Probe 261201-050028-69d3a4 (this Mac): launch to
ready 344-415 ms at the head vs 909-1586 ms with next_deadline() removed from the idle sleep;
the test passes 5/5 both ways here (slow F_FULLFSYNC), fails 3/3 attempts on CI's fast disks.
Cause: the idle sleep now ends at the Worker's next deadline, and X5 makes a lone voter's
election due at once, so it elects as soon as its vote is durable. Fix is outside the file set: B5.

## Next

0. Read the jobs at Detent:b00d8581: 1d85ee passes (A1, A2: both followers' turns > 0, polls 0);
   mutant 53e14d fails on `peer_retained_io_polls`, not on turns or acknowledgements; contention
   850dea passes 8 of 8; CI 46653061885: only test_authority_daemon_stop may fail (B5), and the idle
   test must pass on Linux and the sanitizers (followers exercised on fast disks).
1. After the lead rules B5: fix daemon_stop as ruled, light build, daemon_stop job, suite, push.

Messages: msg-1, msg-2 (lead): answered, B1-B3 resolved as ruled; main merged at Detent:24e58ef5
and built first (261201-014655-a6a438). msg-3 (lead, B4): done as ruled: the owner-loop change and
the add_test are committed on the branch although both files are held; correctness is proved with
light jobs; exclusive runs wait for the widened set and the merge.

## Blocked on

B5 (test_daemon_stop, files outside the set): both halves of tests/detent_authority/test_daemon_stop.sh
(SIGTERM during the leader wait; chmod 000 during the leader wait) need a lone voter's leader wait to
stay open after "listening" long enough for the shell to act; on main it lasted ~1 s because the
idle sleep ignored the election deadline. No configuration holds a lone voter's election (X5).
Options:
1. Recommended: extract main.cc's leader wait (loop + "stopped before startup completed" +
   failure cause) into one detent_cli function over has_leader/failure/stop predicates, unit-test
   its three exits deterministically, and keep the shell test for the signal path with the
   handlers installed before the pidfile is written and the signal sent at the pidfile. Files:
   src/detent_authority/main.cc, src/detent_cli/daemon.{hh,cc} or a new detent_cli file, a unit
   test, tests/detent_authority/test_daemon_stop.sh, its CMakeLists entry.
2. Shell only plus main.cc: handlers before the pidfile, signal at the pidfile, more attempts.
   Still a race (pidfile to ready is tens of ms on fast disks); weaker than main's.
3. Exclude lone voters from next_deadline(): rejected, it restores a ~1 s startup delay
   (probe above) to keep a test window open.
Earlier: B4 (file set, msg-492) ruled in msg-3: commit now, the set widens as the holders land.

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

- R3: the burst's proof of exercise is a counter, not a write count: /v1/health gains
  `peer_retained_io_turns` beside `peer_retained_io_polls` (same file as R2). All writes must
  still be acknowledged within 25 s.

- R2: the fix and its counter edit src/detent_authority/service_runtime.cc, held, under msg-3's
  ruling (owner-loop change committed although held). The condition is `busy() && active`, not
  any I/O in flight: only a busy Core refuses every input until a completion that wakes the owner;
  other refusals (output, maintenance, pressure) can clear within a turn and keep the poll.

- R1: the probe commit Detent:eab1d2d9 edits cmake/dependencies.json, outside the file set, because
  the assignment names the pin bump; it moves journal, completion and task with consensus because no
  consensus main commit past 0acfaff pins the journal Detent pins. Reverted at Detent:810d2d31.

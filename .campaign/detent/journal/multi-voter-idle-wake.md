# multi-voter-idle-wake: journal

State: waiting on probe job 261201-030203-32b63d (attributing the suite failure's extra turns)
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

## Next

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

- R1: the probe commit Detent:eab1d2d9 edits cmake/dependencies.json, outside the file set, because
  the assignment names the pin bump; it moves journal, completion and task with consensus because no
  consensus main commit past 0acfaff pins the journal Detent pins. Reverted at Detent:810d2d31.

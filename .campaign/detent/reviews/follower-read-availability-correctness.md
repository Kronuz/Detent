# follower-read-availability review: correctness

Commit: 612b25f77a0d
Verdict: CHANGES
Date: 2026-12-26

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

## Evidence I relied on

- Suite 261226-051412-d5ea22 at 612b25f (exit 0) and crash model 261226-051408-2388b7,
  261226-051409-f4a0a6 (exit 0): A3's suite and crash model; not rerun.
- A1 fails-without logs, read whole for their FAIL lines (each a mutant on 1ec1bb3; core.h and
  read_lease_test.cc are unchanged since, so they still count): 910c0b keepalive-no-probe, 39e656
  ack-at-full-step, 05c661 refusal-unacked, 4185f3 refusal-any-start (read-answers); 0eb64a
  reads-wait-persist, 559b54 applied-waits-persist, 220ced deadline-waits-persist (read-follower).
  Each FAILs the value check of its row.
- Still queued, not relied on: fc57a9, 65df8a, 8172a4 (read-counts-non-voters at consensus:643feab;
  I checked the mutant's diff is the one-line `acknowledged()` change and that the learner check at
  consensus_test.cc:1644 must fail on it: the learner's ack plus the leader's own makes the quorum of
  2), 11cb0f, 1838f3, ca25db, 1288b8, e13381, 4b189d.

## What I checked myself

- core.h diff, every changed site: `credit_answer`'s new ack (core.h:1769), `acknowledge_read`'s
  `<=` (core.h:1835), `needed_probe` newest (core.h:768), keepalive probe (core.h:1999),
  `ready_reads` guard (core.h:2087), lease_step's `ready_reads` (core.h:377), Applied (core.h:1131),
  `lease_tick`'s `expire_reads` (core.h:894), `next_deadline` while busy (core.h:434), and the
  Worker's consumers (worker.h:955-966 lease_step only with `lease_drift`; worker.h:628/641 busy
  Ticks; worker.h:932 action-count bound 2·reads + 5·members + 16 + batch_entries, which a lease
  step's ReadReady/ReadIndexResponse per read and a lease_tick's Reject per forwarded read fit).
- Within one start the rule is sound: probes are `token()` at admission (core.h:1290), monotonic
  within a Core; a frame carries a probe of a read already admitted; `read.term == hard_.term` and
  the callers' `response.term == hard_.term` (core.h:375, :1782) exclude stale terms; a held answer
  re-stepped re-inserts into a `std::set` (no double count) and reaches only reads admitted before
  its frame left; learners get probe 0 (`is_voter`, core.h:771) and are not counted (core.h:777).
- Across starts it is not (F1). Probes, from
  `.scratch/detent/review-follower-read-availability-correctness/` (`probe.sh` injects
  `cross_start.inc` into a fresh checkout's test/lazy_noop_test.cc and runs its two cases):
  - 261226-074440-8a05c1 at 612b25f (7a8229 was cancelled when the head moved): `review-cross-start`
    FAILs: "probe: term 1, held answers 1, old probe 44, W at 4, read 500 READY at 2" and "FAIL an
    answer to the previous start's frame confirms no read of the reopened start (stale read below W
    at 4)". F1 confirmed: a linearizable read returns index 2 after W committed at 4.
    `review-stale-term` (the ruling's stale-term check, which consensus_test.cc:1638-1646 does not
    make) passes.
  - 261226-062409-8d9ce2 at main 9093b49: both pass, "read 500 pending" (main acks an exact token
    match only; old probe 44 did not collide).
  - At the fix head db609b5: 261226-065445-e6cc82 passes `review-cross-start` ("read 500 pending")
    but FAILed `review-stale-term`'s control. That was my probe's fault, not the fix's: its
    fabricated answers carried no `start`, which the fix rightly refuses. The control now echoes
    the frame's start. Rerun 261226-080112-8fb858 at db609b5 passes both cases (exit 0).
- A2's harness (append_overlap_test.cc:326-375): delay is taken-to-ReadReady in simulated time; the
  denominator is every read the follower's Worker accepted, including those rejected or never ready,
  and the drain after the window lets late reads finish; seeds 20261213, 1, 2 seed the persist
  latency draw (distinct runs); l_L = 978 is printed beside it. Honest for reads taken (N2).
- Busy admission (risk 3): `handle(Read)` (core.h:1276) and the Worker's plan are unchanged; the
  leader's `limits.reads` refusal (core.h:1289) is unchanged; only completion is earlier.
- CI at 612b25f: failed. linux-tsan: consensus_transport_founding, _rotate_held-server (also fails
  on main's run 51857835957), _rotate_stream-both; macos-x86_64: transport_connection
  `read_slowly` assert (connection_test.cc:1095). All transport tests; none touch reads. Unattributed (N4).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | A success from an earlier start of the same term confirms a read of the reopened start. A leader that reopens its closed term (`reopen`, core.h:413; `lead()` at Start, core.h:869) is a new Core whose token counter restarts (`next_token_ = 0`, core.h:2118). `credit_answer` acks every success of the term whatever its start (core.h:1769) and `acknowledge_read` now confirms every read whose probe is at or below the echoed one (core.h:1835), so any delayed success to the previous start's frame (probe p_old) confirms every new read with probe <= p_old, which are the reopened start's first reads. That answer may predate the read; meanwhile the other voters may elect term T+1 and commit W, and the reopened leader returns ReadReady below W: a stale linearizable read. read-lease.md "Why each is safe" argues "a success answers a frame of the term, so of this leadership", which a same-term reopen breaks, and the next sentence concedes other starts' tokens restart. | core.h:1769, :1835, :2118, :869; probe 261226-074440-8a05c1 FAILs (`review-cross-start`, read READY at 2 below W at 4); main twin 261226-062409-8d9ce2 passes | Ack only an answer echoing this start, success or refusal: `if (response.start == start_) { acknowledge_read(...); }` (one rule, the refusal rule already there; tests that fabricate answers without `start` then pass it). Alternatively keep the success leg but compare probes only within this start. Test: `review-cross-start` (or its read_lease_test equivalent) in the suite, with a mutant restoring `response.success ||`, fails-without. | a read's ack proves leadership after its admission | |
| F2 | no | defect | main | The same hole at main, narrower: main acks a success of another start on an exact token match (`read.probe == probe` in `receive_answer`'s unprompted-success branch). Closed by F1's fix; a hunt row if F1 is fixed otherwise. | main core.h `acknowledge_read`; probe 261226-062409-8d9ce2 prints both probes | F1's fix | a read's ack proves leadership after its admission | |
| N1 | no | gap | this branch | The lead's ruling asked the keepalive check for "a learner, or a stale term" making no read ready; consensus_test.cc:1644 checks only the learner. The gate is the callers' term check (core.h:375, :1782), unchanged here. | consensus_test.cc:1638-1646; probe `review-stale-term` passes in 8a05c1 | Add the stale-term answer to the test. | | |
| N2 | no | gap | this branch | A2's 95% counts reads the follower's Worker took; reads refused Busy while the follower persists (the follow-up, msg-1558) are not printed, so "9 taken" at 300-600 ms hides how many were asked. Print attempts beside taken. Small n: 95% at 9 reads means 9 of 9. | append_overlap_test.cc:328-331, :365 | Print attempts. | | |
| N3 | no | gap | this branch | Two changed sites have no mutant: lease_step's `ready_reads` (core.h:377) and `next_deadline`'s busy `forwarded_deadline()` (core.h:434). read-answers' "answered Ready at once" and read-follower's next_deadline check do check them by value. | core.h:377, :434; test/read_lease_mutants.py | Optional mutants. | | |
| N4 | no | gap | main | CI red at 612b25f on transport tests only (tsan founding, rotate_held-server, rotate_stream-both; macos-x86_64 connection read_slowly); rotate_held-server also fails on main. Not this lens's, but the land gate needs it attributed or rerun. | CI run 51939712483 vs 51857835957 | Rerun the failed jobs. | | |
| N5 | no | nit | this branch | "Reads while persisting" holds only with leases: the Worker calls `lease_step` only when `lease_drift` (worker.h:955); without leases a busy leader still holds answers (D15). The section sits in read-lease.md, but one clause saying so would stop a reader assuming it for unleased groups. | worker.h:955-966 | One clause in read-lease.md. | | |

## Not run

- A2 arms and A1's remaining jobs (queued): not read; my A2 judgment is of the harness code only.
- A leased variant of the cross-start probe (lease_drift on, the reopened leader's TimeoutNow guard):
  the ack path at core.h:1769 does not depend on `held_`, so I did not build one.
- Membership change while a read is pending (a learner's earlier ack counting after promotion):
  pre-existing at main (main also inserted any source), outside this diff.

# voter-read-freshness: journal

State: waiting on jobs 261216-030946-cd81a9 261216-030946-2d2f87 261216-030947-e40ebd 261216-030957-e8ccba 261216-030959-047683 261216-031002-d14827 261216-030947-911d0f 261216-030947-b5dc2f 261216-030947-18dac6 261216-030948-065b41 261216-030948-a32e8e 261216-030948-76ba53 261216-030948-3766d1 261216-030949-e7acd1 261216-030949-d161bb 261216-031005-ea872f 261216-031008-492f5e
Quest: .campaign/detent/quests/voter-read-freshness.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- D220 (Blocked 1, option a), Detent:b06ea6f7: `retained_io_turns` counts a turn where Peers retains an input or `Worker::held()`; test_authority_multi_voter_persist unchanged. Builds only against consensus fbb69f5 (fix/worker-held, local, not yet pinned): every job until the lead's pin bump carries `--ref CONSENSUS=/Users/kronuz/code/Kronuz/consensus@fbb69f5` and a FetchContent override (.scratch/vrf-held/build.sh, its own tree .scratch/build-held; service_mutant.sh takes SERVICE_MUTANT_CMAKE_ARGS and SERVICE_MUTANT_BUILD).
- Mutants Detent:e48ed642: four trailing-*-refused; lease-unchecked, parked-next-trailing, parked-next-unleased regenerated for the gate (the old patches no longer applied). output-untaken applies unchanged (its job a787aa stands).
- Probe 261215-211504-54477e (no criterion, at Detent:4c33ba70, code e48ed642) passed, read whole: trailing phases open (1 wait in 375 asks, 0.97 s, all 200), layouts (1/125, all 200), file (1/225, all 404), idle next (1/50, all 204), frames next (1/670, all 200), `lease_waits` 5; read_lease, cut-off, seal_stamp, service passed; multi_voter_persist 3 of 3 (D220).
- A2 fails-without at Detent:0472eaa8 (consensus ref fbb69f5): lease-unchecked 261215-223411-24f027 (read_lease), parked-next-trailing 261215-223416-25e8f6 (seal_stamp), parked-next-unleased 261215-223420-17fe3e (cut-off), trailing-open-refused 261215-223425-4241f2, trailing-frames-refused 261215-223429-74cef3, trailing-idle-refused 261215-223433-1b3fca, trailing-history-refused 261215-223437-3273c8 (read_lease each).
  All seven read whole, each killed by its own site's check: lease-unchecked (stopped: the resumed follower answered 200 on queued frames), parked-next-trailing (seal_stamp "authority parked": seal None), parked-next-unleased (cut-off: parked Next refused after 29 s), trailing-open-refused (open 503 source_not_leader after 344 asks), trailing-frames-refused (frames next 503 after 146), trailing-idle-refused (idle next 503 after 49), trailing-history-refused (layouts 503 after 98).
- Branch not pushed: CI builds at the pin (047bffa), which lacks `Worker::held()`; push after the pin's merge.
- Not submitted until the pin (ruling 48): soaks (read_lease x12, seal_stamp x8), A3 branch x2, A5 x7, `campaign verify`.
- Superseded, for the lead to cancel (my `campaign job cancel` was refused by the permission classifier): 261215-170717-7bf7cb 261215-210112-1c4e77 261215-210115-b03e3b (running) 261215-210121-59220e 261215-210152-7bbfeb 261215-210154-660f24 261215-210156-dd59c5 261215-210158-f55b80 261215-210229-8e0557 261215-210231-d4daff 261215-210233-acf404 261215-210236-1d3cf9 261215-210238-b1bad4 261215-210240-2ac434 261215-210243-31273a 261215-210209-a943e2. Kept: the A3 band at main 261215-210159-3b1dac 261215-210200-d8e101.

### Round 8: main merged at consensus fbb69f5 (session 13)

- Main merged, Detent:a7d00422 (no conflicts; main changed cmake/dependencies.json to consensus fbb69f5, test_frames_service, reader tests, campaign files; no src/ or tests/detent_relay change). No override left: every job builds at the pin; .scratch/vrf-held and the slot's build-held, build-mutant-held, build-consensus-main trees deleted.
- A3 main band 3b1dac/d8e101 stands: main's measured code changed only by consensus 047bffa..fbb69f5, which adds `Worker::held()` (an inline accessor main never calls), a doc line and a test.
- Mutants: the seven A2 fails-without at Detent:0472eaa8 (consensus fbb69f5) ran the same code the merge has; not resubmitted unless the brief names them.
- Finding, read whole: F1 fails-without 261215-170721-a787aa did not kill output-untaken ("MUTANT SURVIVED", test_relay_read_lease passed); the journal's "stands" was wrong. Cause, read from service_runtime.cc:2426-2475: every Node call after the flush leaves a waiter (`pending`, `read_count`, `preparing`), which makes the pass `transient`, so the owner sleeps 1 ms, not to its next deadline; dropping `output_pending` costs at most that 1 ms, under the test's 20 ms p50 bound (head: leader `/v2/read` p50 1.76 ms, probe 54477e). Probe 261216-003703-ec9dd6 measures it: idle samples at the head and at the mutant, paired x2. Ruling 49.
- Jobs at Detent:b6b56596 (code a7d00422): A2 service x20 261216-003626-17df08, read_lease x12 261216-003630-206d4e, seal_stamp x8 261216-003633-124af3; A3 branch (strict, vrf-lease2) 261216-003636-75cfa0 261216-003640-89213a; A5 forced probe 261216-003643-ae5e2f, partition x50 261216-003646-441a24, TSan 261216-003649-0d472d 261216-003653-ec205a, failover x50 261216-003656-57093f, TSan 261216-003659-314a93 261216-003702-1a3695; verify native 261216-003706-b749f3, pins 261216-003707-f1ef78; probe F1 261216-003703-ec9dd6.
- Superseded, for the lead (not cancelled here): 261215-210112-f482a6 (pins at efe739cc), 261215-210115-b03e3b (A3 branch at efe739cc), 261215-170509-8eade6 and the A5 seven at 3df99f70 (ran other code). Obsolete mutants of the deleted round (patches gone, ruling 38): 261207-010952-a9ff71 261207-010954-006d19 261207-010957-5033c3 261207-011000-b69a2d.

### Round 9: G1 (msg-10), output-untaken (msg-9) (session 14)

- Round 8 read whole, all exit 0 at Detent:b6b56596: A2 service 0/20 (17df08), read_lease 0/12 (206d4e), seal_stamp 0/8 (124af3); A5 forced probe 8 of 8, 32 agent convergences 2.3-3.4 s (ae5e2f, out/converged.log), partition x50 0 failed (441a24), TSan 0/25 + 0/25 (0d472d, ec205a), failover x50 0 failed (57093f), TSan 0/25 + 0/25 (314a93, 1a3695); native 249 tests, 248 passed, test_local_trusted_paths skipped (b749f3); pins 0 mismatches (f1ef78).
- A3, strict, branch 75cfa0 89213a against main 3b1dac d8e101 (333/s, 20 s, 6,660 requests a phase, every answer 200/204, lease_refusals 0):
  - Follower Open p99 (gate main + 5 ms): main 11.83/11.97, branch 11.86/12.10 ms: +0.08 ms mean. Met.
  - Network round (gate: none): leader CPU per follower-served Open 21.0/21.0 us main, 22.5/27.0 us branch (the round's era paid ~440 us); no Open or Next waits on the leader. Met.
  - Leader-served Open leader CPU (gate main + 10%, main 830.3/836.3 us, 5.53/5.57 s, spread 0.7%): branch 1034.5 and 704.2 us (6.89/4.69 s), mean 869 us = +4.3%, the runs -15.5% and +24%. Follower-served Open cluster CPU (D187(2): within +10% of main's leader-served cluster 857/860 us, 944 us): branch 895 and 1,040 us, mean 968 (+12.7%). Each branch run has one phase ~1 s of target CPU slower with its service p50 doubled (75cfa0 leader-served 1.23 ms, 89213a follower-served 1.20 ms, vs 0.61-0.83 elsewhere): host noise, the same code in both. Not decided at two runs; round 9's two branch runs add two more.
  - Not gated, recorded: Next under writes costs more, in both runs alike: leader-served leader CPU 518/521 -> 632/638 us per Next (+22%); follower-served cluster 559/658 -> 916/916 us (+50%: target +150, leader +90, other follower +45 us); write p50 116-128 vs 131-133 ms. Layouts leader-served 1,350/1,550 -> 1,800/1,800 us (0.27-0.36 s over 200 requests, at the 0.01 s CPU resolution).
- F1 probe 261216-003703-ec9dd6 (head vs output-untaken, A B A B, 12 idle samples each), pooled p50: lone voter `/v2/read` 1.08 ms head vs 2.29 mutant (P(mutant > head) 0.89; head A/A 1.15/1.03), group leader `/v2/read` 2.26 vs 2.70 (0.80); controls that do not take the path (layouts, Open at follower, leader, lone voter) 0.34-0.59. output_pending stays (msg-9).
- G1 (msg-10), Detent:b55db9f6: `Task::trailing` is (applied, until): `held_back` reads `lease_until(max)` once as the wait begins, `still_trailing` refuses at that end, the frames and history sleeps end there. Test `test_relay_follower_trailing` (in-process, the sync seam holds one follower's state syncs while the leader writes; driver `test_relay_read_lease.py --follower-trailing`, configs from `Run.configure`): an Open and layouts at the follower each wait (`lease_waits` moves) and refuse 503 `source_not_leader` / `not_ready` within 1,227 ms of the send; released, both answer 200. Mutant trailing-lease-live (the live re-read). Design doc: Answer gate Trailing row and paragraph, "Kept" output_pending with the probe's numbers. output-untaken.patch deleted.
  - Class, one line: a wait is bounded by one lease, read when it begins. Sites: frames tasks (Open, a Next's frames, the idle/seal 204: one `still_trailing` at the loop's top) and history tasks (layouts, files: the `history_trailing` revisit); each site's sleep bound. Value tests: Open (frames) and layouts (history), each timed.
  - New file outside the file set: tests/detent_relay/test_relay_follower_trailing.cc; asked the lead to add it (msg-1314).
- Probes at b55db9f6 (no criterion): trailing x6 261216-025448-6b31f2 6 of 6 failed, the Open "answered 0" after 4-6 ms: the harness's `wire()` spins a fixed count of turns, so an owned-stream reply that waits read as no reply. Fixed in the test, Detent:f7e154fc (plays the stream up to 10 s). Mutant 799e71 ran the same broken test: void.
- Jobs at Detent:b049007e (code f7e154fc): A2 service x20 261216-030946-cd81a9, read_lease x12 261216-030946-2d2f87, seal_stamp x8 261216-030947-e40ebd, follower_trailing x12 261216-030957-e8ccba and once verbose 261216-030959-047683, fails-without trailing-lease-live 261216-031002-d14827; A3 branch (strict, vrf-lease2) 261216-030947-911d0f 261216-030947-b5dc2f; A5 forced probe 261216-030947-18dac6, partition x50 261216-030948-065b41, TSan 261216-030948-a32e8e 261216-030948-76ba53, failover x50 261216-030948-3766d1, TSan 261216-030949-e7acd1 261216-030949-d161bb; verify native 261216-031005-ea872f, pins 261216-031008-492f5e. The seven A2 fails-without at 0472eaa8 stand (brief does not void them).
- Superseded, not cancelled: probe 261216-025449-799e71 (ran the broken test); round 8's jobs at b6b56596 (finished).
- CI at a5fe01bb (lead's, not this quest's code): Release install fails `clean_install` on Linux x86_64/arm64 and FreeBSD, the installed prefix has `share/detent/rpm/*` that expected/*.txt lacks; frames-service-race's run 49706687874 fails the same way (main's). RPM: the openSUSE mirror answered 403 (infrastructure). Release services was queued.
- Probes at f7e154fc: trailing x6 261216-030130-da4829 0 of 6 failed (slowest 9.4 s); mutant 261216-030130-28ce53 killed exactly as G1 describes: "open answered 503 outcome_unknown after 5000.37 ms, 1 waits".

## Next

1. Read round 9's jobs whole (State's ids); A3's four branch runs (75cfa0 89213a 911d0f b5dc2f) against the band 3b1dac d8e101; paste the brief's Evidence table; name each correctness finding's confirming job.

Earlier jobs (fix round 1, code Detent:9977d062, head Detent:3936d1a5; main is 543cc8eb, the same code as af3f869c): check native 261207-010710-b0ca96, pins 261207-010710-711f84. A2: test_relay_service x20 261207-010944-5129ca; mutants confirmation-skipped 261207-010947-7f0eed, late-joins-round 261207-010949-b6d357. F1/N1/F3: round-output-untaken 261207-010952-a9ff71, behind-polled 261207-010954-006d19, session-gate-skipped 261207-010957-5033c3, parked-next-unrefused 261207-011000-b69a2d; test_relay_read_round x12 261207-011002-625f51. A3 (invalid, M1): main 261207-011006-adaf81 261207-011011-f8adf4, branch 261207-011008-92b789 261207-011013-9e21d2. A5: forced probe 261207-011016-0d5429; partition x50 261207-011018-e9e2af, TSan 261207-011021-c1f02e 261207-011023-a92559; failover x50 261207-011026-61a31e, TSan 261207-011028-826e89 261207-011031-6960e8. Root cause (no criterion), still queued: frames_service + cut-off at main 261207-011034-d8bc7b and at the fix 261207-011039-5d96c6; test_relay_service x8 at main 261207-011041-47a113.

## Messages

- msg-10 (lead, G1 option 2): done at Detent:b55db9f6, Round 9. Each wait snapshots its lease end as it begins and refuses there; test test_relay_follower_trailing (follower Open and layouts), mutant trailing-lease-live; design "Answer gate" reworded ("at most to the lease's end read when the wait began"). A wait re-armed after the application moves reads a new end (ruling 50).

- msg-9 (lead ruling 49, output-untaken): output-untaken.patch deleted (Detent:b55db9f6). Probe ec9dd6 ran: output_pending saves ~1 ms at the leader's ReadIndex (lone voter `/v2/read` p50 1.08 vs 2.29 ms, group leader 2.26 vs 2.70), beyond the A/A spread (0.12 ms), so it stays, cited in the design's "Kept". F1 is confirmed by its value tests (idle /v2/read bounds in read_lease 206d4e and native b749f3).

- Lead (converge ruling, D220/D221 as the class's design; design reviewer on e3b2b905; submissions may refuse until a design APPROVE): none refused. Main was merged and every round-8 job and `campaign verify` was accepted at Detent:b6b56596 (ids under Round 8); the branch is pushed (Detent:c9464958). If the converge hold stops them from running, these are the jobs to keep; nothing was worked around.

- msg-8 (lead ruling, F1 site 3, v1 session reads): recorded. Site 3 is covered by the shared condition (`Node::output_pending` in the owner's sleep) and its mutant output-untaken (killed through site 2 by test_relay_read_lease, job 261215-170721-a787aa); no v1 value test (D190: v1 sessions go with namespace-s6-authority-delete).

- msg-7 (lead, D212 option 1: consensus-append-answer-overlap, then rerun the probe, A2/A3/A5 and the mutants): main merged at consensus 047bffa (Detent:f03f62cf); the probe, A2/A3/A5, the mutants and verify are submitted at the head (Doing, session 10).

- msg-1022 (lead: probe failed, band died on `ports`, branch measures skipped): band fixed and passed (e500e9 6422d5 6f80e7 7ba5fd); the behind failure is attributed by probes af3e30 and 2a6c57 to consensus answering appends only between persists: Blocked on 1. Branch measures and evidence wait for its answer.

- msg-6 (lead: Lease design accepted, D192; park until consensus-read-lease lands and its pin): consensus-read-lease landed (consensus:3b0552b, main consensus:83cb64e); the implementation is built against consensus main through a FetchContent override while the pin's home is decided (Doing, session 8).

- msg-5 (lead: L5 settled, D191, bounded-stale follower answers; update USAGE and the authority reference): done at Detent:538a3b47 (USAGE:203 and its two site copies, the authority reference's session and history paragraphs, namespace-s8, the failover discovery bound).

- msg-4 (lead: Lease review running; consensus-read-lease created, this quest after it; park): parked until the verdict (CHANGES), then this fix round. The consensus quest as created predates the fix: the proposal below supersedes its design points (L1-L4, L6, N2, N3); the pin bump in cmake/dependencies.json stays the lead's.

- msg-3 (lead, D187(2) and (3)): folded into design "Cost model" and Evidence A3. Under D187(2) the follower-served case misses at every follower gather (cluster 1,517-1,631 us per Open vs 879; the serving follower's per-task part alone 981): Blocked on 1, for the owner. (3) noted: 5d96c6 and 47a113 ran (done) before the fit.

- msg-2 (lead, push after the macOS rerun of CI 47787517387): that rerun is green; the branch is pushed once the gather's value is set from the G1 fit (one CI run, not two).

- msg-1 (lead, on Blocked 1-2): (2) A1 now cites D185 with D145 (Evidence). (1) Took option (a): the gather is drafted as a lifecycle table in docs/design/voter-read-freshness.md "Gather" for the design check, values pending the clean A/B; the consensus probe change is the proposed quest below; (b) and (c) left to the lead.

## Blocked on

(none) Closed: 1 by D220 (option a: `Worker::held()`, Detent:b06ea6f7; the pin bump is the lead's), 2 by D221 (option a: one wait state, Detent:bf08f24f).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | D185 (design approved at round 2), D145; docs/design/voter-read-freshness.md |
| A2 | fails-without done at Detent:0472eaa8 (consensus fbb69f5), all killed: lease-unchecked 261215-223411-24f027, parked-next-trailing 261215-223416-25e8f6, parked-next-unleased 261215-223420-17fe3e, trailing-open-refused 261215-223425-4241f2, trailing-frames-refused 261215-223429-74cef3, trailing-idle-refused 261215-223433-1b3fca, trailing-history-refused 261215-223437-3273c8. Soaks at b6b56596 (pending): service x20 261216-003626-17df08, read_lease x12 261216-003630-206d4e, seal_stamp x8 261216-003633-124af3 |
| A3 | band at main 31f7b934: 261215-210159-3b1dac 261215-210200-d8e101 (done); branch at b6b56596: 261216-003636-75cfa0 261216-003640-89213a (pending). F1: output-untaken survived (a787aa, ruling 49); probe 261216-003703-ec9dd6 (pending) measures its cost |
| A5 | at b6b56596 (pending): 261216-003643-ae5e2f 261216-003646-441a24 261216-003649-0d472d 261216-003653-ec205a 261216-003656-57093f 261216-003659-314a93 261216-003702-1a3695 |
| A4 | docs/status/namespace-s8.md, site/src/content/docs/reference/http-api/authority.md |

## Result

Built: the read round (Detent:c49b09d4) and fix round 1 (Detent:5f6673f4, Detent:9977d062, Detent:c486377e). Tests: tests/detent_relay/test_relay_read_round.py, test_relay_service (A5, late_round), test_relay_cut-off; mutants in tests/detent_relay/mutants; measure tests/detent_relay/read_round_measure.py; design docs/design/voter-read-freshness.md.

## Rulings I made

1. The design doc is at docs/design/voter-read-freshness.md, outside the quest's file set, because the assignment names that path.
2. The round runs in consensus (follower ReadIndex forwarded to the leader), not as a service timer or lease; the service batches one read per owner pass.
3. Sessions refuse with `source_not_leader` (the agent already rotates on it, no client change); layouts keep `not_ready` per the contract.
4. Version 1 sessions and member reads stay leader-only through an explicit role check, so the consensus change alters nothing for them.
5. Answered review V1-V5 in the design text; V6, V8, V9 recorded as notes (V6 is the owner's, user-visible); V7 folded in as the Rest paragraph.
6. Layouts refuse `503 not_ready` for every round failure (one name per route, the contract); sessions map the consensus reason through `read_failure`. A round whose `election_max` passes is a consensus `NotLeader`, so sessions answer `source_not_leader` there (design table updated).
7. Confirmed layouts return to the head of the request queue and answer there, one per pass, as before the round.
8. The V5 test lives in test_relay_service (`late_round`, run before any relay so only its requests make rounds) and proves the invariant by the follower's round counters, since tests/detent_authority is outside the file set. The isolated-leader quest's coordinator test (test_namespace_coordinator) is not ported: it tested the dropped client rotation, and the file is outside the set; the forced probe covers the agent end to end.
9. `history-not-gated.patch` is deleted: the `serving()` gate it mutated is gone; `confirmation-skipped.patch` mutates its successor. `absence-trusted.patch` was already stale at main (does not apply) and is left.
10. The forced probe and soak scripts run from .scratch/vrf (copies of managed-failover-isolated-leader's build-sys.sh and probe-at-leader.sh).
11. A confirmed v2 Next refuses `503 not_ready`, parked or new, while `serving()` is false, as main did. The design had dropped it ("nothing while parked"; the bound "plus the rest of its wait_ms"), which broke test_relay_cut-off (relay-mirror-idle-wake F1) and lengthened a parked Next at a cut-off voter from `election_max` to `wait_ms`. Restoring it only shortens a bound and keeps main's behavior; the design doc and the failover discovery bound say so.
12. F1 is fixed by one sleep condition (`Node::output_pending`), not by a wake after the round alone: it covers the whole class of Node calls after the flush.
13. The fails-without runs are mutants at the fixed commit (one patch per fix, run by `service_mutant.sh PATCH TEST`), since the new test does not exist at the unfixed commit.
14. Run.voters takes a group size (1 = a single voter, no peers), so test_relay_read_round checks the single voter's round in the same harness.
15. A request at a cut-off voter that arrives while a round flies waits for the next round, so it refuses within two rounds (2 x `election_max`), as the design's "at most two rounds" says; test_relay_read_round bounds it at 5 s.
16. The G1 fit's high point moves from 50 ms to 5 and 10 ms leader gathers: at 50 ms the measure's one principal holds ~17 Opens at once, past `per_principal_controls` (8), and 56% were refused, so the point measured another load. The measure itself (16 threads, one principal) stays as the main band ran it.
17. A3 is not submitted and the gather values are not set: D187(2)'s follower reading fails at every follower gather the p99 gate allows, so an A3 round now would only re-show the miss.
18. The lease lives in consensus (grant, track, compute); the service only checks `lease_until(applied)` against a fresh clock after composing each answer. The safety argument rests on the vote guard, transfers and the Core clock, all consensus's.
19. A follower anchors its lease at its own answer's send, echoed by the grant, not at the grant's arrival: no cross-host clock comparison, and a grant queued behind a stop extends nothing.
20. Refusal names stay today's (sessions `source_not_leader`, layouts and parked Next `not_ready`), and a task never waits for a lease: no client change.
21. Version 1 sessions, `/v2/read` and result lookups keep the leader's ReadIndex, unchanged: D189's lease covers the routes the round covered.
22. L3: an abort after a TimeoutNow left steps the leader down (the review's second option), not a transfer-abort field on appends: aborts are rare, and the field would add to two messages and a rule at every voter. The review's first option as worded (Void ends once the target answers) also never resumes reads while the target stays cut off.
23. L4: the guard also runs from a leader's last instant as leader, so every exit from leadership is covered by one rule, not only Gone and LeaderGone.
24. N6: a membership change recomputes s_q and may lower U_L (no maximum kept): shorter is always safe, and grants already made are covered by adjacent quorums intersecting.
25. N3: the Core steps a Tick at max(now, tick), one rule with frames, rather than Detent reading the Tick after admit: it lives with the clock rule in consensus.
26. N7: macOS uses CLOCK_MONOTONIC_RAW.
27. N10: the Unconfirmed leader keeps `source_not_leader` (one refusal name per route), stated in the design.
28. The model's rule rows check the rules on small scenarios, not Raft; the consensus simulation is the test (as the review says). From round 2 it lives in the repository (docs/design/voter-read-freshness-model/), at the lead's direction.
29. R3: option (a), the leader waits until its clock passes s_g + E - d, with s_g the newest s_q granted (not the last grant's: a membership change can lower s_q, and the model's last-grant variant misses by 270 ms); k stays dropped. Why: see "Lease design fix round 2".
30. The R rows' fails-without runs are `--as-reviewed` jobs at the fixed commit, which pass only when the row catches the reviewed rule, not `--fails-without` at 23ea40b8: the model was not in the repository there, and `--fails-without` needs a criterion while A1 is a [decision].
31. Folded nits N-b to N-f into the design text; none changes a rule but N-c, which makes `lease_drift` with `Flow::pipeline` above 14 invalid (the ring of 16).
32. Every Next refusal is `not_ready` (main's, ruling 11), new or parked; only an Open refuses `source_not_leader`. The design's gate table said a new Next refuses `source_not_leader`; it now says `not_ready`. The agent rotates on both (`client.cc`: `not_ready` is Unavailable).
33. Files are gated by the lease too (main gated them with `serving()`; the round did not): the Outcome names files, and the check is one clock read.
34. An Open checks its lease before `open()`: nothing is composed from applied state, and a refusal after `open()` would leave a session to expire.
35. `lease_drift` is set in the runtime (`service_runtime.cc`), not in `service_options.cc`, which is outside the file set; Detent always serves leased reads, so it is not a configuration key.
36. The Ticks during replay stay at the Tick before Start (as they stayed at 0), so replay drives no election; the main loop's first Tick jumps to now, as before.
37. The lease left at each answer is a histogram (`lease_left_ns`), for A3's "lease time left at each answer"; `lease_ms` is the lease left at the applied state when health is published.
38. Mutant round-output-untaken is deleted with the round: no test kills it without rounds. `Node::output_pending` stays in the sleep condition (the design's "Kept"), covering proposals made after the flush.
39. F1's surviving site is the leader's ReadIndex (`/v2/read`, `/v2/result`); its value test is an idle `/v2/read` p50 in test_relay_read_lease, and output-untaken (dropping `output_pending`) is its mutant, superseding ruling 38's "no test kills it".
40. The A3 band is rerun at current main (consensus 047bffa): the consensus fix changes main's write path too, so the c9ec738b band (consensus 1c52e44) is not the same "before".
41. The A3 instrument is refrozen from the head (.scratch/vrf-lease2): the measure is unchanged; only the harness's voter config (SPKI pins) follows main.
42. A parked Next refuses at its member's lease end (`lease_until(max)`), not when its apply trails the lease; the design's answer-gate table gets a Trailing row.
43. D221's wait state is one field (`Task::trailing`, the applied index waited past) and one gate (`lease_gate`), for every site; frames tasks wait in the session list, layouts and files in `history_trailing`, since they leave the publisher queue to be answered.
44. A Next whose frames meet a trailing apply drops the export and composes again at the new applied index, not the dropped one: the newer state is the one the lease covers.
45. `lease_waits` (`/v1/health`) counts each gate that met a trailing apply, so the test proves each site met its window rather than assuming it.
46. A waiting layouts or file task answers `outcome_unknown` at its deadline or the stop, as the publisher queue it came from does.
47. Until the lead pins a consensus with `Worker::held()`, jobs build in their own tree (.scratch/build-held, .scratch/build-mutant-held) against `--ref CONSENSUS=...@fbb69f5`, so no slot tree keeps the override after the pin.
48. Only the mutant (fails-without) jobs run before the consensus pin: they hold until the code they revert changes, while every soak, measure and verify at an override build reruns once the pin's merge changes the build. The probe already showed the suite's targeted tests and multi_voter_persist passing at the override.
49. F1's fails-without cannot fail: `output_pending` saves at most the owner's 1 ms transient poll (every Node call after the flush leaves a waiter that keeps the pass transient), under any robust latency bound. F1 is confirmed by its value test, the idle checks of test_relay_read_lease in the soak and the native check, and the probe's measured cost; output-untaken.patch stays as the record of that bound. Lead's to rule whether it is deleted instead.
50. G1's snapshot is per wait: a task whose application moved recomposes and, trailing again, reads a new lease end. A snapshot kept for the request's life would refuse a Next parked for its whole wait_ms at its poll deadline after one early trailing moment, while its member holds a live lease and applies.
51. The follower-trailing test is in-process (the journal's sync seam, as test_multi_voter_idle_persist.cc): no process-level lever holds a follower's persists while its owner keeps stepping grants. It copies that test's hold (60 lines) rather than moving it to tests/support, outside the file set.

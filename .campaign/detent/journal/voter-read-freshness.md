# voter-read-freshness: journal

State: waiting on jobs 261207-052303-329328 261207-052332-77dd1a 261207-055231-242388 261207-055233-3413a0 261207-052319-f7fded 261207-052348-fc3831 261207-055242-596334 261207-055244-4ca27c (G1 cost fit)
Quest: .campaign/detent/quests/voter-read-freshness.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Fix round 1 for the correctness review (CHANGES at Detent:00ab3789, .campaign/detent/reviews/voter-read-freshness-correctness.md). Main merged (Detent:92d6c33e). Code Detent:5f6673f4 (fixes, test_relay_read_round), Detent:9977d062 (mutants, F2, docs), Detent:c486377e (reference page).

Findings:
- F1 (an idle request waited ~94 ms for its round): the owner now yields while Node holds frames or completions it has not taken (`Node::output_pending`), so a round submitted at the end of a pass leaves in the next pass, and a completion made inside the read (single voter, no leader known) answers there. Class: every Node call after the pass's network flush (the round's `read`, `propose_prepared`, administrative proposals, the v1 session `read`); one sleep condition covers all. Tests: test_relay_read_round idle phases (follower, leader, single voter; p50 <= 20 ms; locally 1.2-3.0 ms, 50 ms under the mutant). Mutant round-output-untaken.
- F2 (the measure never opened generation 1): `run.write("/v2/open", ...)` before churn. A3 rerun: main x2, branch x2, strict.
- F3 (the session gate had no fails-without): mutant session-gate-skipped, killed by test_relay_read_round's cut-off phase (an Open at a voter cut off before it misses its leader answers 200 at once under the mutant, 503 source_not_leader with the gate).
- N1 (1 ms polling behind a round in flight): `waiting` is transient only while no round flies. Test: test_relay_read_round "behind" (owner passes in 0.5 s <= 50; locally 3-6, 408 under the mutant). Mutant behind-polled.

Other failures at Detent:94fdadb8:
- test_authority_frames_service "invariant at 389" (native and every CI leg): F1. A single voter with seal_after 1 s: each round waited for an unrelated wake, so the test's loop of nexts outlived the idle seal and the answers moved. Passes locally at Detent:5f6673f4. Main run: job below.
- test_relay_cut-off "204 after 29 s" (native and every CI leg): this quest's. It dropped main's `serving()` refusal for a parked Next, so a next parked at a cut-off follower held to its wait_ms. Restored for confirmed Nexts (ruling 11). Mutant parked-next-unrefused. Main run: job below.
- A2 soak 827172, 8 of 20 failed: each was soak.py's 240 s timeout (exit 124), not an assertion; every relay sync paid F1 twice. Rerun at the fix; main soak below for comparison.
- CI Docs: check_docs reports the exceptions `source-only error admission_full` and `source_not_leader` stale, because the branch's reference page documents both. The lead deleted both lines at Detent:580e2896 and added the file to the set.

Fix round 1 jobs, read whole (session 3, head Detent:580e2896, the lead's docs_exceptions commit):
- Passed: native 261207-010710-b0ca96, pins 711f84; A2 x20 261207-010944-5129ca (0 of 20 failed); test_relay_read_round x12 261207-011002-625f51; forced probe 261207-011016-0d5429 (8 of 8, agents converged in 3.3-4.9 s, out/converged.log); partition x50 261207-011018-e9e2af, TSan 25+25 261207-011021-c1f02e 261207-011023-a92559.
- Mutants killed, each by its own assertion: confirmation-skipped 7f0eed ("every attempt was void"), late-joins-round b6d357, round-output-untaken a9ff71 (follower layouts p50 96.6 ms), behind-polled 006d19 (407 passes), session-gate-skipped 5033c3 (cut-off Open 200), parked-next-unrefused b69a2d (204 after 29 s).
- A5 failover x50 261207-011026-61a31e, TSan 25+25 261207-011028-826e89 261207-011031-6960e8: 0 failed each.
- M1 (blocking, A3). The strict measures (main 261207-011006-adaf81 261207-011011-f8adf4, branch 261207-011008-92b789 261207-011013-9e21d2) exit 0 but show the gate exceeded:
  - Leader CPU (gate: at most 10% above main). 333 Opens/s at the leader: main 4.42/4.87 s, branch 5.60/5.96 s (+22 to +27%). 333 Opens/s at a follower: the leader spends 2.90/2.93 s, main 0.07/0.12 s; the other follower 1.22 s vs 0.07 s; the target 6.2 s vs 4.1/4.6 s. Rounds carry 1.12 tasks each at 333/s (5,920 rounds for 6,660 Opens), so each Open pays a whole round: about 440 us of leader CPU.
  - Follower Open p99 15.0/14.9 ms vs main 10.6/11.6 ms (+3.3 to +4.4 ms, inside the 5 ms gate). Rounds per pass 0.12-0.19 (gate 1).
  - Follower Next under writes collapses: p50 121/124 s from the schedule, 834/844 rounds for 3,332 Nexts. Local probe (.scratch/detent/vrf-r2/next_probe.py, load 16-25): at 20 Nexts/s from 4 threads, quiet p50 8-10 ms, with a write every 50 ms p50 5.7-11 s from the schedule, about 2 Nexts per round and one round per ~330 ms; writes alone took p50 345 ms there. A Next's round lasts about one write: while the Core persists, the Worker refuses the Read, a probe waits for the data flights in flight (core.h admit_read, `peer.flights.empty()`), and the follower then applies. 16 threads with one Next each then serve ~50 Nexts/s against a schedule of 333, and the queue grows without bound. Not yet A/B'd against main's write latency: the jobs below report it.
  - The measure was also wrong: the Next phase's 16 threads opened 4 sessions each at once, past `per_principal_controls` (8), and died on `503 admission_full` (main 2-4 threads, branch 8), so each side measured a different load; and the writer's values repeated, so a later phase's writer died on `no_change`. Fixed at Detent:d0076797 (setup retries a full admission, values are new, service time and write latency reported).

## Fix round 2 (G1, design-delta review CHANGES at Detent:5a350d49, home .campaign/detent/reviews/voter-read-freshness-design-gather.md)

- Built the gather as the reviewed table describes (Detent:8cab1510): `fresh.since`, Due by role (`leader_gather`, `follower_gather`, `gather_tasks` 64, service_runtime.cc constants), the sleep deadline bounds every owner sleep (N3). Placeholder values leader 5 ms, follower 1 ms until the fit.
- Test: test_relay_read_round idle samples each take at least the role's gather (kills gather-skipped at the leader) and p50 <= 20 ms (kills gather-deadline-dropped: the idle task waits for the 250 ms health tick); "gathered" phase: 200 Opens/s open-loop at the leader carry >= 1.5 tasks per round (2.0 expected at 5 ms, ~1.1 ungathered).
- G1 cost fit, strict, measure at Detent:d0076797's script: main band 261207-052303-329328 261207-052332-77dd1a 261207-055231-242388 261207-055233-3413a0 (543cc8eb, x4); branch gather 0 261207-052319-f7fded 261207-052348-fc3831 (Detent:d0076797, the code without the gather: kept as the gather-0 points); leader gather 50 ms 261207-055242-596334 261207-055244-4ca27c (Detent:8cab1510 + .scratch/vrf/leader-gather-50ms.patch, built by .scratch/vrf/measure-variant-build.sh). Fit from the leader-served open phase: delta(g) = branch leader CPU - main mean = rounds(g) x c_round + tasks x c_task.
- The host's 04:50-05:36 runaway: the four queued A/B jobs never began then; all kept (they fit the plan).
- Local (quiet light, loaded host): test_relay_read_round passes at Detent:8cab1510; idle leader p50 7.5 ms (min 6.9, >= 5 ms gather), follower p50 4.7-5.3 ms, gathered 1.68 tasks per round at 200/s (threshold 1.5: revisit once the value is chosen).
- The slot serializes the quest's jobs: the fix-round-1 root-cause probes 261207-011039-5d96c6 and 261207-011041-47a113 (no criterion; their causes are settled, F1 and ruling 11) run ahead of the strict fit. Cancelling them was refused to me by the permission system: lead, cancel them if you want the fit sooner.
- After the fit: set leader_gather (and GATHER_MS, GATHERED in the test), write the cost model with c_round and c_task into "Gather", State ready for review, push, then A3 after x2 strict at the head, mutants gather-skipped and gather-deadline-dropped (fails-without, test_relay_read_round), A2/A5 reruns and verify.

## Next

1. Read the clean A/B whole (strict, measure at Detent:d0076797: main 261207-052303-329328 261207-052332-77dd1a, branch 261207-052319-f7fded 261207-052348-fc3831; service_p50/p99, write_p50/p99, cpu_s). Gate still exceeded: set the gather values from them into the design's "Gather"; met: drop the gather and say so.
2. After the design check passes: build the gather (service_runtime.cc `fresh.since`, the sleep deadline, the per-role `gather`), a test of its bound and batching in test_relay_read_round with a mutant (gather skipped: tasks per round falls to ~1), and write it into "Built".
3. Then: State "ready for review" at the head, then rerun A2, A5 and the gate checks there (`campaign job rerun ...`, `campaign verify voter-read-freshness`), A3 strict at main and the head, and write the A3 numbers into docs/design/voter-read-freshness.md "Built".

Earlier jobs (fix round 1, code Detent:9977d062, head Detent:3936d1a5; main is 543cc8eb, the same code as af3f869c): check native 261207-010710-b0ca96, pins 261207-010710-711f84. A2: test_relay_service x20 261207-010944-5129ca; mutants confirmation-skipped 261207-010947-7f0eed, late-joins-round 261207-010949-b6d357. F1/N1/F3: round-output-untaken 261207-010952-a9ff71, behind-polled 261207-010954-006d19, session-gate-skipped 261207-010957-5033c3, parked-next-unrefused 261207-011000-b69a2d; test_relay_read_round x12 261207-011002-625f51. A3 (invalid, M1): main 261207-011006-adaf81 261207-011011-f8adf4, branch 261207-011008-92b789 261207-011013-9e21d2. A5: forced probe 261207-011016-0d5429; partition x50 261207-011018-e9e2af, TSan 261207-011021-c1f02e 261207-011023-a92559; failover x50 261207-011026-61a31e, TSan 261207-011028-826e89 261207-011031-6960e8. Root cause (no criterion), still queued: frames_service + cut-off at main 261207-011034-d8bc7b and at the fix 261207-011039-5d96c6; test_relay_service x8 at main 261207-011041-47a113.

## Messages

- msg-2 (lead, push after the macOS rerun of CI 47787517387): that rerun is green; the branch is pushed once the gather's value is set from the G1 fit (one CI run, not two).

- msg-1 (lead, on Blocked 1-2): (2) A1 now cites D185 with D145 (Evidence). (1) Took option (a): the gather is drafted as a lifecycle table in docs/design/voter-read-freshness.md "Gather" for the design check, values pending the clean A/B; the consensus probe change is the proposed quest below; (b) and (c) left to the lead.

## Proposed consensus quest (for the lead to create)

consensus-read-probe-beside-flights. Outcome: a leader's read probe leaves at its admission even while data flights are out (a probe frame beside them, its acknowledgement matched by token), so a read under steady writes waits one RTT, not the persistence of the flight ahead of it; and a follower's forwarded read is admitted while its Core persists. File set: include/consensus/core.h (admit_read, needed_probe, replicate, receive_message(AppendResponse)), test/follower_read_test.cc, docs/mechanisms/follower-read.md. Criteria: A1 a test with a data flight held unanswered: a read admitted after it completes once a quorum answers its probe, before the flight's answer (mutant: probe waits for flights); A2 the `in-flight` and `randomized` cases and consensus_simulation pass (V5 correlation kept: a probe's acknowledgement counts only for reads admitted before it was sent); A3 strict: with a write every 50 ms, a follower read's latency p50 within one RTT plus one pass of the quiet case, against today's ~one write.

## Blocked on

1. Lead: design check of the gather lifecycle table (docs/design/voter-read-freshness.md, "Gather"), per msg-1 a delta for the design reviewer. Open point in it: under a follower's load no round meets A3's leader-CPU gate (main's leader does nothing for a follower's Open), so that gate's reading is the owner's.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | D185 (design approved at round 2), D145; docs/design/voter-read-freshness.md |
| A2 | at code Detent:9977d062 (reruns at the head pending M1): 261207-010944-5129ca (20 of 20); fails-without 261207-010947-7f0eed, 261207-010949-b6d357 |
| A3 | gate exceeded (M1): 261207-011006-adaf81 261207-011011-f8adf4 (main), 261207-011008-92b789 261207-011013-9e21d2 (branch); clean A/B queued 261207-052303-329328 261207-052332-77dd1a 261207-052319-f7fded 261207-052348-fc3831 |
| A5 | at code Detent:9977d062 (reruns at the head pending M1): 261207-011016-0d5429 (8 of 8, 3.3-4.9 s); 261207-011018-e9e2af, 261207-011021-c1f02e, 261207-011023-a92559; 261207-011026-61a31e, 261207-011028-826e89, 261207-011031-6960e8; fails-without 261207-010957-5033c3 |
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

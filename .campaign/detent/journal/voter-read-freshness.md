# voter-read-freshness: journal

State: waiting on jobs 261207-010710-b0ca96 261207-010944-5129ca 261207-010947-7f0eed 261207-010949-b6d357 261207-010952-a9ff71 261207-010954-006d19 261207-010957-5033c3 261207-011000-b69a2d 261207-011002-625f51 261207-011006-adaf81 261207-011008-92b789 261207-011011-f8adf4 261207-011013-9e21d2 261207-011016-0d5429 261207-011018-e9e2af 261207-011021-c1f02e 261207-011023-a92559 261207-011026-61a31e 261207-011028-826e89 261207-011031-6960e8 261207-011034-d8bc7b 261207-011039-5d96c6 261207-011041-47a113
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
- CI Docs: check_docs reports the exceptions `source-only error admission_full` and `source_not_leader` stale, because the branch's reference page documents both. The fix deletes two lines of tests/docs/docs_exceptions.txt, outside the file set: Blocked on.

Fix round 1 jobs, read whole (session 3, head Detent:580e2896, the lead's docs_exceptions commit):
- Passed: native 261207-010710-b0ca96, pins 711f84; A2 x20 261207-010944-5129ca (0 of 20 failed); test_relay_read_round x12 261207-011002-625f51; forced probe 261207-011016-0d5429 (8 of 8, agents converged in 3.3-4.9 s, out/converged.log); partition x50 261207-011018-e9e2af, TSan 25+25 261207-011021-c1f02e 261207-011023-a92559.
- Mutants killed, each by its own assertion: confirmation-skipped 7f0eed ("every attempt was void"), late-joins-round b6d357, round-output-untaken a9ff71 (follower layouts p50 96.6 ms), behind-polled 006d19 (407 passes), session-gate-skipped 5033c3 (cut-off Open 200), parked-next-unrefused b69a2d (204 after 29 s).
- A3 finding M1 (blocking): the strict measures exit 0 but are not valid evidence. (a) The Next phase's setup opens 4 sessions from 16 threads at once; `per_principal_controls` is 8, so threads die on `503 admission_full` (main 2-4 of 16, branch 8 of 16) and each side measures a different load. (b) At the branch the follower Next phase collapses: p50 121-124 s, p99 246-251 s, 834-844 rounds for 3332 requests (4 tasks per round), leader CPU 4.8 ms per request; main 9 ms p50. Open at the follower: p99 15.0/14.9 ms vs main 10.6/11.6 (+3.4 to +4.4, within 5 ms); leader CPU per follower Open 440 us vs main 17 us. Investigating (b) before any rerun.

## Next

1. M1: reproduce the follower Next collapse locally (build-measure at the head, shorter phases), find the cause, fix the measure's setup (retry an admission_full Open), then rerun A3.

Jobs (fix round 1, code Detent:9977d062, head Detent:3936d1a5; main is 543cc8eb, the same code as af3f869c): check native 261207-010710-b0ca96, pins 261207-010710-711f84 (passed). A2: test_relay_service x20 4-at-once 261207-010944-5129ca; mutants (--fails-without) confirmation-skipped 261207-010947-7f0eed, late-joins-round 261207-010949-b6d357. A3: mutants round-output-untaken (F1) 261207-010952-a9ff71, behind-polled (N1) 261207-010954-006d19; test_relay_read_round x12 4-at-once 261207-011002-625f51; strict measure main 261207-011006-adaf81 261207-011011-f8adf4, branch 261207-011008-92b789 261207-011013-9e21d2. A5: mutants session-gate-skipped (F3) 261207-010957-5033c3, parked-next-unrefused 261207-011000-b69a2d; forced probe x8 261207-011016-0d5429; partition x50 261207-011018-e9e2af, TSan 261207-011021-c1f02e 261207-011023-a92559; failover x50 261207-011026-61a31e, TSan 261207-011028-826e89 261207-011031-6960e8. Root cause (no criterion): frames_service + cut-off at main 261207-011034-d8bc7b and at the fix 261207-011039-5d96c6 (the failure at 94fdadb8 is 261206-222634-c02d16 and CI 47764109469); test_relay_service x8 4-at-once at main 261207-011041-47a113. The first submission of this round (261207-0106*/0107*) passed its flags as one word in zsh: all failed with exit 127 at the wrong commit, superseded.

## Blocked on

1. Lead: tests/docs/docs_exceptions.txt is outside the file set. The Docs CI check fails at this branch because the reference page now documents `admission_full` and `source_not_leader`, so their two `source-only error` exceptions are stale. Options: (a) add the file to the set and I delete the two lines (recommended); (b) the lead deletes them at landing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | docs/design/voter-read-freshness.md; design review APPROVED round 2; Decisions row pending |
| A2 | <this round's jobs> |
| A3 | <this round's jobs> |
| A5 | <this round's jobs> |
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

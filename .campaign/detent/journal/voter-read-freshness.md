# voter-read-freshness: journal

State: waiting on jobs 261206-222634-c02d16 261206-222634-1a5e72 261206-222637-827172 261206-222644-d8d5c0 261206-222650-d43121 261206-222707-625113 261206-222714-6b73dc 261206-222721-5e361a 261206-222730-0d59d0 261206-222736-465d67 261206-222743-18ed36 261206-222750-d82911 261206-222819-b8b407 261206-222829-9062ed 261206-222837-b84323 261206-222843-ed3184
Quest: .campaign/detent/quests/voter-read-freshness.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Implementation round 1 (design APPROVED round 2, .campaign/detent/reviews/voter-read-freshness-design.md). Main merged (Detent:5bce8d6c); consensus pin 00207afb has consensus-follower-read. Code Detent:c49b09d4: `fresh` round on the owner (service_runtime.cc), v1 leader-only role checks, Node::start nonce, health counters. Tests: test_relay_service A5 rewritten (relay D adopts/syncs nothing from a cut-off voter; D15: started once), `late_round` (V5). Mutants tests/detent_relay/mutants/confirmation-skipped.patch (A2), late-joins-round.patch (V5). Measure script tests/detent_relay/read_round_measure.py (A3). Docs: namespace-s8.md, authority reference, USAGE + two site pages, MANAGED_FAILOVER "Discovery bound", design doc "Built".

## Next

1. Read the jobs (below). A3: compare branch vs main runs (p50/p99 Open/Next at follower and leader, CPU/request, rounds per pass) against the A/A band and the three send-back thresholds; write the numbers into docs/design/voter-read-freshness.md "Built".
2. Paste `campaign brief`'s Evidence table; launch nothing else.

Jobs (round 1, code Detent:00ab3789): checks native 261206-222634-c02d16, pins 261206-222634-1a5e72; A2 test_relay_service x20 4-at-once 261206-222637-827172, mutants confirmation-skipped 261206-222644-d8d5c0 and late-joins-round 261206-222650-d43121 (--fails-without); A5 forced probe x8 261206-222707-625113, partition x50 261206-222714-6b73dc, partition TSan 2x25 261206-222721-5e361a 261206-222730-0d59d0, failover x50 261206-222736-465d67, failover TSan 2x25 261206-222743-18ed36 261206-222750-d82911; A3 strict main (5ea0d8af) 261206-222819-b8b407 261206-222837-b84323, branch 261206-222829-9062ed 261206-222843-ed3184.

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | docs/design/voter-read-freshness.md; review round 1 CHANGES (Detent:04dd6fbb), round 2 pending; Decisions row pending |
| A2 | <no evidence yet> |
| A3 | <no evidence yet> |
| A5 | <no evidence yet> |
| A4 | <no evidence yet> |

## Result

Design only, so far.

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

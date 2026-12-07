# voter-read-freshness: journal

State: working (implementation round 1: design APPROVED at round 2; consensus-follower-read is in the consensus pin)
Quest: .campaign/detent/quests/voter-read-freshness.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Implementation round 1 (design APPROVED round 2, .campaign/detent/reviews/voter-read-freshness-design.md). Main merged (Detent:5bce8d6c); consensus pin 00207afb has consensus-follower-read. Code Detent:c49b09d4: `fresh` round on the owner (service_runtime.cc), v1 leader-only role checks, Node::start nonce, health counters. Tests: test_relay_service A5 rewritten (relay D adopts/syncs nothing from a cut-off voter; D15: started once), `late_round` (V5). Mutants tests/detent_relay/mutants/confirmation-skipped.patch (A2), late-joins-round.patch (V5). Measure script tests/detent_relay/read_round_measure.py (A3). Docs: namespace-s8.md, authority reference, USAGE + two site pages, MANAGED_FAILOVER "Discovery bound", design doc "Built".

## Next

1. Local: test_relay_service at the branch; read_round_measure.py smoke.
2. Round jobs: A2 test_relay_service x20 under load + two mutants (--fails-without); A1 suite (`campaign verify`); A5 forced probe x8 (.scratch/vrf/probe-at-leader.sh) + partition/failover x50 plain and TSan (2x25); A3 strict measure at main (A/A x2) and branch (x2).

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

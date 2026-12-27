# hunt-rest-config-commit: a follower whose last frame commits a Configuration entry comes to rest

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-rest-config-commit`.

## Outcome

consensus-lazy-learner-rest's F-pre (its journal, `.campaign/detent/journal/consensus-lazy-learner-rest.md`; probe job 261226-153416-587fdc at consensus:db609b5): a follower whose last frame commits a Configuration entry stays awake, because its rest compares `committed_membership()` (membership at the durable commit, not yet advanced) with the membership in force, and no frame follows once the leader rests. A learner stays awake with no timer (harmless); a voter's election timer runs and it starts an election against a resting, healthy leader. Find the exact comparison (core_drive.h / core_receive.h / core_membership.h, file:line), fix it so every replica rests after a membership change commits, and prove no replica starts an election there. Quiescence's guarantee (docs/mechanisms/quiescence.md) is not narrowed (D152).

## Acceptance criteria

- A1 A test in consensus_quiescence_test (its existing ctest, no new registration) commits a membership change at three voters and a learner, lets the leader rest, and checks by value that each replica rests with no timer armed and that the term is unchanged after twice the election timeout; it passes at the head.
- A2 The same test fails without the fix: a `--fails-without` job at the head with the fix reverted (a mutant under refs/mutants/hunt-rest-config-commit/, or a test/driver_mutants.py entry), and the journal names the comparison with file:line.
- A3 The quiescence, membership, lazy_noop and driver tests pass under TSan at the head (a job).
- A4 [artifact] docs/mechanisms/quiescence.md states the rest rule after a membership commit.
- A5 The suite check passes at the landed code.

## Contracts

None (no wire or format change; a change that needs one stops and goes to the lead).

## Decisions

Lead: from hunt.md row 119 (consensus-lazy-learner-rest F-pre), 2026-12-27. High risk: consensus core rest and election timing; one correctness review before landing.

## May land early

None.

## Tasks

None.

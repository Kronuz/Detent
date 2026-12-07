# consensus-lazy-learner-rest: A lazy leader with learners rests once every learner has matched its commit

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-lazy-learner-rest`.

## Outcome

From consensus-lazy-noop-close's review N3: a lazy leader with learners never rests (leader_at_rest needs an entry of its term) until its first write, so a read-only group with learners keeps heartbeating them. After this quest a lazy leader rests once commit equals its last index and every learner has matched it.

## Acceptance criteria

- A1 A test: a read-only group with a learner reaches rest after election with no write, checked by the wake count over an idle window; fails at main.
- A2 A learner that falls behind or a new learner wakes the leader again; checked by value.
- A3 Idle wakeups per minute for a read-only group with one learner, before and after (strict).
- A4 The suite, TSan and CI pass.

## Contracts

consensus leader rest (D124 idle wake).

## Decisions

Lead, 2026-12-02: follow-up to N3 rather than a third round on lazy-noop-close.

## May land early

The test, marked expected to fail.

## Tasks

One contributor: implementation, strong tier, high effort; one correctness review.

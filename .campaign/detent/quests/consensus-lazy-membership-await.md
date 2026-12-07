# consensus-lazy-membership-await: A lazy leader's change_membership waits for its NoOp instead of returning NotReady

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-lazy-membership-await`.

## Outcome

From consensus-lazy-noop-close's review N2: a lazy leader's Driver::change_membership returns NotReady once (it appends the deferred NoOp) and passes on retry; can_change_membership() stays false until a write. After this quest change_membership on a lazy leader appends the NoOp, awaits its commit and then submits the change, so consumers (Detent and Xapiand join flows) see the same contract as before lazy NoOps.

## Acceptance criteria

- A1 A driver test: on a freshly elected lazy leader, change_membership succeeds on the first call with no NotReady, checked by the resulting configuration's value; fails at main (NotReady).
- A2 A test for the await's failure paths: leadership lost while awaiting the NoOp ends the call with the same error a non-lazy leader would return.
- A3 docs/mechanisms/lazy-noop.md drops the NotReady caveat; CHANGELOG names the change.
- A4 The suite, TSan and CI pass.

## Contracts

consensus Driver::change_membership (consumed by Detent's authority and Xapiand).

## Decisions

Lead, 2026-12-02: keep the pre-lazy contract rather than document a new NotReady (greenfield, but the join flows of two consumers call it right after election).

## May land early

The test, marked expected to fail.

## Tasks

One contributor: implementation, strong tier, high effort; one correctness review.

# hunt-peers-close-tests: Peers stop() and admit's Fenced close each have a test of their own

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-peers-close-tests`.

## Outcome

Peers' stop() and admit's Fenced close each reach close()'s catch under a test of their own, so a regression in either path fails a named test, not only F1's shared tests (hunt.md row 50; peers-refusal-names re-review F7 at consensus:514f008). Test-only; peers.h is not changed.

## Acceptance criteria

- A1 Each new test passes at the landed code and checks values (the close's error, the counters it moves), not that a path ran.
- A2 Each new test fails at a mutant that breaks its own path (stop()'s close, admit's Fenced close) and no other: one fails-without job per mutant.
- A3 The suite check passes at the landed code.

## Contracts

<What this quest provides or consumes (APIs, formats, protocols), stated precisely enough that a
quest depending on it can start before it lands.>

## Decisions

Lead: exploration from hunt.md row 50, 2026-12-27.

## May land early

<Internal code behind tests, unless the quest is a format, wire or public API. "None" when
everything waits for the review; `land --upto` refuses then.>

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

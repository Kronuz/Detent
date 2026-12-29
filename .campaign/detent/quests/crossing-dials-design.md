# crossing-dials-design: Design: crossing dials settle to one link at both ends in every order (links.h F1, F2)

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status crossing-dials-design`.

## Outcome

consensus docs/design/crossing-dials.md states the rule by which two nodes' crossing dials settle to exactly one link at both ends, in every order of dial, accept, adopt, rotation and move, and the change that implements it. hunt-rotate-stream-both (consensus:ce49055) closed one order; its correctness review (.campaign/detent/reviews/hunt-rotate-stream-both-correctness.md, F1 and F2) showed two more that leave one end with no link and the other with failed 1, 5 of 5 at main (probes in .scratch/detent/review-hunt-rotate-stream-both-correctness/). The note enumerates the orders as a table (each: what each end sees, what it decides, the outcome now and under the proposal), compares the two candidate mechanisms (a dialer-side rule at links.h:242; a hello change) with their cost, and recommends one.

## Acceptance criteria

- A1 [artifact] `docs/design/crossing-dials.md`: "| Order |"
- A2 [manual] The lead checks that the table covers the orders of the review's F1, F2 and hunt-rotate-stream-both's case, each with its probe or test named.
- A3 [decision] A PLAN.md Decisions row records the chosen mechanism (the owner's, if it changes the hello's bytes on the wire).

## Contracts

<What this quest provides or consumes (APIs, formats, protocols), stated precisely enough that a
quest depending on it can start before it lands.>

## Decisions

Lead, 2026-12-27: design before code, because one candidate changes the wire hello; a wire-format change is the owner's call.

## May land early

<Internal code behind tests, unless the quest is a format, wire or public API. "None" when
everything waits for the review; `land --upto` refuses then.>

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

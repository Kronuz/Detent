# hunt-version-refused-disjoint: A dialer with a disjoint wire range counts version_refused

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-version-refused-disjoint`.

## Outcome

When the two ends' wire ranges are disjoint, the dialer records why: its Link counters count a `version_refused` (today it sees only a closed connection and counts nothing; consensus-compat review N3, consensus:1886e91). The listener's counting is unchanged.

## Acceptance criteria

- A1 A test dials with a wire range disjoint from the listener's and checks the dialer's `version_refused` count is exactly 1 and the connection is refused, by value: the suite job.
- A2 The test fails without the fix: a fails-without job at a mutant that drops the dialer's count, tagged `--for A2`.
- A3 docs/mechanisms/hello.md states what each side counts on a disjoint range [artifact].
- A4 The consensus suite passes, and CI on every leg.

## Contracts

None.

## Decisions

Lead, 2026-12-31: hunt row 48 (consensus-compat review N3). Normal risk: a counter's meaning, no wire change; if the fix needs a wire or frame change, stop and write it under Blocked on.

## May land early

None.

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

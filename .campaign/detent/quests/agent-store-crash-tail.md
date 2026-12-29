# agent-store-crash-tail: test_agent_store_crash finishes in bounded time under a loaded suite

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status agent-store-crash-tail`.

## Outcome

test_agent_store_crash keeps every case and every check it has (D152) and finishes well inside
ctest's 900 s timeout when it runs inside a loaded suite. Today its runtime is 74 to 525 s
across 22 suite runs, and it reaches the 900 s timeout when two suites run at once
(261223-201930-db32af, 261223-201119-14a434; again 261226-004349-923a44, where its catch-up phase
alone took 765.5 s), which pushes Detent suites past their time budget; it passes alone
(261223-213039-6a4edd). hunt.md row 85.

## Acceptance criteria

- A1 The cause is tabled per phase (first, first rebuilt, catch-up): what each phase waits on under
  load (a fixed sleep budget, a crash-loop count, fsyncs, case count) with its measured share, and
  why the fix removes it: jobs, the journal names them.
- A2 Every case and check stays (same case and distinct-state counts, or more, per phase, at a
  fixed seed), and the test's p100 over 20 runs beside a running Detent suite is at most 300 s:
  jobs at the fix and at main, strict (before and after at named commits).
- A3 The suite passes at the head.

## Contracts

None.

## Decisions

- Lead (2026-12-26): opened from hunt.md row 85 after it timed out reader-switch-thread-identity's
  suite (923a44); fix the test's cost, not ctest's timeout or the suite's budget.

Lead, 2026-12-29 (converge): extended by 2 rounds: D273.

## May land early

None.

## Tasks

None.

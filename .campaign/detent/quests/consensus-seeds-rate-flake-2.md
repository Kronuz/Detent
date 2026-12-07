# consensus-seeds-rate-flake-2: seeds_rate still aborts after its fix: 21 datagrams seen for 14 sent, the gap check fails

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-seeds-rate-flake-2`.

## Outcome

consensus-seeds-rate-flake landed (consensus:5341bd3) and bounded the gap by the measured host lag, but `consensus_transport_seeds_rate` still aborts: in 10 of the last 60 failed consensus CI runs, on main (46872116991) and on branches that do not touch seeds. Latest, macos-arm64 in run 46895584975: `Assertion failed: (gap >= 90ms && gap <= 150ms + lagged), seeds_test.cc:576`, with 'rate: 21 datagrams in 1.5 s, 14 sent, the host's lag 13 ms'. More datagrams seen than sent and a 13 ms lag point past scheduling: find which bound fails and why (a duplicate or a datagram from another source counted, a gap measured between the wrong pair, or the rate limit itself sending early). Fix at the cause; the check is never loosened (D152), and the lower bound (the rate limit) stays exact.

## Acceptance criteria

- A1 A table in the journal of every failed run found (run, platform, the printed line, which bound failed), then a reproduction at main that fails with the printed line, and the cause named.
- A2 The fix: the reproduction passes; a `--fails-without` job at the fix's parent fails it; a mutant that sends sooner than 90 ms still fails the check.
- A3 50 runs beside 4 burners pass (light jobs: under the burners this host meets its CPU speed limit, 66-72%, which invalidates strict holds, jobs 261206-223759-c157be and 261207-030651-b6660a, both 0 failures).
- A4 The suite passes and CI is green at the landed commit.

## Contracts

None changed, unless the cause is in the seed source: then its rate contract is stated in docs/mechanisms/.

## Decisions

Lead, 2026-12-02: the second quest on this check (the first, consensus-seeds-rate-flake, landed); a third round goes table-first per V5.

## May land early

Not applicable.

## Tasks

One contributor: implementation, strong tier, high effort; one correctness review.

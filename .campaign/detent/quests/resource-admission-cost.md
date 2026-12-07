# resource-admission-cost: allocators: recover the admission and account costs resource-adoption measured

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status resource-admission-cost`.

## Outcome

resource-adoption's costs (docs/perf/resource-adoption.md in Detent; jobs ...134431-65b2ea and the interim ...103624-2ea935) regress beyond the A/A in four rows: account construction 1.4 ns to 63 ns, root admission +10.7 ns, depth-eight admission +12.5 ns, single-page arena +30.6 ns. D162's A/B also showed admit+release root at 1.085x and allocate_shared at 1.047x from the forced out-of-line call. Each row is attributed (where the time goes, and whether a Detent hot path pays it per operation) and, where a hot path pays it, recovered in allocators with the library's API unchanged.

## Acceptance criteria

- A1 [manual] Attribution of each row, from a profile or a one-change A/B: the instructions or allocations that cost it, and the Detent paths that pay it per operation, with call counts from a real workload.
- A2 [decision] Each row a hot path pays is within the A/A of main's pre-adoption cost, or the gap goes to the lead with numbers: `exclusive` jobs, before and after at named commits; a row outside the A/A cites the decision that accepts its gap (D167, D168).
- A3 allocators' tests and CI are green; Detent re-pins once and its suite passes.

## Contracts

<What this quest provides or consumes (APIs, formats, protocols), stated precisely enough that a
quest depending on it can start before it lands.>

## Decisions

<Decisions made, and by whom; open questions, naming the owner or the lead.>

## May land early

<Internal code behind tests, unless the quest is a format, wire or public API. "None" when
everything waits for the review; `land --upto` refuses then.>

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

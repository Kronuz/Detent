# hunt-sim-membership-oracle: consensus simulation checks each node's membership against the group's committed configuration

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-sim-membership-oracle`.

## Outcome

consensus's simulation checks committed membership by comparing each node with its own durable log, so a node left on a stale base after a snapshot install passes it: 443 forced installs over a non-founding base, and mutant install-keeps-base survives (job 261207-131111-2e1ae4; hunt.md row 18, consensus-committed-membership review F3). An oracle of the group's committed configuration catches it.

## Acceptance criteria

- A1 The simulation keeps an oracle of the group's committed configuration (the configuration each commit index fixes) and checks every node's applied membership against it by value, at every step it checks today.
- A2 Mutant install-keeps-base is killed: a `--fails-without` job at its mutant commit (refs/mutants/hunt-sim-membership-oracle/install-keeps-base) runs the simulation and fails, naming the node and index.
- A3 The simulation at the head passes the seeds it ran before (the journal names the seed count and run time before and after; run time within 1.2x).
- A4 The suite check passes at the landed code.

## Contracts

None.

## Decisions

Lead, 2026-12-29: hunt.md row 18. A test-strength fix: no production code changes unless the oracle finds a real defect, which goes to the lead first.

## May land early

None.

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

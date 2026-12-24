# next-lease-cpu: Next under writes costs no more leader CPU than without the read lease

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status next-lease-cpu`.

## Outcome

A Next served under steady writes costs the leader, and the cluster, about the CPU it cost before
voter-read-freshness's lease: today it costs +22% leader CPU when the leader serves and +50%
cluster CPU when a follower serves (voter-read-freshness A3, both runs). The lease's guarantees
(D218-D221) and the gated latencies stay as they are. Post-release (D223).

## Acceptance criteria

- A1 Profile: the journal names where the extra CPU goes, per serving role, with the profile
  job ids at the landed voter-read-freshness commit.
- A2 Leader CPU per Next under writes, leader-served and follower-served, is within 5% of the
  no-lease baseline: `tests/detent_relay/read_lease_measure.py` before and after at named commits,
  exclusive jobs, 5 runs each.
- A3 Open p99 and Next p99 under writes do not regress beyond voter-read-freshness's landed
  numbers: the same exclusive jobs.
- A4 The suite passes, and voter-read-freshness's lease tests and mutants still pass and kill.

## Contracts

None changed: the lease's semantics (D221's Leased, Trailing, Ended) and the wire stay as they are.

## Decisions

- D223 (owner): accept the cost for the release; recover it in this quest after the tag.

## May land early

Measurement harness changes and tests.

## Tasks

- T1 Profile, then fix (src/detent_authority/**; performance, strong, high).

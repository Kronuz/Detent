# rc3-round-attribution: Each commit round of the 500k seed is attributed, not half residual

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status rc3-round-attribution`.

## Outcome

D286: a commit round of the 500k seed on three voters takes 167-174 ms, and the leader's serial
storage explains 46-48% of it; 52-54% is unattributed. This quest names where the rest goes
(followers' journals, replication round trips, owner turns, queueing) by per-round timestamps, so
the fix quest that follows targets a measured cost, not a guess.

## Acceptance criteria

- A1 Per-round timestamps (leader append start and end, each follower's append and ack, the
  leader's commit advance, the receipt) for the 500k seed, three runs at one commit: strict jobs,
  at most 30 minutes each.
- A2 [artifact] `docs/perf/ingestion-calibration.md`: "Round attribution" accounts each round's
  interval by those parts within a residual under 15%, with the job ids.
- A3 [decision] A PLAN.md row names the largest part and opens the fix as its own quest with its
  attributed cost (the lead writes it from the journal's proposal).

## Contracts

No API, wire or format change. Counters or timestamps the harness needs and the runtime lacks go
under Blocked on with the exact site and cost first: the lead widens the file set.

## Decisions

Lead, 2027-01-02: follows D286. The lead reads the diff (normal risk, D135).

Lead, 2027-01-02 (answers the contributor's Blocked on): the round trace is compiled in, never an input. `-DDETENT_ROUND_TRACE` in the harness's own build (CMAKE_CXX_FLAGS, no CMake option, no environment variable, no main.cc change) compiles it into service_runtime.cc; a default build compiles none of it, so the shipped image gains no input, no branch and no census line (operator-input-doors freezes the input set). The trace writes one file in the service's data directory at stop. File set widened to service_runtime.cc and .hh. The harness's trace build is the trace's test: a job shows the six events per round and a default build shows none. F2 (copy the kept state per verify attempt) is in scope.

## May land early

None.

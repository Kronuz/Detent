# consensus-completion-asio: consensus_completion_asio passes on macOS x86_64

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-completion-asio`.

## Outcome

consensus main (1c52e44) fails `consensus_completion_asio` 60 of 60 runs on this host (macOS
x86_64, probe 261213-213310-53db8c): "native Worker checkpoint did not reach exact durable
publication" (native=0). Every consensus quest's suite is red until it passes. Find whether the
test assumes a native completion path this platform lacks or the code fails, and fix the cause.

## Acceptance criteria

- A1 [manual] The cause, stated in the journal with the job that shows it (code or test; which platforms).
- A2 consensus_completion_asio passes 20 of 20 runs on this host, and the fix fails without it
  (--fails-without) when the cause is in code; a test fix keeps every check by value (D152).
- A3 The suite and CI pass.

## Contracts

None. If the fix must change files outside this set (worker.h, core.h), stop and say so: those
belong to consensus-append-answer-overlap.

## Decisions

- Lead (2026-12-13): found by consensus-peers-spki's contributor; blocks that quest's suite.

## May land early

None.

## Tasks

# hunt-peers-retried-read: consensus_transport_peers' retried fetch after a thaw always returns the file

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-peers-retried-read`.

## Outcome

consensus_transport_peers' hang-then-retry case (test/transport/peers_test.cc:1245) passes every run: the retried fetch after the frozen peer thaws returns the whole file. It aborts in CI on macos-x86_64 and linux-tsan (run 52080585622 at consensus:97f4b87; main's run 52043680604 at 5544017). Find whether peers.h answers the retry wrong (a defect) or the test races its own thaw, and fix the cause. D152: no check is loosened.

## Acceptance criteria

- A1 A job reproduces the abort at consensus main 97f4b87 (load, PEERS_THAW_LAG_MS or PEERS_RETRY_LAG_MS) and the journal names the cause with file:line.
- A2 The same reproducer passes 20 of 20 at the fix and fails at main (a fails-without job).
- A3 The suite check passes at the landed code.

## Contracts

<What this quest provides or consumes (APIs, formats, protocols), stated precisely enough that a
quest depending on it can start before it lands.>

## Decisions

Lead: exploration from hunt.md row 131, 2026-12-27; it keeps split-consensus-tests' deferred ci check red.

## May land early

<Internal code behind tests, unless the quest is a format, wire or public API. "None" when
everything waits for the review; `land --upto` refuses then.>

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

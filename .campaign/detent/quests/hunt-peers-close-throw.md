# hunt-peers-close-throw: Peers close() reports session_closed even when session_open threw

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-peers-close-throw`.

## Outcome

In consensus's transport, Peers `close()` skips `session_closed` when `session_open` threw, so a channel whose open failed never hears its close (hunt.md row 51, peers-refusal-names re-review F8 at consensus:514f008). Unreachable with SnapshotChannel today, reachable by any channel whose session_open throws.

## Acceptance criteria

- A1 A test with a channel whose `session_open` throws checks by value that `close()` calls `session_closed` exactly once for it and that the other sessions close as before; a `--fails-without` job at main's peers.h fails it.
- A2 No other channel callback order changes: the peers tests pass, and the journal names the callback sequence before and after for a normal open and close.
- A3 The suite check passes at the landed code.

## Contracts

None.

## Decisions

Lead, 2026-12-29: hunt.md row 51.

Lead, 2026-12-29, after the correctness review (F2): A1 holds at the `release_session` helper. `PeerHost` takes a concrete `SnapshotChannel&`, whose `session_open` cannot throw, so no test can drive `close()` with a throwing channel without widening the transport contract, which this hunt does not do. `close()`'s own path is held by close-stop and refused-hellos (a host whose `channel()` throws), which fail at a8123ac (review F1).

## May land early

None.

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

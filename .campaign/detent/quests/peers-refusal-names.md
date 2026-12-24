# peers-refusal-names: Peers names each refused hello: the received magic and its own, in its log and a counter

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status peers-refusal-names`.

## Outcome

A Peers listener or dialer that refuses a peer's hello says why, by name, where an operator reads
it: the received magic and its own (`DTHL0001`), as consensus-compat's HelloRefused and
`journal::Unsupported` already do for the node hello and stored versions. Today Peers reads exactly
120 bytes, refuses, and only increments `stats_.rejected` (peers.h:481, 515, 713), so a later
major's hello and garbage look the same. Found by rc5-freeze's A2 (a `DTHL0002` hello and a
121-byte hello sent to the peer listener must be refused by name).

## Acceptance criteria

- A1 A `DTHL0002` hello and a 121-byte hello (a later major's longer hello) sent to a Peers
  listener are each refused, and the refusal names the received magic and `DTHL0001` in what Peers
  reports (its log hook if it has one, else a reason the caller can read), with a version-refusal
  count apart from `rejected`: a peers_test case per hello, failing without the fix (fails-without
  at the quest's base).
- A2 Every refusal site in Peers (listener and dialer: peers.h:481, 515, 713 and any other
  `rejected` increment) reports its reason by name; a test per site; no refusal is counted without
  a reason.
- A3 A mutant that drops the name from the refusal (or counts a version refusal as plain
  `rejected`) is killed by A1's or A2's tests, with a FAIL line from a test that ran.
- A4 The suite passes at the D224 flags (RelWithDebInfo, `-O2 -g`, `ctest --no-tests=error`), and CI
  is green.
- A5 [artifact] `docs/mechanisms/hello.md` states how Peers reports a refused hello.

## Contracts

Provides: Peers' refusal reason (received magic and its own) and a version-refusal count. rc5-freeze
A2 consumes it: its `tests/release/peers.sh` greps the voter's log for the names once Detent pins
this. No wire bytes change: Peers' hello stays `DTHL0001`, 120 bytes.

## Decisions

- Lead (2026-12-17, rc5-freeze's msg-1365): option (b), a consensus change, over splitting A2's
  proof between the decoder and the wire. Errors never pass silently, and rc5-freeze waits on D228
  anyway, so this costs the release no time.
- How Peers surfaces the reason (an existing log hook, a callback, or a reason beside the stats) is
  the contributor's ruling, in one shape for every site.

## May land early

None.

## Tasks

None: one contributor.

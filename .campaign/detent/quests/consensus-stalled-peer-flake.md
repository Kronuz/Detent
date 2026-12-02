# consensus-stalled-peer-flake: rpc_host stalled-peer passes on macos-x86_64: its held calls' failure found at the cause

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-stalled-peer-flake`.

## Outcome

`consensus_transport_rpc_host_stalled-peer` fails on CI's macos-x86_64 about 4 of 46 attempts (pairs on 2026-11-25 and 2026-12-02; main runs 45575862471, 45585508335; quest run 46809477108 twice): 'the stopped calls NOT ok'. Never reproduced locally (arm64, efficiency cores, 30+80 runs). Suspect: a 4 s stall against a 5 s dead_after on a slow runner. consensus:f441e0b (links-boot-tiebreak) makes the test print each held call's outcome, the stall times and dead/stuck counts on failure. After this quest the cause is named and fixed (test race: fix the wait, checks stay exact, D152; transport defect: fix the transport).

## Acceptance criteria

- A1 The journal names the cause from a failing run's diagnostics (CI log or local repro), and a test or probe fails without the fix.
- A2 stalled-peer passes 30 of 30 on CI's macos-x86_64 (repeated job or a CI matrix loop) at the fix.
- A3 The suite and CI pass.

## Contracts

None.

## Decisions

Lead, 2026-12-02: found while landing consensus-links-boot-tiebreak; proven pre-existing (fails at main twice, same line).

## May land early

None.

## Tasks

One contributor: implementation, strong tier, high effort (the race is on a runner we cannot reach locally).

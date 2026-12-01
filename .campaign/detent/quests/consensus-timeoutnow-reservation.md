# consensus-timeoutnow-reservation: A received TimeoutNow reserves what a quorum-1 target appends, so a lone-voter handoff commits

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-timeoutnow-reservation`.

## Outcome

Xapiand's B28 (msg-529), reproduced at consensus:901b677. A leader that is its group's only voter, leaving
while a learner is promoted beside it (the D4 handoff), commits its removal and sends TimeoutNow. The target, now
the only voter, campaigns, wins at once (quorum 1), appends its no-op and is Fenced: 'persistence lacks preowned
reservation' (worker.h); commit is stuck for good. Cause: admission.h's plan for a received TimeoutNow (:95)
reserves the ballot (hard) alone, while Tick and PreVoteResponse plans reserve hard, noop, hard. After this quest
a received TimeoutNow reserves everything an immediate win appends, and a lone-voter handoff commits.

## Acceptance criteria

- A1 A lone-voter transfer test (leader is the only voter, a learner promoted beside it, the leader leaves):
  the target wins and commits a new entry, its value checked; it fails at main (`--fails-without`), Fenced.
- A2 Every admission plan that can lead to an immediate win (quorum 1) reserves what that win appends: a table
  in the journal of each received message and timer against what it may append, each row with a test or the
  code line that shows it; a mutant dropping the TimeoutNow noop reservation is killed.
- A3 The suite, TSan and CI pass at the landed commit.

## Contracts

Provides consensus:admission (internal). No API, frame or format change. Xapiand takes it with its next consensus pin move: tell its lead.

## Decisions

Lead: planned on Xapiand's report (msg-529). CHANGELOG.md is held by consensus-fetch-off-group-loops; the lead adds this quest's line at landing if that quest still holds it.

## May land early

None.

## Tasks

None: one contributor.

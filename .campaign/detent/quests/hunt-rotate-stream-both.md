# hunt-rotate-stream-both: consensus rotate_stream-both's old link always closes gracefully

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-rotate-stream-both`.

## Outcome

consensus_transport_rotate_stream-both passes every run: after a rotation with streams both ways, the old link closes gracefully and each end establishes the next. It fails 'the old link closed gracefully: no link failed or dead' and 'each end established the next' on linux-asan-ubsan (run 52119386076 at consensus:639aef0) and linux-tsan (main's run 52113523676 at 97f4b87; run 52103348039 at 6b2c2ba, 'Bulk links host 1 4, host 2 3'), and passes 25 of 25 under TSan on this Mac (261227-060852-8c1d75). Find whether a link is counted or closed wrong (a defect) or the test reads its counts before the close settles, and fix the cause. D152: no check is loosened.

## Acceptance criteria

- A1 A job reproduces the failure at consensus main (load, sanitizer, a delay knob) and the journal names the cause with file:line and the counts behind it.
- A2 The same reproducer passes at the fix and fails at main (a fails-without job).
- A3 The suite check passes at the landed code.

## Contracts

<What this quest provides or consumes (APIs, formats, protocols), stated precisely enough that a
quest depending on it can start before it lands.>

## Decisions

Lead: exploration from hunt.md (stream-both row), 2026-12-27; it keeps consensus CI red on the sanitizer legs, which xapiand:consensus-incoming-deadline waits on. A change to connection.h or host_transport.h raises this quest to high risk with a correctness review.

## May land early

<Internal code behind tests, unless the quest is a format, wire or public API. "None" when
everything waits for the review; `land --upto` refuses then.>

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

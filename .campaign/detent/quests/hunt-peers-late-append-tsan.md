# hunt-peers-late-append-tsan: consensus_transport_peers' late-append passes under TSan

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-peers-late-append-tsan`.

## Outcome

consensus_transport_peers' late-append scenario passes under TSan: it aborts on linux-tsan CI at peers_test.cc:1630 (`co_await eventually(io, [&] { return !serving; })`; numbered 1618 before consensus:69ae47a) in runs 52125087215 at consensus:0c67c79 and 52080585622 at 97f4b87. Find whether a served fetch never ends (a Peers defect: a reply or slot that outlives its lane) or the test's wait is too short for TSan's slowdown, and fix the cause. D152: no check or wait bound is loosened; if TSan's slowdown alone explains it, the journal shows the numbers and the lead decides.

## Acceptance criteria

- A1 A job reproduces the abort at consensus main (TSan, load, a delay knob) and the journal names the cause with file:line and the numbers behind it.
- A2 The same reproducer passes at the fix and fails at main (a fails-without job).
- A3 The suite check passes at the landed code.

## Contracts

<What this quest provides or consumes (APIs, formats, protocols), stated precisely enough that a
quest depending on it can start before it lands.>

## Decisions

Lead: exploration from hunt.md (peers late_append row), 2026-12-27; it keeps consensus's linux-tsan leg red. A change to peers.h raises it to high risk with a correctness review if it touches lane or slot lifetime.

## May land early

<Internal code behind tests, unless the quest is a format, wire or public API. "None" when
everything waits for the review; `land --upto` refuses then.>

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

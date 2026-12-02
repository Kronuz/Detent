# consensus-snapshot-first-flight: A learner's first snapshot-install flight installs: the channel keeps its session open

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-snapshot-first-flight`.

## Outcome

Xapiand's B39 (Xapiand:04fd08497, msg-587): a learner's first snapshot-install flight always fails because the snapshot channel closes its session at once; the second flight installs. Xapiand sets a 3 s install flight as a workaround. After this quest the first flight installs, with any flight length, and Xapiand drops the workaround. Repro: Xapiand tests/cluster cluster_server_root_grow_reopened (a founder restart before the joins cuts the root's log; a joining learner must install).

## Acceptance criteria

- A1 The journal names the cause (where the channel closes the session and why), with a log or probe that shows it.
- A2 A consensus test installs a snapshot on a learner's first flight, at the default flight length, checking the installed state by value; it fails without the fix (a fails-without job at main's code).
- A3 A flight that genuinely fails (peer gone, channel error) still ends and retries; the test checks it by value.
- A4 [artifact] docs/mechanisms (the snapshot mechanism) states the session's lifetime; a CHANGELOG line.
- A5 The suite, TSan and CI pass.

## Contracts

Consensus snapshot channel behavior; Xapiand consumes it (B39).

## Decisions

Lead, 2026-12-01: taken for Xapiand under D182's pattern (their consensus asks are built by Detent; the owner may reassign). After consensus-links-boot-tiebreak, which touches the same transport.

## May land early

None.

## Tasks

One contributor: implementation, strong tier, high effort; one correctness review.

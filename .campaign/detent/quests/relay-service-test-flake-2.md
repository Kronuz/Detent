# relay-service-test-flake-2: test_relay_service passes 50 of 50: the election-time layouts failure at :818 found at its cause

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status relay-service-test-flake-2`.

## Outcome

relay-service-test-flake landed (Detent:deb6bc3b) with its 404 retry, alpha 1 and the election void, but its A2 loop was 49 of 50: job 261202-005355-e8a152 failed worker 1 run 2 at :818 `the layouts reach only {'base', 'block'}`, during an election (layouts answered 503 not_ready and with an authority hint at 01:57:15-16). The land gate accepted the row with one passing job (tool bug reported to campaign-v3). After this quest the cause is named and fixed and the loop passes 50 of 50.

## Acceptance criteria

- A1 The journal names :818's cause in e8a152's run from its logs, and a test or probe fails without the fix (a test race: fix the wait, checks exact, D152; a relay or authority defect: fix the product).
- A2 test_relay_service passes 50 of 50 under light load: two jobs of 5 parallel loops x 5, both passing.
- A3 The suite and CI pass.

## Contracts

None.

## Decisions

Lead, 2026-12-02: follow-up of relay-service-test-flake, whose A2 landed at 49 of 50.

## May land early

None.

## Tasks

One contributor: implementation, strong tier, high effort.

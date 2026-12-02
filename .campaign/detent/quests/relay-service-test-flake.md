# relay-service-test-flake: test_relay_service passes under load: its two flaky assertions are fixed at their cause

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status relay-service-test-flake`.

## Outcome

`test_relay_service` fails intermittently in suites on main's code: job 261201-172018-e79c80 (`the layouts reach only {'block', 'section'}`, test_relay_service.py:818) and job 261201-191300-4cc875 (`relay C failed a sync on a source that refused: ... sync_failures 1`, :784). Each is either a test race (fix the test's wait, checks stay exact, D152) or a relay defect (fix the relay). After this quest the test passes 50 of 50 under light load.

## Acceptance criteria

- A1 For each assertion, the journal names the cause with a log or probe that reproduces it, and the fix addresses that cause; a test or probe fails without the fix.
- A2 `test_relay_service` passes 50 of 50 under light load (a job looping it), at the fix.
- A3 The suite and CI pass.

## Contracts

None.

## Decisions

Lead, 2026-12-01: a flaky suite test blocks every Detent landing's verify; found in server-composition-adoption's and authority-restart-wake's verifies.

## May land early

None.

## Tasks

One contributor: implementation, economical tier, medium effort.

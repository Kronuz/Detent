# relay-write-retry: Relay test harness: a write resent after a lost answer is confirmed, not read as refused

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status relay-write-retry`.

## Outcome

The relay test harness's `Run.write()` (tests/detent_relay/test_relay_service.py) resends a POST after an attempt's answer is lost (OSError, HTTPException, a non-200). When a resend of the same transaction answers `no_change`, `write()` confirms by value that the lost attempt applied it (a read-back of the namespace equals the transaction's operations) and returns it as applied, printing that it was resent after a lost answer. A first-attempt `no_change`, or a resend whose read-back differs, still fails the caller's `status == applied` check. This closes the failure test_relay_read_lease showed twice on CI macOS arm64 (rc5-freeze at Detent:d8191bd5 and Detent:faf14718: `transaction refused ... 'status': 'no_change', 'sequence': 114` in stopped()), which blocks rc5-freeze's CI.

## Acceptance criteria

- A1 A resend after a lost answer that the server answers `no_change` is confirmed by a read-back and returned as applied; a first-attempt `no_change` and a resend whose read-back differs still fail: a new test (tests/detent_relay/test_relay_write_retry*) that loses an answer after the server applied the write (a proxy that drops the response, or a forced client timeout), with a fails-without job at the code before the fix.
- A2 The class: every caller of `write()` and every other helper in the harness that resends a POST is listed in the journal with file:line, and each goes through the one confirmed path; no caller loosens its own check (D152).
- A3 A mutant of `write()` that accepts any `no_change` on a resend without the read-back is killed by A1's test (--fails-without).
- A4 The suite passes at the landed code (a job tagged --for A4).
- A5 [ci] CI is green at the landed commit, macOS arm64 included.

## Contracts

None: test harness only.

## Decisions

- Lead (2026-12-17): pulled into the Release milestone ahead of D193's hold because rc5-freeze's CI is red on this harness defect; read-lease 20/20 at both the rc5-freeze head and main on the x86_64 host (jobs 261217-092701-30cad4, 261217-092703-01f658), so the defect shows only on CI's slower arm64 runners. Verify first how the server answers a resent sequence (the relay or authority code that returns `no_change`), and cite it.

## May land early

None.

## Tasks

One contributor: implementation, sonnet, medium.

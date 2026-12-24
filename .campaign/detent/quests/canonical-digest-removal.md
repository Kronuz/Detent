# canonical-digest-removal: Remove the unread canonical command digest

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status canonical-digest-removal`.

## Outcome

After D257 a receipt keeps the SHA-256 of the request's `/transactions` body, and nothing reads the
canonical command digest the codec still computes (state_codec.cc:511-520, state.hh:164-185, per
the cli-set architecture review, Detent:1de66c48). It is removed: one digest per request, computed
in one place, with no dead encoder or field left behind.

## Acceptance criteria

- A1 No canonical command digest is computed or stored: grep finds no caller, and the authority unit tests still pass (test_authority_state, test_authority_service), with values checked.
- A2 Receipt identity is unchanged: a resend with the same bytes returns the original receipt, and one with other bytes gets identity_conflict, at the landed code: test_set's same_bytes and diverged_receipt cases.
- A3 The suite passes: the suite check.
- A4 [ci] CI green at the landed commit.

## Contracts

None changes: the body digest of D257 is the only identity, on the wire and in the log.

## Decisions

D257, D258 (lead).

## May land early

None.

## Tasks

None: one contributor (maintenance, economical, medium).

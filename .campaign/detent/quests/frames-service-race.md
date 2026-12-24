# frames-service-race: test_authority_frames_service answers byte for byte under load

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status frames-service-race`.

## Outcome

`test_authority_frames_service` passes under parallel suite load as reliably as alone, and the
cause of its byte-for-byte failure is named: either the test's oracle reads a layout the service
can rewrite before it answers (a test race), or the service serves frames that differ from
`encode_session_frames` for the cursor it was given (a product bug). Seen twice, both times inside
a full `ctest -j4` suite under heavy host load: 261214-192632-93df7a (agent-residency-cap) and
261214-221951-fa21d3 (authority-stop-tests), "frames service invariant at 389"
(`test_frames_service.cc:389`, `check(body == d::encode_session_frames(...)) // Byte for byte.`).
It passed 10 of 10 alone (261214-205056-ca2082). Hunt row: .campaign/detent/hunt.md.

## Acceptance criteria

- A1 The cause, named with evidence in the journal: a reproduction under load (the test repeated
  beside CPU burners, or a deterministic hook) that fails at the base, and the mechanism (which
  write moves the layout or the answer between the oracle's read and the request).
- A2 If a test race: the test pins what it compares (the layout or cursor it built the oracle from)
  without loosening the byte-for-byte check (D152); the reproduction passes 50 of 50 under the same
  load, and fails at the base (fails-without). If a product bug: stop, write it under "Blocked on"
  with the evidence; the lead opens the product fix.
- A3 The suite passes at the head.

## Contracts

None: tests only, unless A2 finds a product bug.

## Decisions

Lead, 2026-12-14: release blocker, since it fails suites that gate landings. D152 holds.

## May land early

None.

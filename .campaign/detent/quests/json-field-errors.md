# json-field-errors: Every JSON field refusal names the field, through one shared helper

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status json-field-errors`.

## Outcome

A configuration file or request body with an unknown, duplicate or missing field is refused with a
message that names the field, e.g. `unknown field "certificate_sha256"`, `duplicate field "pins"`,
`missing field "address"`, with the component's existing prefix where it has one. Today four copies
of one `fields()`/`field()` helper refuse without naming it (authority-spki-pins review N1):
`src/detent_authority/service_internal.hh:27`, `src/detent_relay/configuration.cc:25`,
`src/detent_delivery/configuration.cc:20`, `src/detent_distribution_http/session_request.cc:36`.
They become one helper in one place, used by all four; the relay's top-level process-field allowance
stays, as an argument. Refusal behavior is unchanged: the same inputs are refused, only the text
names the field. A key echoed into a message is escaped (no control bytes, quotes escaped) and
capped (e.g. 64 bytes, then `...`), since request bodies come from clients.

## Acceptance criteria

- A1 One helper: the four local copies are gone and every site calls the shared one
  (`grep` in the journal); the suite passes.
- A2 Each site has a value test asserting the exact message for unknown, duplicate and missing
  fields (authority config, relay config, managed delivery config, session request), including
  `test_voter_hosts.cc:111`'s case; each fails at main.
- A3 A key with a control byte, a quote and 1,000 bytes is echoed escaped and capped: a value test.
- A4 [artifact] Docs that quote the old messages are updated (`grep -rn "unknown or duplicate"`
  over docs/ and site/ returns nothing).

## Contracts

Error message text only; no wire, format or status-code change.

## Decisions

- Lead (2026-12-16): name the field rather than keep the message (review N1's two options); one
  helper rather than four copies.

## May land early

None; it is small.

## Tasks

- T1 Whole quest (implementation, economical, medium).

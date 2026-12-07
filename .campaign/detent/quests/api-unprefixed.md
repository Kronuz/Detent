# api-unprefixed: HTTP routes carry no /vN/ prefix and sessions no protocol version

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status api-unprefixed`.

## Outcome

Every Detent HTTP route drops its `/v1/` or `/v2/` prefix (D190): `/health`, `/read`, `/open`,
`/close`, `/transactions`, `/result`, `/distribution/session/{open,next,close}`,
`/history/{layouts,file}`, and any route left after namespace-s6-authority-delete. With one session
protocol left after s6, the session request's `version` field and the `X-Detent-Session-Version`
header are removed too. Every client in the tree (managed agent, relay, CLI, tools, tests) calls the
new paths; docs and the website name only them. Nothing keeps an old path (D43).

## Acceptance criteria

- A1 No route, client, test or doc names a `/v1/` or `/v2/` HTTP path, the session `version` field
  or `X-Detent-Session-Version`: a grep job over the tree (excluding `.campaign/`) that prints its
  matches and fails on any, and the native suite.
- A2 The old paths are gone, not aliased: a test asks the authority and a relay for `/v2/read`,
  `/v1/health` and `/v2/distribution/session/open` and gets 404, and the new paths answer.
- A3 [artifact] `site/src/content/docs/reference/http-api/authority.md` documents the one session
  protocol (the one agents use), not the removed version 1 request; CHANGELOG names the change.

## Contracts

Changes Detent's HTTP API paths and the session request body. Nothing outside this repository calls
them (Xapiand does not).

## Decisions

- D190 (owner, "Remove the prefix"): no `/vN/` prefix; versioning arrives only when a breaking change
  needs it (an optional header or field whose absence means the original).
- The session `version` field and header go with it (lead, under D43): after s6 one protocol is left.

## May land early

None: the paths are the public API.

## Tasks

None; one contributor (maintenance, economical, medium). First step: survey every caller of the
paths and of session version 1, and record the list in the journal.

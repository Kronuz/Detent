# consensus-founding: Founding primitives in consensus: found_ca, found_node, the SPIFFE prefix builder, public publish, Issuer SANs

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-founding`.

## Outcome

Consensus exposes founding: `found_ca(cluster, common_name, valid)`, `found_node(ca, ca_key, prefix, node, sans, valid)`, the SPIFFE prefix builder and `publish` as public API in `include/consensus/transport/founding.h`, moved from Xapiand `identity.cc:232-273,357-389`, and `Issuer` takes optional DNS and IP SANs, so Detent and Xapiand found by one mechanism (D239).

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A1 A founded CA and leaf verify; each SAN and the backdate are present; `found_node` given the CA's notAfter gives the leaf the same notAfter: unit tests, a job tagged `--for A1`.
- A2 Existing admission and Issuer tests pass unchanged: the suite check.
- A3 [artifact] A mechanism note in consensus docs names the API and its callers.

## Contracts

Provides consensus:founding (the C1 row's signatures). C2 (Xapiand adopting it) is the Xapiand lead's quest, messaged when this lands.

## Decisions

Design: docs/design/quickstart-zero-config.md (landed at Detent:62d011b4), Changes table and its checks; rulings D238-D243. The architecture review .campaign/detent/reviews/quickstart-zero-config-architecture.md (Detent:cd66f8f0) explains R1 and R2.

## May land early

Tests and internal code behind them; nothing user-visible before the review.

## Tasks

None planned; one contributor.

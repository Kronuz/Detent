# consensus-peers-spki: consensus transport::Peers authenticates voters by SPKI pin

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-peers-spki`.

## Outcome

consensus `transport::Peers` authenticates a voter by the SHA-256 of its certificate's
SubjectPublicKeyInfo (`key_pin`, as `NodePins` already does), not by the whole certificate's
digest. A renewed certificate on the same key is accepted; a certificate on another key is
refused, whoever signed it. `certificate_fingerprint` and its uses go (greenfield, D43). Detent's
authority-spki-pins (D208) needs it before release 1's tag: Detent's voters authenticate through
`Peers` (Detent service_runtime.cc:963).

## Acceptance criteria

- A1 `Peers` (tls.h `validate_peer_identity`, `authenticated_voter`) pins by SPKI: tests by value that a
  renewed certificate on the same key is accepted and a CA-signed certificate on another key is
  refused, each failing without the fix (--fails-without).
- A2 `certificate_fingerprint` is gone from include, test, bench and docs: a grep job.
- A3 A mutant that compares the certificate digest again is killed.
- A4 [artifact] `docs/mechanisms/admission.md` states the pin (what is hashed, what renewal keeps).
- A5 The suite, TSan and CI pass.

## Contracts

<What this quest provides or consumes (APIs, formats, protocols), stated precisely enough that a
quest depending on it can start before it lands.>

## Decisions

- Lead (2026-12-09): split from authority-spki-pins, whose contributor found `Peers` still pins
  whole certificates (consensus 1c52e445); msg-274 had deferred it to worker-pump-removal, which
  is after release. Small and before the tag (D208).

## May land early

None: security surface.

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

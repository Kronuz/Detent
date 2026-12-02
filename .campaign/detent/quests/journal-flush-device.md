# journal-flush-device: journal::Host::flush_device() forwards to the IO's device flush

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status journal-flush-device`.

## Outcome

`journal::Host::flush_device()` forwards to its IO's `flush_device()`. Xapiand's strata-refound (B13, gates X1), design approved at strata:c10202cb (strata `docs/design/refound.md`; review in Xapiand `.campaign/xapiand/reviews/strata-refound-design.md`); asked in msg-566.

## Acceptance criteria

- A1 A test with a recording IO shows `Host::flush_device()` reaches `IO::flush_device()` once per call, and propagates its failure.
- A2 [artifact] journal docs name the call; CHANGELOG line.
- A3 The suite and CI pass.

## Contracts

Consumes `completion:flush_device`; provides `journal:flush_device` to Xapiand's strata.

## Decisions

Lead, 2026-12-01 (D182). After completion-flush-device and journal-rule5-power-cut (host.h).

## May land early

None: public API.

## Tasks

One contributor: implementation, economical tier, medium effort.

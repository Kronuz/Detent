# faultlab-flush-device: faultfs and the recorder model IO::flush_device() as a crash-model op

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status faultlab-flush-device`.

## Outcome

completion's `IO::flush_device()` (completion-flush-device, pure virtual) is implemented by faultlab's faultfs `io` and its `recorder`, as an op the crash model knows: faults can be injected on it like `sync_directory`, and in plain flush mode a device flush makes every write already synced through this filesystem durable (what a crash keeps after it), while in full mode it changes nothing. Journal's and every downstream suite then compile against completion's new IO.

## Acceptance criteria

- A1 faultfs tests: a fault on `flush_device` fails the call like `sync_directory`'s; in plain mode, a write synced before `flush_device` survives a crash after it and one synced after it may not; full mode unchanged. A test fails without the model (mutant: flush_device a no-op in plain mode).
- A2 The recorder records and replays `flush_device` against real and shadow IO.
- A3 [artifact] faultlab docs name the op and its crash semantics; CHANGELOG line.
- A4 The suite and CI pass, completion pinned at completion-flush-device's head (re-pinned to completion main when it lands).

## Contracts

Consumes `completion:flush_device`; provides `faultlab:flush_device` to journal-flush-device and every faultlab user (consensus, strata).

## Decisions

Lead, 2026-12-01 (D182): `flush_device` stays pure virtual, since a default (e.g. calling `sync_directory`) would let a wrapping IO such as strata's counted_io silently drop the device flush. Every IO implementer adds it when it re-pins completion: faultlab here, journal in journal-flush-device, consensus at its next pin, strata and Xapiand on their side.

## May land early

None.

## Tasks

One contributor: implementation, economical tier, medium effort.

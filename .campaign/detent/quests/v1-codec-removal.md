# v1-codec-removal: One cursor type: the internal v1 snapshot/delta codec and the old Cursor are gone

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status v1-codec-removal`.

## Outcome

Detent has one cursor type. The v1 snapshot/delta wire codec (`distribution::SnapshotDecoder`,
`DeltaDecoder`, `SnapshotEncoder`, `DeltaEncoder`, `SnapshotSource`, `DeltaSource`, protocol.cc),
the old `Cursor`, `frame_cursor`, `namespace_cursor(const Cursor&)` and `UpdateKind::Progress` (with
`paged_plan.cc`'s progress branch and `test_paged_progress_recovery`) are gone. Every fixture that
built stores through the codec builds them through `FrameInput` (W6) instead: src/detent_testing's
generation writer, tests/detent_local, tests/detent_distribution, tests/detent_agent, the relay,
system and delivery fixtures, the benchmarks and tools/w5 (the list is in
namespace-s6-authority-delete's journal, Blocked on). Greenfield (D43): nothing left behind.

## Acceptance criteria

- A1 A grep job finds none of the removed names in src, include, tests, benchmarks and tools; it
  fails at main.
- A2 The suite passes, with every migrated fixture's tests still asserting the same store contents
  (value checks, not counts).
- A3 The benchmarks that used the codec build and run once (smoke): a job.
- A4 [artifact] Docs name one cursor type.

- A5 `tools/w5/w5_store.cc` (it includes `encoded_update.hh` and `update_cache.hh`, deleted by namespace-s6-authority-delete) is ported to sessions or deleted with `docs/perf/pin-wave-w5.sh`, and the stray `tools/w5/.store_*.tmp` files go (s6 review R6).

## Contracts

Internal only: no installed header changes (`include/detent/reader.h*`, `include/detent_testing/generation_writer.h` keep their API).

## Decisions

- Lead (2026-12-16): split from namespace-s6-authority-delete A2 (option b); after the release, as
  the codec is not installed.

## May land early

Fixture migrations to `FrameInput`, each with its tests, before the codec's deletion.

## Tasks

- T1 Migrate fixtures, then delete the codec (implementation, economical, medium).

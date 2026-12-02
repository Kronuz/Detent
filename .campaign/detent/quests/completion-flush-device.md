# completion-flush-device: IO::flush_device() flushes the device cache now, in any flush mode

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status completion-flush-device`.

## Outcome

`virtual void IO::flush_device()` flushes the device's write cache now, in any flush mode: `F_FULLFSYNC` on macOS, and on Linux and FreeBSD a directory fsync, shaped like `sync_directory()` (io.h:273). Every backend implements it, including the native ring and AIO ones and the test doubles. Xapiand's strata-refound (B13, gates X1), design approved at strata:c10202cb (strata `docs/design/refound.md`; review in Xapiand `.campaign/xapiand/reviews/strata-refound-design.md`); asked in msg-566.

## Acceptance criteria

- A1 Each backend's test shows `flush_device()` issues the named call (F_FULLFSYNC on macOS, the directory fsync on Linux and FreeBSD) in every flush mode, plain mode included; a mutant that skips it in plain mode fails.
- A2 It reports a failed flush as `sync_directory()` does, and the sync timer (completion-native-sync-timing) times it.
- A3 [artifact] completion `docs/` states what it promises per platform; CHANGELOG line.
- A4 The suite, TSan, ASan and CI (Linux io_uring, FreeBSD, macOS) pass.

## Contracts

Provides `completion:flush_device`, consumed by journal-flush-device and Xapiand's strata build quest.

## Decisions

Lead, 2026-12-01 (D182): Detent builds it under D177. Starts once completion-native-sync-timing's seam lands early and its completion file set narrows.

## May land early

None: public API.

## Tasks

One contributor: implementation, economical tier, medium effort; correctness review.

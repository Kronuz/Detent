# completion-native-sync-timing: storage_wait_ns counts native job syncs on io_uring and FreeBSD AIO

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status completion-native-sync-timing`.

## Outcome

The completion library reports when a native Sync or SyncData primitive (io_uring's IORING_OP_FSYNC, FreeBSD's aio_fsync) starts and completes, so detent-authority's `storage_wait_ns` counts job syncs on Linux's default backend and FreeBSD as it does on the timed backends: one counting rule on every backend. Until then the figure is a documented lower bound there (authority-restart-wake round 5, lead ruling msg-3).

## Acceptance criteria

- A1 A completion test per backend (io_uring, FreeBSD AIO, the thread pool) checks that a native sync's reported start and end bound its real duration, by value.
- A2 detent-authority's restart_wake test on Linux io_uring (CI) counts the history job's syncs in `storage_wait_ns`, and fails without the seam.
- A3 [artifact] completion's `docs/mechanisms/` and Detent's AUTHORITY_READINESS.md state one counting rule with no backend exception.
- A4 The suite, TSan and CI pass, on Linux and FreeBSD.

## Contracts

Provides a completion seam for native sync timing; detent-authority's StorageWait consumes it.

## Decisions

Lead, 2026-12-01: option 3 of authority-restart-wake's round-5 question, after option 1 lands there.

## May land early

The completion seam, behind tests.

## Tasks

T1 Implementation (strong tier, high).

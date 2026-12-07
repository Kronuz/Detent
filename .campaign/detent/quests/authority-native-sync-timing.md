# authority-native-sync-timing: storage_wait_ns counts native job syncs on Linux io_uring and FreeBSD AIO

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status authority-native-sync-timing`.

## Outcome

detent-authority's `storage_wait_ns` counts every sync of its storage, the history job's native syncs on Linux io_uring and FreeBSD AIO included, through completion's SyncTimer (landed at completion:c81a601). The per-slot `fsync`/`fcntl`/`fdatasync` wrappers are replaced by one slot timer, and the figure is no longer a lower bound on any backend.

## Acceptance criteria

- A1 The restart_wake test on Linux io_uring (CI) counts the history job's syncs in `storage_wait_ns`, and fails without the timer (a mutant that drops it).
- A2 restart_wake's existing 50 ms checks stay exact (D152), and its light x24 run passes.
- A3 [artifact] `docs/AUTHORITY_READINESS.md` states one counting rule with no backend exception.
- A4 The suite and CI pass.

## Contracts

Consumes `completion:sync_timer` (`SyncTimer`, `PosixIO::time_syncs`) at completion:c81a601 or later; pin bump in Detent.

## Decisions

Lead, 2026-12-01 (D183): split from completion-native-sync-timing, whose quest repo is completion and cannot carry Detent's changes.

## May land early

None.

## Tasks

One contributor: implementation, economical tier, medium effort.

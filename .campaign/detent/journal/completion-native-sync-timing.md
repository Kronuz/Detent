# completion-native-sync-timing: journal

State: waiting on jobs 261201-162355-825da4 261201-162401-d47598 261201-162420-2f2527, CI 46778616539
Quest: .campaign/detent/quests/completion-native-sync-timing.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Design (before code)

One seam, one shape on every backend: a `SyncTimer` in the file's `SyncSeam` (posix_sync.h).

```cpp
enum class SyncRun : unsigned char { call, queued };      // kronuz::journal, public
using SyncTimer = void (*)(SyncRun run, bool started) noexcept;
PosixIO::time_syncs(SyncTimer);   // before opening files; replace_sync_calls keeps it, it keeps the calls
PosixIO::sync_timer(), PosixFile::sync_timer()   // what a native queue reports through
```

- Every blocking sync call (`SyncCalls::sync`, `sync_data`, `full_sync`, the barrier's fcntl; each
  EINTR retry) reports `(call, true)` before and `(call, false)` after, on the thread that blocks.
  That covers drive_synchronously, Inline/HeldCompletion, both queues' fallback workers (the
  thread pool), PosixIO's own methods, batches and directory syncs. Writeback hint and fstat untimed.
- Linux ring: Sync/SyncData of a PosixFile and DirectorySync of a PosixIO report `(queued, true)`
  in `submit`, after every throwing check and before the SQE is published; `(queued, false)` when
  `poll` consumes the CQE (error or not). FreeBSD: Sync/SyncData report `(queued, true)` before
  `aio_fsync`, `(queued, false)` at `aio_return`, or at once when aio_fsync refuses (the fallback
  then reports its own `call` pair).
- `run` says whether the reporting thread blocks: the consumer's one rule is "owner blocked in a
  `call` on its thread = owner sync; anything else (a worker's `call`, any `queued`) = a job sync,
  counted while the owner sleeps awaiting it". A native submit/reap runs on the owner's thread
  without blocking it, so thread identity alone cannot tell them apart; hence the flag.
- Interned like the calls: the timer is part of the seam entry, PosixFile stays 2 bytes of SyncCalls.
- Consumer (last task, Detent): `slot_timer<Slot, Queue>` replaces slot_fsync/fcntl/fdatasync
  wrappers; `io.time_syncs(...)` replaces `replace_sync_calls` in production. Lifecycle table:
  completion `docs/mechanisms/sync-timing.md`.

## Doing

Round 1 of the completion side is committed at completion:0100d8f (seam, A1 tests, docs). Mutant
for fails-without: completion:d6f119de (local branch mutant/native-sync-timing-call: blocking syncs
tell no timer). Local: macOS suite 25/25; Linux (Docker, gcc 13) sync_* and core pass, but Docker's
kernel has no io_uring (ENOSYS), so the ring and FreeBSD timing run in CI only.

Jobs (round 1): 261201-162355-825da4 A1 sync_* tests at 0100d8f; 261201-162401-d47598 A1
fails-without at mutant d6f119de; 261201-162420-2f2527 A4 suite at 0100d8f (built; replaces verify
job 261201-162405-a55fe2, cancelled: verify's suite runs ctest with no build step in the slot the
mutant job rebuilds). CI run 46778616539 (Linux x86_64/arm64 incl. io_uring ring timing, FreeBSD
aio_fsync timing, macOS, ASan/UBSan, TSan) on the pushed branch.

## Next

1. Completion seam + A1 tests; local suite (macOS), Linux in Docker; push for CI (Linux, FreeBSD).
2. Docs: completion-seam.md's "native path does not" sentence, CHANGELOG.
3. Last task (after authority-restart-wake lands): Detent consumer: pin bump, slot_timer,
   AUTHORITY_READINESS.md one counting rule (A3), restart_wake on io_uring counts history syncs (A2).

## Blocked on

Nothing for the completion side. A2/A3's Detent half waits on authority-restart-wake landing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

# completion-flush-device review: correctness

Commit: completion:9dc82d7dfce59bd8522e0a6ae9f8b9d9ba1e8294
Verdict: CHANGES
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

The code does what the quest file says on every path I checked. The one blocking finding is the
promise the docs make for Linux and FreeBSD (A3): they claim a device cache flush that a directory
fsync does not always issue. The fix is text only.

## Evidence I relied on

- 261201-174219-179f3b (macOS, Debug, sync suites, passed). `plain_protocol` and `full_protocol`
  record exactly one `F_FULLFSYNC` from `flush_device` in each mode. `flush_target` checks that it
  goes through owner.lock while the lock is held and through the directory once it is released.
  `flush_device_refusal` checks that ENOTSUP, EOPNOTSUPP, ENOTTY, EINVAL and EIO in plain mode each
  throw `std::system_error` with that errno and issue nothing after the failure. `full_refusal`
  checks the same in full mode. `timing_flush_device` checks for one `call` pair on the caller's
  thread in both modes. The recorder in `sync_calls_test` calls the real `fcntl` after recording,
  so this job also ran a real `F_FULLFSYNC` on a directory fd.
- 261201-174227-f8b7b1 (fails-without, mutant completion:2437d38, which returns early in plain
  mode; exit 8). It fails for the right reason. `sync_calls` fails with "flush_device is one full
  flush in plain mode, got: (nothing), want: full", and `sync_seam` fails with "flush_device is told
  once, start then end (plain)". No other check fails.
- 261201-174236-30b068 (suite at 9dc82d7, passed).
- CI run 46789428395 at 9dc82d7 passed on every job: linux-x86_64-gcc, linux-x86_64-clang,
  linux-arm64-gcc, linux-asan-ubsan, linux-tsan, freebsd-x86_64, macos-arm64 and macos-x86_64.
  On Linux and FreeBSD, `completion_sync_calls` passed. Its sequence test expects a trailing
  `fsync:dir` from `flush_device` in both modes. `completion_sync_seam` passed too; it checks that
  the timed call is the directory fsync.

## What I checked myself

Scripts are in `.scratch/detent/review-completion-flush-device-correctness/`
(`run.sh`, `probe.cc`, `CMakeLists.txt`).

- 261201-175642-fab5ac runs `flush_device` on the real macOS kernel (APFS, Apple SSD), with no
  seam, at 9dc82d7, under light load. The medians below show the signature of a device cache flush;
  they are not published numbers.
  - `fcntl(dirfd, F_FULLFSYNC)` returns 0 and takes 41.7 ms. On a file it takes 57.0 ms, and
    `fsync(dirfd)` takes 2.4 us. A directory fd is valid for `F_FULLFSYNC` and pays the full device
    flush.
  - In plain mode, `flush_device` takes 57.4 ms through owner.lock and 57.4 ms through the
    directory. Plain `sync_directory` takes 2.1 us. Both targets flush in plain mode and neither
    throws.
  - In full mode, `flush_device` takes 41.3 ms through owner.lock and 57.1 ms through the
    directory, about the same as full `sync_directory` (57.1 ms).
  - Choosing between the targets is sound. owner.lock is opened inside the directory
    (`open_file("owner.lock")`, posix.h:436), so both fds are on the same device. The same choice
    already serves `sync_directory`'s full flush (posix.h:285).
  - Earlier jobs 261201-175100-2d3727 and 261201-175224-1310d7 failed because of my probe script:
    its build output was discarded, and it named `PosixIO` in `kronuz::io::completion`, where
    the class lives in `kronuz::journal`. Neither failure says anything about the quest's code.
- Linux and FreeBSD kernel sources (fetched 2026-12-01):
  - XFS: in `fs/xfs/xfs_file.c`, `xfs_dir_fsync` is just `xfs_log_force_inode(ip, false, NULL)`.
    In `fs/xfs/xfs_inode.c`, `xfs_log_force_inode` returns 0 without forcing the log when the
    inode has no pending sequence. So a directory fsync on a clean directory issues no cache flush.
    A file fsync (`xfs_file_fsync`) does call `blkdev_issue_flush` when the log force was a no-op.
  - ext4: `ext4_sync_file` sets `needs_barrier` when the inode's transaction has already committed
    (`jbd2_trans_will_send_data_barrier` returns 0), and then calls `blkdev_issue_flush`. With
    barriers on, the default, a directory fsync flushes. This is from memory of the source; I did
    not re-fetch it.
  - FreeBSD UFS: in `sys/ufs/ffs/ffs_vnops.c`, neither `ffs_fsync` nor `ffs_syncvnode` issues
    `BIO_FLUSH` or `g_io_flush`.
  - ZFS: not verified.
- Q2, the backend question. `PosixIO` is the only concrete `IO` (posix.h:72, `final`). The thread
  pool, io_uring and AIO queues run its methods. `flush_device` is a synchronous member with no
  primitive `Kind`, so it always blocks the thread that calls it, whatever the backend. That
  matches the quest ("shaped like `sync_directory()`"). A caller on a ring or AIO queue owner's
  thread stalls that loop for the flush, which took 40 to 57 ms in the probe above.
  `sync-timing.md` already says it runs on the caller's thread.
- Q3, errors. `flush_device` calls `detail::system_failure` with the call's errno, as
  `sync_directory` does (posix.h:297). It retries only on EINTR. `SyncCalls::issue` never swaps in
  another call (posix_sync.h:195-208). Plain mode on macOS still takes the device row, which is
  `full_fsync`, so there is no fsync fallback for ENOTSUP or EINVAL.
- Q4, timing. `issue` goes through `timed`, which reports a single `SyncRun::call` start and end
  around the call. 179f3b covers this on macOS, and CI covers it on Linux and FreeBSD, where the
  test also checks that the slow seam ran inside the reported interval.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | The docs promise more than the code does. (1) On Linux and FreeBSD, `flush_device` is a directory fsync. That flushes the device cache on ext4 with barriers on. It does not flush on XFS when the directory is clean, and FreeBSD UFS's fsync never issues `BIO_FLUSH`; ZFS is not verified. Yet io.h:102 says "Flushes the device's write cache now" and "(where fsync already flushes)", flush-mode.md's table says "their fsync already asks the device to flush", and the CHANGELOG says "flushes the device's write cache now, in any flush mode". In practice the call adds the directory's own fsync: earlier syncs on ext4 and XFS already flushed when their file fsync ran, and on FreeBSD UFS nothing reaches the platter. (2) On macOS, flush-mode.md says "call it after the writes it must cover". `F_FULLFSYNC` through owner.lock or the directory writes back only that fd's dirty pages and then flushes the drive. Another file's writes are covered only once they have been synced, which is plain mode's `fsync`. A3 asks the docs to state the promise per platform, and Xapiand's power-loss reasoning reads it. | `xfs_dir_fsync` and `xfs_log_force_inode` (Linux master); `ffs_fsync` and `ffs_syncvnode` (FreeBSD main); io.h:102-105, flush-mode.md "flush_device" section, CHANGELOG 2026-12-01 Added, ARCHITECTURE.md `flush_device` row | Text only, no test. State per platform: macOS, a drive cache flush covering data already handed to the drive (call it after the syncs of the writes it must cover). Linux and FreeBSD, the directory's fsync, with earlier syncs exactly as durable as that filesystem's file fsync made them; it is not itself a cache flush on XFS (clean directory) or FreeBSD UFS. A stronger Linux or FreeBSD mechanism is the owner's call and outside this quest. |
| N1 | no | gap | ASan job 261201-174244-4ccd5c failed because of its job spec, not the code. `ASAN_OPTIONS=detect_leaks=1` is unsupported on macOS, so every test aborts before it runs. CI's linux-asan-ubsan passed at 9dc82d7. | job log: "detect_leaks is not supported on this platform" | Rerun without `detect_leaks`, or cite CI's ASan for A4. |
| N2 | no | nit | Mutant d1's kill on Linux and FreeBSD (`tools/mutants.py`: "killed everywhere") is argued from the sequence test and was not run; the `mutants` workflow is dispatch-only. The Linux and FreeBSD error path (a failing directory fsync) has no test either. It is the same `system_failure` line as macOS. | sync_calls_test.cc:505-513; tools/mutants.py d1 | Optional: run `tools/mutants.py --only d1` on Linux. |
| N3 | no | nit | `owner_fd_` is loaded and then used without holding it against `Owner::~Owner` closing the fd (posix.h:293 against 411-412). If a release runs concurrently, the fd number can be reused and `F_FULLFSYNC` can hit an unrelated fd, or fail with EBADF. This is pre-existing: `sync_directory` uses the same pattern (posix.h:285). | posix.h:285, 293, 411 | Optional: a separate quest if releasing during a sync is meant to be supported. |
| N4 | no | nit | The new pure virtual breaks every downstream `IO` subclass at its next pin bump: journal `include/journal/host.h`; faultlab `faultfs/io.h` and `recorder.h`; strata `core/counted_io.hh` and `group/install.hh`; and tests in journal, strata, consensus and Xapiand. Journal's `test/sync_mode_test.cc:280-286` maps `SyncSite` exhaustively, and faultlab's `call_for` model has no device site. The CHANGELOG lists the member under Added and does not tell implementers they must add it. | `git grep "void sync_directory() override"` across those repos | Optional: one CHANGELOG clause. journal-flush-device absorbs the rest. |
| N5 | no | nit | The quest changes files outside its file set: AGENTS.md, ARCHITECTURE.md and tools/mutants.py. | `campaign brief` | The lead widens the set or accepts it. |

## Not run

- Linux io_uring and FreeBSD AIO on real hardware outside CI, and any Linux filesystem other than
  CI's default. The XFS and UFS statements come from kernel source, not from a run. ZFS is not
  checked.
- TSan job 261201-174250-c6689f was still queued when I finished. I read only CI's linux-tsan for
  TSan.
- Whether `F_FULLFSYNC` reaches the drive on external, USB or Thunderbolt media. The probe measured
  only the internal Apple SSD.
- Notes: I ran as a subagent, not as a session of my own, so this review has no
  `detent · reviewer completion-flush-device correctness` session title.

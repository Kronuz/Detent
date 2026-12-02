# consensus-join-identity-sync: journal

State: ready for review
Quest: .campaign/detent/quests/consensus-join-identity-sync.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 at consensus:83c8985, pushed (CI runs the sanitizers). Jobs queued: 261202-022009-d1c4c0
(A1 save + issue), fails-without 261202-022011-f5fdb4 (save-raw-fsync), 261202-022014-b28552
(save-no-directory-sync), 261202-022025-f90ab6 (save-in-place), 261202-022029-411421
(save-key-any-mode); suite 261202-022033-b83b7a (A3).

## Next

1. When the lead grants CMakeLists.txt and docs/mechanisms/admission.md (Blocked on): link faultlab
   to the admission test, register case `crash`, drop its `__has_include` guard, update the
   doc's save paragraph, and run `crash` as an A1 job.

## Blocked on

Lead: two files outside my set.

1. `CMakeLists.txt`: `faultlab::faultlab` on `consensus_transport_admission_nodes_test` and `crash`
   in its case list (two words). The faultlab crash case is written and passes locally (faultlab's
   include added by hand, uncommitted): macOS full and Linux, save_join_key 6 mutations x 32
   seeds, Joined::save 17 x 32, every file absent or whole, certificate last, all new once returned;
   the control, macOS plain, tears a returned save's file in 11 crashes. Until linked it compiles
   to a stub and is not in ctest. Options: grant me the file (recommended), or the lead adds the
   two words.
2. `docs/mechanisms/admission.md` (Joining, the `Joined::save(directory)` paragraph): now stale;
   the new signature and sequence are in CHANGELOG.md. Grant it, or the lead edits it.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261202-022009-d1c4c0 (save: counts by value through PosixIO's sync seam; macOS full: save_join_key 2 fsync + 2 F_FULLFSYNC, Joined::save 5 fsync + 3 F_FULLFSYNC; plain: 2/5 fsync, 0 F_FULLFSYNC; Linux: 2/5 fsync, 0 fdatasync); fails-without 261202-022011-f5fdb4 (save-raw-fsync), 261202-022014-b28552 (save-no-directory-sync), 261202-022025-f90ab6 (save-in-place), 261202-022029-411421 (save-key-any-mode) |
| A2 | 261202-022121-2236ae (grep of consensus and journal include/ finds no raw sync); the sweep and verdicts below |
| A3 | 261202-022033-b83b7a (suite); TSan and the Linux matrix in CI on the pushed branch |

Main fails A1 trivially: the test calls the IO-taking API, which main lacks; the mutants are the
meaningful fails-without (each reverts one piece of the fix at the branch).

### A2 sweep: raw syncs outside the sync kinds (grep fsync, fdatasync, F_FULLFSYNC, F_BARRIERFSYNC, sync_file_range, syncfs, msync, O_SYNC/O_DSYNC, and file writes by open/rename/ofstream)

| Site | Verdict |
|---|---|
| consensus `admission_join.h:415,426` (raw fsync of the identity files and directory) | Fixed here: through the completion IO |
| consensus `bench/flow_bench.cc:246,248` (F_FULLFSYNC on macOS, fdatasync elsewhere) | Bench barrier, the journal's full-mode call per platform; no durable state. Fine |
| journal `bench/bench.cc:77-82` (raw arm, call chosen by `sync_call`) | Bench comparison arm, driven by the one table; fine |
| journal `bench/bench.cc:186` (fsync of the raw arm's scratch directory) | Bench scratch setup, not durable state; fine |
| journal `test/sync_mode_test.cc:102-112` | The seam's recorder forwarding to the real calls; fine |
| consensus and journal `include/` otherwise | No raw sync and no file write outside the IO |

## Result

`save_join_key(io, key)` and `Joined::save(io)` write through a completion IO and its syncs
(`join_detail::publish`): stage every file, sync them as one batch, rename all but the
certificate, sync the directory, rename the certificate, sync the directory. `joined_files(dir)`
gives the paths. Tests: `test/transport/admission_nodes_test.cc` cases `save` (seam counts,
modes, kills) and `crash` (faultlab; pending the CMake link). CHANGELOG.md 2026-12-02.

## Rulings I made

1. API takes `kronuz::journal::IO&` (the identity directory's, built with the journal's flush
   mode) instead of a path: one sync table, testable with the seam and faultfs; greenfield, no
   compat. Returns nothing; paths via `joined_files`.
2. Every identity file takes the IO's file mode, so the CA and certificate are 0600 under a
   default PosixIO (were 0644 under umask 022); the key is refused before its first byte when the
   IO's mode lets others read it. PosixIO also refuses a shared or foreign-owned directory.
3. All files are staged before any rename, and a directory sync separates the key and CA renames
   from the certificate's: under faultfs's power model, renames since the last directory sync
   survive independently, so the old "certificate last" held only for a kill.
4. No `flush_device`: the criteria ask for the journal's own call per mode, which the IO's syncs
   are; plain mode on macOS keeps plain's promise, as the journal does.

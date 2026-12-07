# consensus-join-identity-sync: journal

State: ready for review
Quest: .campaign/detent/quests/consensus-join-identity-sync.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 at consensus:854507b (83c8985 plus the CMake link of faultlab, the `crash` case and the
doc). Jobs at the head: A1 `crash` and its fails-without at mutants save-in-place and
save-no-directory-sync, the suite. Jobs from 83c8985 (`save` at four mutants, A2 grep) still queued.

## Next

0. Waiting on jobs 261202-022905-d4612b 261202-022922-b1b41d 261202-022931-485371 261202-022938-25517d, and the 83c8985 ones (f5fdb4, b28552, f90ab6, 411421, 2236ae), all still queued (host load 76) when I stopped; unread.
1. Read the jobs whole when they finish, fill the Evidence table, fold in review findings.

## Blocked on

Nothing. (CMakeLists.txt and docs/mechanisms/admission.md granted; both done.)

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | crash at the head 261202-022905-d4612b (faultlab, every cut, each file absent or whole by value), fails-without 261202-022922-b1b41d (save-in-place, 4965115) and 261202-022931-485371 (save-no-directory-sync, f9b8996); 261202-022009-d1c4c0 (save: counts by value through PosixIO's sync seam; macOS full: save_join_key 2 fsync + 2 F_FULLFSYNC, Joined::save 5 fsync + 3 F_FULLFSYNC; plain: 2/5 fsync, 0 F_FULLFSYNC; Linux: 2/5 fsync, 0 fdatasync); fails-without 261202-022011-f5fdb4 (save-raw-fsync), 261202-022014-b28552 (save-no-directory-sync), 261202-022025-f90ab6 (save-in-place), 261202-022029-411421 (save-key-any-mode) |
| A2 | 261202-022121-2236ae (grep of consensus and journal include/ finds no raw sync); the sweep and verdicts below |
| A3 | 261202-022938-25517d suite at 854507b (supersedes 261202-022033-b83b7a at 83c8985); TSan and the Linux matrix in CI on the pushed branch |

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
modes, kills) and `crash` (faultlab, linked). CHANGELOG.md 2026-12-02.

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

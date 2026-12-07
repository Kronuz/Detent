# detent-faultlab: journal

State: ready for review at ca55dc19e9a6 (main merged, docs only); A1 and A3 rerun there; A4 is ci:47926959050 at 065139e3 (lead)
Quest: .campaign/detent/quests/detent-faultlab.md (the lead's; never edit it)

## Doing

1. A3: `target_compile_definitions(faultlab INTERFACE FAULTLAB_CHECK_COUNTS=1)` in the root CMakeLists.txt where faultlab is made available.
2. A2: tests/support/power_cut.hh, one model for both power-cut tests (see Rulings 2).

## Next

1. Convert test_agent_store_crash.cc, then test_paged_publication_artifacts.cc, onto power_cut.hh; link faultlab::faultlab in both CMakeLists.
2. Jobs: A1 grep, A3 compile commands, A2 --fails-without (agent: n6-rename-before-fsync.patch via agent_store_mutant.sh; paged: paged_power_cut_mutant.sh f2 and owners-unsynced), A4 suite.

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | job 261207-111516-c6bd7c (git grep passes iff no hit) |
| A2 (round 2, at 065139e3: review F1 fifth cut Entries::Resurrected, six cuts per event) | agent passing 261207-134814-93ec2e; paged passing 261207-134811-35b4e5; paged fails-without f2 261207-134811-f8e605, owners-unsynced 261207-134811-cd707a; agent n6 fails-without 261207-134900-c47f92 (forced at 065139e3) |
| A2 (round 1) | one model: tests/support/power_cut.hh, used by both tests (c8a4a456). agent n6-rename-before-fsync fails-without 261207-111526-63663c (a cut kills it); paged: passing run at 51853dcb 261207-123551-7f5858, fails-without f2 261207-123913-eff2cc and owners-unsynced 261207-123918-22221d (the earlier 261207-111530-54ff69 and -361b6d failed at the counters, superseded) |
| A3 | root CMakeLists.txt sets it once on `faultlab`; job 261207-111521-09985a (tests/support/check_faultlab_counts.py over compile_commands.json, authority and relay ON) |
| A4 | `ci:ci / macos-arm64` (run 47926959050) (CI green at 065139e3, macos-arm64 runs the suite; main merged only docs since) |

msg-1 (lead: pins settled, merge main, reset State): done; main merged (5a6e4ba3), State and Blocked on reset, no pin moved.

## Result

Review findings: F1 folded in (Entries::Resurrected, ruling 4 corrected); F2 comment reworded; F3 noted in power_cut.hh; F4 left (merges only, no rebase).

## Rulings I made

1. No shim over memory_io.h and no MemoryIO-shaped adapter (coordinator constraint, kept).
2. The recorder (faultlab:0b7a0b0 recorder.h) is a `journal::IO` decorator, and it cannot sit under these two stores: `AgentStore` takes a concrete `std::shared_ptr<c::PosixIO>` (agent_store.hh:86) and works through raw fds of the real directory (`native_directory_handle()`, `openat`, `linkat`, the mmap'd `change` writer: agent_store.cc:87,132,210,391), and DiskStore builds its own PosixIO (disk_store.cc:467). Both are outside my file set, and the raw-fd paths are what `recorder::verify()` rejects. So the shared model keeps the tests' real PosixIO and its sync seam (`replace_sync_calls`) and mirrors the real directory into a faultfs `filesystem` at each seam call and store primitive: the recorder's own scheme (an event is a label plus a snapshot of a shadow faultfs; a cut is that snapshot crashed with a seed and policy; `load` and `materialize` come from recorder.h), with a scan of the real directory standing in for its IO decoration. Cuts are `crash(seed, policy)` with fixed picks (names durable, all applied, or all applied with unsynced unlinks resurrected; durable or current size; old sectors).
3. Lead's msg (campaign-v3 msg-892): no direct `quiet light` holds. Three holds of mine ran before it arrived (configure and build in .scratch/build-fl; one run each of test_agent_store_crash: 48410 cases, 1060 distinct, 0 violations, 263 s; test_local_paged_publication_artifacts: 5336 cases, 173 distinct, 20 s, both exit 0). They are not evidence; every criterion below is resubmitted as a job.
4. The model's cuts are fixed crash picks (names: durable, all unlinks applied, or all applied plus each durable name an unsynced unlink removed, as main's old all-names cut did; size durable or current; sectors old), six per event. faultfs's `name_pick::all` applies every unlink, so it alone is not main's old all-names cut (review F1); `Entries::Resurrected` restores main's variant, so no state the old models covered is dropped (D152). No seeded tear cuts are added, so no new store behavior is exercised.
5. Why the paged mutants died at the counters (jobs 261207-111530-54ff69, -361b6d): the shared model was not at fault. A diagnostic job (the old per-test model, from 5a6e4ba3, under the owners-unsynced mutant on current source) also aborted at `grouped`, not at a cut: since the quest branched from the older kills (0b6a96e94) opening a store trusts a generation's `.live` record (trusted_restart.cc) and reads no owner record, which only ManagedRecovery::recover reads (generation.cc:549-556), so a cut that leaves an owner record zeroed or a pack unsynced still opens Ready, selects the wanted generation and reads its state. The cut's check must read the files: `intact()` in test_paged_publication_artifacts.cc reads the selected generation's `.live` rows and requires each segment's owner record to equal `encode_segment_ownership(row)` and its pack to match the row's length and digest. Run before `PreparedReader::open` in `recovered`, so every cut (main matrix, restarts) checks it. The agent test (n6) already died at a cut.

# detent-faultlab review: correctness

Commit: Detent:cfaac5e51d1d03072541bc3dcba43bbfc1bba6d8 (code at Detent:51853dcbd0e619a03884e4bd90db52ed421410df)
Verdict: APPROVE
Date: 2026-12-07

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- A2 agent fails-without 261207-111526-63663c (at 479d3d38; the agent test and power_cut.hh are
  unchanged to 51853dcb): n6-rename-before-fsync killed at "first power cut after event 0 (start),
  restart, power cut after event 83 (rename table)".
- A2 paged pass 261207-123551-7f5858 at 51853dcb (5336 cases, 173 distinct, 20 kill restarts), and
  fails-without 261207-123913-eff2cc (f2) and 261207-123918-22221d (owners-unsynced) at 98e078e1 (code
  51853dcb), each "MUTANT KILLED BY A CUT"; both die at test_paged_publication_artifacts.cc:271, the
  owner-record line of `intact()`. Logs read whole.
- A3 261207-111521-09985a: 12 faultlab-linked targets, every compile command carries
  `-DFAULTLAB_CHECK_COUNTS=1`. Ran at 479d3d38; CMake files are unchanged to 51853dcb (`git diff
  --stat 479d3d38 51853dcb` touches only the paged test and the journal), so the result holds; the
  lead's `campaign job rerun` restamps it.
- A1 261207-111516-c6bd7c: the grep finds nothing (same reasoning; rerun restamps it).
- A4: CI run 47915124337 at cfaac5e5: linux-x86_64-gcc, linux-x86_64-clang and linux-arm64-gcc
  green when I looked; macos-arm64 still queued. Not judged here; it is the gate's.

## What I checked myself

Scripts in `.scratch/detent/review-detent-faultlab-correctness/` (home checkout), each a job at the
quest head unless noted:

- P1 261207-125905-6af92b and P1b 261207-131414-4870f1 (`p1-differential.sh`, `p1b-classified.sh`,
  `differential.py`): main's per-test model (5a6e4ba3) runs beside power_cut.hh in both power-cut
  tests, fed by the same seam calls and labels. (a) Mirror: at every event of every run (26,358
  events, kill restarts included) the faultfs model's names and bytes equal the real directory's:
  0 differences. (b) Old vs new, over every all-durable-start run (17,252 events; the 102 runs
  that start from a kill are skipped, since main's start state there cannot be rebuilt from faultfs's): kill state, durable/truncate
  and durable/zeros cuts identical at every event; every difference (1,220 paged, 16,082 agent) is in
  the all-names cuts and is of one kind, a name unlinked since the last directory sync that main's
  model brought back (finding F1). Both tests pass under the probe. P1 failed only because its gate
  demanded zero differences; P1b classifies them and passes.
- P2 261207-125910-f9d958, 261207-125914-442bd4, 261207-125918-e21918 (`p2-managed-recovery.sh`):
  `intact()` replaced by the product's own post-open read, `ManagedRecovery::recover` (what
  src/detent_delivery/coordinator.cc:331-341 runs after opening a store). At the fix it passes with
  the same counts; f2 and owners-unsynced die at the same cuts as with `intact()` ("delta after event
  17 (link), kill, restart, power cut after event 51" and "delta after event 1 (fsync directory),
  kill, restart, power cut after event 42"), with the product's "invalid local storage ownership
  record". So `intact()`'s owner-record check is a value check of bytes the product reads
  (src/detent_local/generation.cc:549-556 reads each segment's owner record and requires it equal
  to the mapping's ownership), not a check stricter than the contract.
- P3 261207-125922-422846 (f2) and 261207-125926-9ed2cc (owners-unsynced), `paged_power_cut_mutant.sh`
  at merged main 5a6e4ba3: both "MUTANT NOT KILLED BY A CUT": f2 fails at the old test's line 355
  (`grouped`, the sync order), owners-unsynced at line 172 (`matches`, the counters). Ruling 5's
  claim holds for both mutants (the diagnostic 261207-123158-b32d08 showed only owners-unsynced):
  at main the test still failed under each, but at the counter and order checks, never at a cut.
- P4 261207-131420-8c96d1 (`p4-union-all.sh`): both tests with main's union all-names cut (durable
  names kept beside every live one) in place of faultfs's: both pass (paged 5336 cases, 138 distinct;
  agent 45,494 cases, 699 distinct, 0 violations). The states the new model stopped enumerating hide
  no defect at this code, and faultfs's all-names cut reaches more distinct states than main's did
  (173 and 1,060 distinct in P1b against 138 and 699).
- Risk 3 by reading: CMakeLists.txt:107-112 fetches faultlab only when `DETENT_BUILD_TESTS` and
  `completion::completion` exist; faultlab (pinned 0b7a0b0) is an INTERFACE header-only target that
  fetches nothing when completion is already a target, and `FAULTLAB_CHECK_COUNTS=1` is an INTERFACE
  definition, so only targets linking `faultlab::faultlab` (12, all under tests/) see it. Non-test
  builds fetch and link exactly what they did. src/detent_local/CMakeLists.txt:26 builds
  agent_store and local_publication only under the same `completion::completion` condition, so the
  two newly linked test targets never lack faultlab.
- By reading completion's posix_sync.h (the pinned copy in the job slot): on macOS full mode, a
  group or single-file sync is fsync of each file then one F_FULLFSYNC (`files_sync_devices`), and
  `sync_directory` is fsync(directory) then F_FULLFSYNC; no store code runs between a staged fsync and
  its flush, so the model syncing current bytes at the flush (power_cut.hh `flushed`) captures the
  same bytes main captured at the fsync (P1b confirms: no byte difference anywhere).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | no | gap | The all-names cut changed meaning. Main's `Entries::All` kept every durable name beside every live one (an unlink since the last directory sync never survived); faultfs's `name_pick::all` (power_cut.hh:75 `after_power_cut`) applies every unlink. Ruling 4 and the journal say the cuts are "the four extremes the old models enumerated"; they are not: the new set drops "unlinked names resurrected beside every later create" and adds "every unlink survives". The new extreme is the state at that event, so with a cut after every primitive it covers every event-granular prefix of the namespace ops, which is what an ordered metadata journal can leave; main's extra states were not prefixes. No byte or durable-name difference exists anywhere else. | P1b 261207-131414-4870f1: 17,302 differences, all resurrected unlinks; P4 261207-131420-8c96d1: both tests pass with main's union cut | Correct ruling 4's sentence. Optional, the owner's call: add main's union as a fifth cut to keep non-prefix namespace states (P4 is that cut; it passes today), or keep the four as they are. |
| F2 | no | nit | `intact()`'s comment says a recovery "reads no owner record". The store's open does not, but `ManagedRecovery::recover`, which the product runs after opening (coordinator.cc:331-341), does (generation.cc:549-556), and dies on these cuts on its own. | P2 jobs above | Reword the comment; or call `ManagedRecovery::recover` in `recovered()` instead of re-deriving its checks (one mechanism), keeping the pack digest check if wanted. |
| F3 | no | nit | On macOS a file fsynced but not yet device-flushed is held in `Recording::staged_`, not in the Event's faultfs state, so a kill restart forgets it (main's `after_kill`/`materialize_killed` carried it). Restart cuts are then stricter than the disk, never safer. | power_cut.hh:169 (`staged_.insert`), :91 (`struct Event`) | None needed; or note it in the header. |
| F4 | no | nit | Four `wip: diagnose` commits (305b6d0e, 0fb616e9, d9f1b3d3, 7c23f454) add and later drop tests/detent_local/diag*.sh and test edits; they land in main's history unless squashed. | `git log main..cfaac5e5 -- . ':!.campaign'` | Squash at landing if the lead wants a clean history. |

## Not run

- Linux: the model's non-Apple branch (fsync durable at once, `fdatasync` left unrecorded as in main)
  is CI's; I ran only macOS. Inode-number reuse on Linux (a non-`.tmp-` create reusing a freed inode
  within one event window reads as a rename) is the same heuristic main used; not probed.
- No sanitizer runs; no Debug run of the agent test.
- The authority power-cut tests and test_relay_chain beyond A3's compile-command check.
- Session title: I ran as a subagent of the lead, not a session of my own.

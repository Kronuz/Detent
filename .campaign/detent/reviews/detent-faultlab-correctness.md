# detent-faultlab review: correctness

Commit: Detent:065139e3cf8dcc07d24f8db0c9063bbb92fff68b (follow-up to round 1's Detent:cfaac5e51d1d03072541bc3dcba43bbfc1bba6d8; branch head Detent:2036dcb8 adds only a journal line)
Verdict: APPROVE
Date: 2026-12-07

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Round 2 reviews `git diff cfaac5e5 065139e3 -- tests`: `Entries::Resurrected` and `all_entries` in
tests/support/power_cut.hh, the six-cut loops in both power-cut tests, and the `intact()` comment.

## Evidence I relied on

Logs read whole (grep, not tail), each at 065139e3:

- Agent pass 261207-134814-93ec2e: "T7: 72614 cases (1223 distinct cuts), 148 republished, 58 repairs,
  0 violations" (round 1: 48,410 cases, 1,060 distinct).
- Paged pass 261207-134811-35b4e5: "T7 over DTPAGE03: 7956 cases, 187 distinct, 41 republished, 25
  nested runs after cuts, 20 after kills" (round 1: 5,336 and 173).
- Mutants: f2 261207-134811-f8e605 and owners-unsynced 261207-134811-cd707a, each "MUTANT KILLED BY A
  CUT" at test_paged_publication_artifacts.cc:271 (the same cuts as round 1's P2: "delta after event 17
  (link), kill, restart, power cut after event 51" and "delta after event 1 (fsync directory), kill,
  restart, power cut after event 42"); n6 261207-134900-c47f92 killed at "first power cut after event 0
  (start), restart, power cut after event 83 (rename table)".
- CI 47926959050 at headSha 065139e3: completed, success; every ci job green (macos-arm64,
  macos-x86_64, linux gcc/clang/arm64, asan-ubsan, tsan), headers and freebsd skipped by the plan.

## What I checked myself

Scripts in `.scratch/detent/review-detent-faultlab-correctness/` (home checkout):

- P5 261207-142035-368fd2 (`p5-resurrected.sh`, `p5-resurrected.py` over round 1's `differential.py`):
  main's per-test model (5a6e4ba3) runs beside power_cut.hh in both tests, and its union all-names
  cut (`oafter(Entries::All, ...)`) is compared, unclassified, with `after_power_cut(fs_,
  Entries::Resurrected, ...)` for both data picks at every event of every all-durable-start run. Result:
  paged "DIFFERENTIAL: compared=1472 diffs=0", agent "compared=15780 diffs=0" (17,252 events, the same
  set round 1's P1b compared), mirror diffs 0 in both, both tests exit 0 with the job counts above.
  The `CLASSIFIED: resurrected=` line counts, in this probe, the events where Resurrected differs from
  All (my counter; its label rename did not apply): 610 paged, 8,041 agent, so the cut is not a
  duplicate of All. Risk (1) answered: Resurrected is main's union cut at every compared event.
- Loops, by reading the diff and 065139e3's tests against main's 5a6e4ba3 loops (agent test:359-398,
  paged test:543-566): every site that iterated `{Entries::Durable, Entries::All}` now iterates
  `pc::all_entries` with the same data picks (main matrix Truncate and Zeros; restart and kill inner
  cuts Zeros only), in both tests and in both `state_key`s. No site was missed (`grep Entries::` at
  065139e3 finds only the paged test's `unsynced` check, Durable/Truncate as before).
- Risk (2), by reading: no other test line changed. Dedupe stays sound: the agent `seen` set gates only
  the nested restart, whose run depends on the cut's files and the matrix's fixed lineage, so a
  Resurrected cut equal to an earlier cut skips a restart already run; `state_key` gains two
  fingerprints, which can only split keys, never merge them. Order is Durable, All, Resurrected, so
  every round-1 cut keeps its first-seen status. Counts grow and the round-1 mutant kills are unchanged.
- `try_emplace` keeps the live entry where a durable name now names another inode (a rename over it),
  as main's `names[name] = live` did.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | no | gap (resolved) | Round 1: faultfs's all-names cut applied every unsynced unlink, so main's union cut (unlinked durable names resurrected) was dropped. 065139e3 adds `Entries::Resurrected`; it equals main's union at all 17,252 compared events and both tests loop over it everywhere main looped over All. | P5 261207-142035-368fd2; power_cut.hh:71-90 | Done. |
| F2 | no | nit (resolved) | Round 1: `intact()`'s comment said recovery reads no owner record. Now it names `ManagedRecovery::recover` as the reader. | test_paged_publication_artifacts.cc:261-263 | Done. |
| F3 | no | nit (noted) | Round 1: a macOS fsynced, not-yet-flushed file is forgotten by a kill restart (stricter than the disk). Now stated in power_cut.hh's `after_power_cut` comment. | power_cut.hh:76-77 | Done. |
| F4 | no | nit | Round 1: four `wip: diagnose` commits on the branch. Still there. | `git log main..065139e3` | Squash at landing if wanted. |
| F5 | no | nit | Resurrected gives a resurrected name its durable bytes at durable size for both data picks; main's Zeros zero-extended them to the inode's current size when that inode was still live under another name (a rename away, unsynced, of a file with unsynced growth). No recorded event reaches that case (P5: zeros diffs 0), and the kill-start runs (20 paged, 82 agent) are not compared, as in round 1. | P5; main 5a6e4ba3 agent test:156 | None needed; or use `size_pick::current` for the resurrected names under Zeros if the case ever appears. |

## Not run

- Linux and sanitizer runs are CI's (green above); I ran only macOS.
- The 102 kill-start runs: main's start state there cannot be rebuilt, so P5 skips them (as P1b did).
- Session title: I ran as a subagent of the lead, not a session of my own.

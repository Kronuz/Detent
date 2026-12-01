# persistent-map-adoption review: durability

Commit: Detent:3309a8f06f88
Verdict: APPROVE
Date: 2026-11-30

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261130-083702-8b9256 (A5): checkpoint 155317 B and exports 8900/83809 B, sha256 equal, baseline
  a8bf087 vs the library. The checkpoint goes through `ImageEncoder`, the same encoder `Node::checkpoint`
  streams to disk (`src/detent_authority/state_image.cc:141`, `node.cc:654`), so it covers the on-disk
  checkpoint, not only a test path.
- 261125-063523-9cc50d (native at 233499bb, 219/219): the crash model ran with the library in place:
  `test_authority_history_power_cut` (+`_installs`, `_lagged`), `test_authority_namespace_power_cut`,
  `test_agent_store_crash`, `test_relay_mirror_crash`. `git diff 233499bb 3309a8f0 -- src cmake
  CMakeLists.txt` is empty, so that result stands for the head's code. The native rerun at the head
  (261130-103343-e0a02f) is still queued; it is the lead's gate.
- 261130-103246-65e308 (pins): `tools/check_pins.py` 31 libraries, 41 shared declarations, 0
  mismatches. `persistent-map:4045cbb` is reachable from the public `origin/main` (7817334).
- 261130-082910-580d15 (A6) and 261125-055028-de0f76 (A9, bench at `persistent-map:4045cbb`): I
  re-derived the numbers from their logs instead of rerunning them (see Q4).

## What I checked myself

Scripts are in `.scratch/detent/review-persistent-map-adoption-durability/` in the home checkout.

1. **No write path changed (Q2).** `git diff main...3309a8f0 -- src` touches only
   `src/detent_authority/persistent_map.hh` (the alias) and its `CMakeLists.txt` link line. History,
   checkpoint, store and fsync code is byte-for-byte main's, so the write, flush, rename and
   directory-sync order is unchanged by construction. Main has moved 6 commits since, none in
   `src/detent_authority`. No new crash-model run is needed beyond 9cc50d's.
2. **Library semantics against the private tree, line by line** (`persistent-map:4045cbb:persistent_map.h`).
   1. The balance, put, remove, join, below and from algorithms are identical.
   2. The comparator is stored in the arena; with the default `std::less<>` the order is the same.
   3. Nodes are allocated through `allocator_traits` with `std::allocator`.
   4. The `DeleteNode` retire-or-free logic is the same, and the cursor still retains its root and arena.
   5. `reclamation_pending`, `collect` and the synchronous final teardown in `~Arena` are the same.
   6. `erase_range` differs only by the inverted-range guard. Its one caller passes `name + ":"` and
      `name + ";"` (`state_administrative.cc:151-152`), which is never inverted.

   So the tree shape, the iteration order, and the gating of the stepped image on reclamation
   (`state_image.cc:381-418`) are unchanged.
3. **Every persisted artifact the six maps feed (Q1, Q3): job 261130-104017-edf91e**
   (`history_bytes.sh` + `probe_history_bytes.cc`), comparing main `55a5f13f` (private tree) with the
   head. A5 never ran `directory_` or `sealed_` at all. `directory_` feeds history seal 0 and the
   frames export's directory walk (`state.hh:256`, `frames_export.cc:56`). `sealed_` feeds every later
   seal's sections (`history_layout.cc:105`). The probe's workload:
   - 4 producers, 30 namespaces, sets with overrides, erases, 3% drops (`erase_range`) and
     re-creations, and no-ops.
   - Positions enabled mid-run, and a seal every ≤100 entries with `period` 3, so roll-ups happen.
   - 131 seals, 4574 history files (4.9 MB), 26 live bases, 49 live blocks.
   - A checkpoint and the directory walks at every seal, plus a final snapshot export of every live
     namespace.

   Results:
   - All 4882 artifacts are byte-identical (`diff -r`).
   - In both directions, each build restores and re-encodes all 131 of the other's checkpoints to the
     same bytes.
   - Each build answers 145 reads from the other build's history files, digest-checked against its
     own table, with the same tiers, parts and file names.
   - Each build resumes from the other's checkpoint-65 (after step 3136) and reaches the identical
     final checkpoint.
4. **A6 attribution (Q4): `a6_stats.py` on 580d15's log, plus the contributor's own
   `.scratch/pm/arms.py`.** The method is sound:
   - Everything runs in one binary, with a fresh process per sample and 15 rotating rounds.
   - The A/A controls are the same code run twice.
   - `private2` is the private code at other addresses (`-Wl,-no_deduplicate`); `cb` and `cmp` are
     one-change reverts.
   - Node counts, turns and sums are identical across arms.

   At the outlier case (100K keys, 200 B values) the library is −2.46% against the controls (paired
   −3.90%). My bootstrap 95% CI of the paired median is −12.8%..+1.0%, so a regression above about 1%
   is excluded there.
5. **A9 costs (Q4): `a9_spread.py` on de0f76's log.** The bench is the library's own `bench/bench.cc`
   at the pin. It reports thread CPU, counts every global `operator new`, and runs exclusive, three
   rounds, median. The method fits a cost table, not an A/B. The round-to-round spread of update
   ns/set is a median 17% and at most 45% per cell, and `costs.md` does not state it (N3).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| N1 | no | gap | A5's three files left out two of the six maps (`directory_`, `sealed_`) and every history file (seals, blocks, bases, layout table). The claim "bytes identical" was unproven for those until this review. It now holds: all 4882 artifacts are identical, both directions. | 261130-104017-edf91e; `history_layout.cc:93-105`, `state.hh:250-258` | Cite edf91e beside 8b9256 under A5; no code change. |
| N2 | no | nit | The A6 text (journal, EX-4 row) says "the outlier is code placement". The data shows something narrower: the outlier does not reproduce, and placement alone moves update cost by −4%..+9%. The library's own 100K/34 B row is omitted: +0.46% against the controls, paired +12.03% (range −23%..+74%, p=0.85), an update phase too short (~6 ms) to resolve. | 580d15 log; `a6_stats.py` | Word it as "not reproduced; ≤+1% at 200 B (95%)" and add the library's 34 B row. |
| N3 | no | nit | `persistent-map:7817334 docs/perf/costs.md` gives medians without their spread (17% median, 45% max across three rounds). Its claim "larger batches cost less per set at every key count from 10,000 up" fails at 1M keys with 1 retained version: batch 16 is 8,773 ns and batch 1 is 8,057 ns. | de0f76 log; `a9_spread.py` | State the spread; soften or drop that sentence. A9's rerun 50a3ef can supply the numbers. |

## Not run

- No daemon-level cross-open of a full data directory (consensus log, store, history together)
  written by main. The probe covers the state image and history at the library level. The consensus
  log's bytes do not pass through the maps.
- No ASan/UBSan/TSan (CI's; the branch is not pushed). The native rerun at the head (e0a02f) and the
  A9 rerun (50a3ef) were still pending when I wrote this.
- Not my lens: A4 names 234 native cases, while 9cc50d ran 219. The lead should reconcile the count.

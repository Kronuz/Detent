# last-mile-reads: journal

State: blocked on lead: design check of the lifecycle table (step 6, docs/mechanisms/reader-core.md "Proposed: segments shared"); waiting on jobs 261208-131357-fdbea4 261208-131401-41b913 261208-131402-91a0ad 261208-131410-d1d32a 261208-131414-966a98 261208-131429-4ec5e1
Quest: .campaign/detent/quests/last-mile-reads.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Session 5. Read every job of round 1 whole (no FAIL in any; native fd773e 240/240, pins 5f87e2 0
mismatches). Recorded in docs/perf/last-mile-reads.md, "Steps measured":
- Step 1 kept: C2 S1000 changed 1,164/1,803 -> 474/728 us p50/p99 (a3cb9d; A/A head -28/-48, all six
  rounds -588 to -724); unchanged 1,141/1,818 -> 479/934 (A/A head -7/+78). C2 S4 unchanged within A/A
  (a7b219).
- 2a reverted (Detent:49de01cd): no row beyond its A/A (5bc997 C3 S4 +19/+67 us, faults unchanged; C3
  S1000 -184 us from one round of six; bb0691 C4, C1, C2 S4 flat).
- Step 4 (681910): C2 S4's slow mode is the clock: 35 of 37 slow reads ran after the calibration loop's
  92.8 us state (median 46 us). Unchanged reads reopen and re-verify old segments (~100 us): plan step 6.
- A5 mutant: test_reader_core takes test names (Detent:96001999, prints FAIL <test>); mutant rebuilt on
  the head as mutant/lmr-carry-others-2 (Detent:e3649f95); fdbea4 runs moved_together alone there.
- C3 attribution: page-out cell (Detent:9fee5fd8, msync MS_INVALIDATE, vnodes cached); smoke d1d32a,
  exclusive 966a98 (S4: C3p, C3, C1) and 4ec5e1 (S1000: C3p, C3, C1).
- Step 6 lifecycle table committed (Detent:aeaf2bd2) for the design check; no code until it passes.

## Next

1. Read fdbea4 (want: "FAIL moved_together"), 41b913, 91a0ad, d1d32a, 966a98, 4ec5e1 whole.
2. C3 split into vnode cost (C3 - C3p) and page-in cost (C3p - C1); record in the perf note; decide 2b
   (overlap `.image`/`.read` reads) only if C3p minus C1 is the larger share.
3. After the design check: step 6 code (lazy_page_access.cc/.hh, core.cc), its tests, before/after C2
   S4 and S1000 exclusive.
4. A4: C3's gap and cause for the owner, from 2's numbers.

Ranked plan (expected gains are estimates from the marks):
1. C2 S1000: refresh only entries whose slot sequence moved, merge instead of sort: walk 0.80 ms -> tens
   of us, C2 S1000 ~0.35 ms p50. core.cc, docs/mechanisms/reader-core.md (lifecycle table, design check).
2. C3: overlap the cold reads (advise change+selected together; .image+.lease+.read together; the
   segment page once the root names it): 0.5 to 0.9 ms. core.cc, generation.cc, prepared_reader.cc,
   lazy_page_access.cc, store_table.cc.
3. C3: `.read` folded into `.image` (format change: design review): 0.2 to 0.25 ms. With 2, C3 S4 ~1.2
   to 1.4 ms: C3's CPU alone is ~1.0 ms, the likely A4 gap.
4. C2 S4 p99: probe the slow mode's cause first (record index, collect, calibration loop); then cut
   100 to 150 us of the fixed per-publish path.
5. `detent get`: meets the bar in process resident; spawn to exit cannot (true 1.93 ms). If the bar
   includes spawn: no teardown after the print (~70 us), split exec with a minimal binary first.
   main.cc, src/CMakeLists.txt.

## Blocked on

- The owner (via the lead): does `detent get`'s 1 ms bar include spawn and exec? (plan step 5)
- The lead: design check of step 6's lifecycle table (reader-core.md, "Proposed: segments shared across
  a namespace's generations"). Its code needs the file set widened to src/detent_local/lazy_page_access.hh
  and docs/mechanisms/verified-page-bitmap.md. Recommendation: approve; it is the one lever found for
  C2 S4's p99 (about 100 us of 470 at full clock).
- The lead: CI on the pushed branch (not pushed this round: the round's code is a revert, a test runner
  and a probe; push after the design check's code round).

msg (lead, mid-session): file set widened to tests/detent_reader/test_reader_core.cc: done at
Detent:8fbe4de8 (`moved_together`, `refresh_pages`).

## Evidence

msg (lead, smoke 2's rpath failure): fixed at e119516b (RUSTFLAGS rpath); smoke 3 and the four
baselines resubmitted behind it.

| Criterion | Evidence |
|---|---|
| A1 | [artifact] docs/design/last-mile-reads.md |
| A2 | [artifact] `docs/perf/last-mile-reads.md`: "\| Path \| State \| Shape \| Publisher \| Case \| n \| p50 \| p99 \| p99.9 \| max \| A/A p50 / p99 \| Bar \| Job \|" (baselines ran at main with --ref PROBE by design: fe0fc1, 0a601b, 50b50f, 104a2d; profiles 28056a, 3c4120, 731a64) |
| A3 | <no evidence yet> |
| A4 | <no evidence yet> |
| A5 | suite: native 261208-131401-41b913, pins 261208-131402-91a0ad (at Detent:aeaf2bd2); fails without: 261208-113953-c37899 (selected_reads), 261208-113958-cabf87 (refresh_pages), 261208-131357-fdbea4 (moved_together alone, mutant Detent:e3649f95) |

Other jobs examined: 261208-101859-127c8e (light smoke of the profile instrument, exit 0; loaded host,
numbers not used); 261208-080523-734423 (marked C1 smoke). Cancelled as superseded: 261208-101739-aeda72,
261208-101753-60f460, 261208-101759-862100, 261208-101804-b884e5.

## Result

T1 (A1, A2): docs/design/last-mile-reads.md defines the workload and paths; docs/perf/last-mile-reads.md
holds the exclusive baseline (27 of 34 cells meet 1 ms), where the time goes in each of the 7 over-bar
cells, and the ranked plan. No product code changed. Open: A3 to A5, which need the file set above.

## Rulings I made

- 2a reverted on the decision rule (wins beyond the A/A spread, no row regressing): no row won.
- The reader test's runner takes test names so a fails-without reaches its target; the full run is
  unchanged (same order, atfork_refused first), and a failure prints `FAIL <test>: <what>`.
- C3p (page-out) is a measurement cell, not a redefinition of C3: A1's C3 stays the clone; C3p splits
  its cost.

- Lead ruling 3 sequences step 1's code right after its lifecycle table, so the design check of the
  table runs with the quest's review rather than as a stop.
- The carry rule: not `detent_refresh`; same `change` file (device and inode); the entry watches its
  own generation's slot; its sequence loaded before the new table equals `seen`. A failed attach at
  its generation's slot is carried without retrying until its slot moves or `detent_refresh`, as
  reader-core.md already states; before, every refresh retried it.
- Before/after jobs measure the quest head against its base in one exclusive job, four arms a round
  (base, head, head', base'), so each build has its own A/A beside the difference.
- Step 4's probe runs at the quest head: the slow mode is the same at main (the baseline), and the
  probe changes only the probe.

- Release workload: 100K int64 knobs in two shapes, S4 (4 x 25,000, the pinned 100K corpus's shape)
  and S1000 (1,000 x 100); 5M is after release (D193). Written by GenerationWriter, the agent's own
  paged publication.
- The agent serves no local read socket in the release (no listener in src/detent_agent); that path
  is recorded as absent, not measured.
- C3 (eviction) uses a fresh APFS clone per sample: `purge` needs root, and a clone's data is not in
  the page cache under its new vnodes.
- Probes live beside the perf note as docs/perf/last-mile-reads{.sh,.py,-probe.cc,-python.py,-rust.rs}
  (the quest allows probes that change no behaviour to land early); they are outside the named file
  set, which the lead may widen to them. Jobs run at main with the probes from this branch.
- Profile instrument: the marked build also marks `detent get`'s main.cc (main, config, args, open,
  lookup, print) in the job's checkout, restored after the build like first-read-probe.py's marks, and
  dumps marks with absolute times; a hook library (the probe built with LMR_HOOK, inserted with
  DYLD_INSERT_LIBRARIES) gives exec and exit times on the same clock. /usr/bin/true is a platform
  binary (dyld ignores the hook), so it stays an unhooked reference.
- design note: Python is 3.15.2 (what /usr/local/bin/python3 is and the binding was built for), not 3.14.
- Reused: first-read-probe.py's marks (the core's phase profile) and the first-read gate's toolchain
  and build settings. reader_bench and first_read_core do not cover p99.9, C2-C4, the bindings or
  `detent get`, so the probe is new.

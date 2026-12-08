# last-mile-reads: journal

State: waiting on jobs 261208-113520-4f2485 261208-114002-fd773e 261208-114003-5f87e2 261208-113223-a3cb9d 261208-113226-a7b219 261208-113528-5bc997 261208-113530-bb0691 261208-113634-681910
Quest: .campaign/detent/quests/last-mile-reads.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Session 4 (lead rulings 1-4: A2 is [artifact]; file set widened; steps 1, 2, 4 go ahead; step 3 a
proposal only; step 5 waits for the owner). Merged main at Detent:7d26757b (99 commits, none in src,
include, bindings or tests).

- Step 1 (Detent:d78b0180 table, Detent:bc88219c code): the walk carries entries whose slot did not
  move, keeps the installed order, inserts `want` in place (no sort). Before/after (base main, head
  bc88219c), exclusive: a3cb9d (C2 S1000), a7b219 (C2 S4), after smoke a64846.
- Experiment 2a (Detent:5ddb61d4): advise each cold range before faulting it (F_RDADVISE on
  `selected`, MADV_WILLNEED on `change`'s loaded words and on a first touch's page). Before/after
  (base bc88219c, head 5ddb61d4), exclusive: 5bc997 (C3 S4, S1000), bb0691 (C4, C1, C2 S4 regressions),
  after smoke 4f2485. Reader tests at 5ddb61d4: 7ea577 (light; covers step 1 too).
- Step 4 probe (Detent:4f45531a): C2 records tagged with the collect before them and a calibration
  loop; exclusive 681910 (C2 S4, LMR_CALIBRATE=1).
- Probe modes: `last-mile-reads.sh prepare-core` (C probe only) and `compare OUT BASE CELL...` (rounds
  of base, head, head', base': each build's A/A and head minus base, pooled and per round).

## Next

1. Read 681910, a3cb9d, a7b219, 5bc997, bb0691 whole; record before/after in docs/perf/last-mile-reads.md.
2. 2a keeps or reverts by its numbers (each span's share in a marked profile if attribution is unclear).
3. Experiment 2b: overlap `.image` and `.read` (advise both before reading either).
4. Tests at Detent:8fbe4de8: A5 fails-without c37899 (moved_together at mutant/lmr-carry-moved,
   Detent:3894d954) and cabf87 (refresh_pages at mutant/lmr-walk-all, Detent:599187d9); verify
   native fd773e, pins 5f87e2.
   Results: c37899 exit 8, test_reader_core failed at selected_reads (line 114: a moved `t` answered
   its old value); cabf87 exit 8, "FAIL refresh_pages: one publish reached 11 of 11 table pages, bound
   1". Targeted mutant for moved_together itself: 4dd39a at mutant/lmr-carry-others (Detent:063f7449,
   follows only the looked-up namespace's moved entry). Smoke a64846 (light, loaded host): C2 S1000
   p50 changed 1.88 -> 0.91 ms, unchanged 1.89 -> 0.86 ms; S4 unchanged within noise.
   4dd39a exit 8: the suite fails first at per_namespace (line 379, `t` stale after `v`'s first
   attach), before moved_together runs; the class is covered by both.
5. Step 3's proposal (`.read` folded into `.image`) written in the perf note for the design review.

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
| A5 | <no evidence yet> |

Other jobs examined: 261208-101859-127c8e (light smoke of the profile instrument, exit 0; loaded host,
numbers not used); 261208-080523-734423 (marked C1 smoke). Cancelled as superseded: 261208-101739-aeda72,
261208-101753-60f460, 261208-101759-862100, 261208-101804-b884e5.

## Result

T1 (A1, A2): docs/design/last-mile-reads.md defines the workload and paths; docs/perf/last-mile-reads.md
holds the exclusive baseline (27 of 34 cells meet 1 ms), where the time goes in each of the 7 over-bar
cells, and the ranked plan. No product code changed. Open: A3 to A5, which need the file set above.

## Rulings I made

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

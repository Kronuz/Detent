# last-mile-reads: journal

State: working
Quest: .campaign/detent/quests/last-mile-reads.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Session 4 (lead rulings 1-4: A2 is [artifact]; file set widened; steps 1, 2, 4 go ahead; step 3 a
proposal only; step 5 waits for the owner). Merged main (99 commits, none in src/include/bindings/tests).
Step 1: the refresh walk's lifecycle table is in docs/mechanisms/reader-core.md ("The walk across a
publish"); lead ruling 3 sequences the code right after it, so the design check runs with the review.

## Next

1. Step 1 code in core.cc: carry entries whose slot did not move, keep the installed order (no sort).
2. Exclusive before/after A/A on C2 S1000 (and S4) with the driver's base/head arms.
3. Test `moved_together` (needs tests/detent_reader/test_reader_core.cc: Blocked on), its
   `--fails-without` job at the mutant (carry ignoring the sequence).
4. Step 2 (overlap the cold reads) with its own exclusive A/A; then step 4's probe.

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

- The lead: the A5 and step 1 tests need `tests/detent_reader/test_reader_core.cc` in the file set
  (`moved_together`, a value test of the carried walk; A5's bound test). Recommendation: widen to it.
- The owner (via the lead): does `detent get`'s 1 ms bar include spawn and exec? (plan step 5)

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

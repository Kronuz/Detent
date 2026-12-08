# last-mile-reads: journal

State: blocked on lead: widen the file set for the plan (Blocked on); owner question on `detent get`'s bar
Quest: .campaign/detent/quests/last-mile-reads.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

T1 done: baseline (27 of 34 cells meet 1 ms, 7 over) and the profile of every over-bar cell, with the
ranked plan, in docs/perf/last-mile-reads.md ("Where the time goes", "Plan"). Session 3 read the four
profile jobs whole (all exit 0).

Where the time goes (marks, median of 12 run medians; shares of the marks' sum):
- C3 S4 (28056a, 2,028 us): six cold files read in series. page.verify 486 (24%, lazy_page_access.cc,
  64 KB page, 5 major faults), select_entry 349 (17%, generation.cc: `.image`), store_table 299 (15%,
  generation.cc read_table: `selected`), attach.metadata 243 (12%, prepared_reader.cc attach: `.read`),
  sequences 221 (11%, core.cc read_table: first loads of `change`), trust_walk 141 (7%). CPU ~1.0 ms,
  device wait ~1.6 ms (fe0fc1).
- C3 S1000 (28056a, 2,954 us): sequences 867 (29%, 8 KB `change`), store_table 576 (20%, 143 KB
  `selected`), get.to_attach 441 (15%, PagedTable::find reaching the namespace's table page), select_entry
  277 (9%), attach.metadata 225 (8%).
- C2 S1000 (3c4120, 1,139/1,125 us): refresh_locked's walk over all 1,000 attached entries (find on the
  new table, so all 36 pages hashed and checked; the attach check; std::sort) 815/801 us (71%);
  store_table 97 (9%); the new generation's three records 133 (12%); segment and page 81 (7%). The 60
  kept slow reads spend 0.84 to 1.6 ms in the walk, ~1.0 ms user CPU.
- C2 S4 unchanged p99: median read 546 us spread over store_table 84, segment open/map 143, page 69,
  select_entry 63, lease 63, metadata 47, get.refreshed 54. The tail is a uniform ~2.2x slow mode (32 of
  33 kept slow reads unchanged, CPU-bound, 0 major faults); cause unmeasured (clock after the probe's
  2 ms sleep, or the probe's collect before every 8th unchanged read).
- `detent get` (3c4120, hooked, strict): in process (main to print) 0.43 ms resident (core open 200 +
  get 156 us, config 52) and 2.34 ms evicted (C3's spans); exec with the hook 6.6 ms (inflated by the
  inserted image); teardown 99 + reap 150 us. Unhooked exclusive: true 1.93, --help 3.92, get 5.19 ms.
  Spawn-first exclusive (731a64): 6.54 ms p50, A/A -0.80 ms; lmr_probe loads Homebrew lz4/zstd.

## Next

1. The lead widens the file set (Blocked on) and relays the owner's answer on `detent get`.
2. Plan step 1 (C2 S1000): lifecycle table for the refresh walk in docs/mechanisms/reader-core.md,
   State "blocked on lead: design check of the lifecycle table", then the code.
3. Steps 2 to 5 as docs/perf/last-mile-reads.md "Plan" ranks them, each with an exclusive A/A before and
   after.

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

- The lead: widen the file set to what the plan needs: src/detent_reader/core.cc (refresh_locked,
  read_table, open_store), docs/mechanisms/reader-core.md, src/detent_local/store_table.cc
  (PagedTable::map/find), src/detent_local/generation.cc (read_table, select_entry),
  src/detent_local/prepared_reader.cc (attach), src/detent_local/lazy_page_access.cc; for step 3 (after
  a design review of the record format) src/detent_local/generation_file_access.hh and the publisher's
  record writer; for step 5 src/detent_agent/main.cc and src/CMakeLists.txt.
- The owner (via the lead): does `detent get`'s 1 ms bar include spawn and exec? Not decided here; the
  doc keeps spawn to exit and the in-process read apart.

## Evidence

msg (lead, smoke 2's rpath failure): fixed at e119516b (RUSTFLAGS rpath); smoke 3 and the four
baselines resubmitted behind it.

| Criterion | Evidence |
|---|---|
| A1 | [artifact] docs/design/last-mile-reads.md |
| A2 | [artifact] docs/perf/last-mile-reads.md: baseline jobs 261208-080528-fe0fc1, 261208-080531-0a601b, 261208-080535-50b50f, 261208-080539-104a2d (exclusive); profiles 261208-101905-28056a, 261208-101910-3c4120 (strict), 261208-101916-731a64 (exclusive) |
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

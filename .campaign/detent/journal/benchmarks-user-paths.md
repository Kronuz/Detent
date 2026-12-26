# benchmarks-user-paths: journal

State: ready for review
Quest: .campaign/detent/quests/benchmarks-user-paths.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Harness written, not yet run: benchmarks/user_paths/{run.py,build.sh,read_probe.cc,read_probe.py},
  bindings/rust/benches/user_paths.rs ([[bench]] harness=false), target detent_user_paths_read.
  Store per size: a founded authority (Quick-start path, sandboxed HOME/XDG_*) in
  ~/.scratch/detent/benchmarks-user-paths/stores/<N>, loaded through the HTTP API (64 added producer
  credentials, 128 ops/tx), the agent's generation published, both stopped. 5M uses
  tests/detent_system/presets/capacity-5000000.json (authority keys 500,000 by default).
  Cold has two states: fresh process with the store in the page cache, and fresh process on an APFS
  clone (`cp -cR`) nothing has read (docs/perf/last-mile-reads.md's C3 method, no root), with the
  child's major faults recorded to show it.

- Smoke at 100K under quiet light passed (prepare 16.7 s load + 2.6 s agent; set and read, 1 rep).
  Loaded-machine smoke numbers, not published: detent set ~213 ms, HTTP 1 producer ~11 tx/s.

## Next

1. Chain at code Detent:1ae5dae0 (prepare keeps a finished store). Earlier chains cancelled: one
   build slot was shared, and light prepares moved it under queued exclusive jobs (exit 125, lead
   msg). Now each prepare runs in its own checkout (--fresh) and each measurement in its own
   slot (--slot user-paths-<case>-<n>), building inside its job:
   prepare 100K 261226-115545-464a79, 500K 115555-2dd5a4, 5M 115605-369d9f;
   exclusive A2 set/read 100K 115549-e60edd / 115552-69d286, 500K 115558-ed6e85 / 115602-2ee554,
   5M 115607-5ff549 / 115611-c3954c. Only journal commits until they end.
2. Prepare jobs (light) per size; exclusive set and read jobs per size (`--after` the prepare).
3. Artifact benchmarks/user-paths-<date>.json, then the page.

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 [artifact] | benchmarks/user-paths-2026-12-26.json: the four SUMMARY objects verbatim, host, job ids, commit 1514a971 (set 100k e60edd, read 100k 69d286, set 500k ed6e85, read 500k 2ee554; prepares 464a79, 2dd5a4) |
| A2 | [artifact] `benchmarks/user-paths-2026-12-26.json`: "1514a97134c13b6a87975f30357fead7735a231e" (quiet exclusive, 5 repetitions, medians with ranges; jobs e60edd set 100k, 69d286 read 100k, ed6e85 set 500k, 2ee554 read 500k, ids in the file) |
| A3 [artifact] | site/src/content/docs/benchmarks.md "What Is Measured": cold = fresh process; cached vs uncached (APFS clone of the store, major faults 7-8 vs 0); no whole-cache purge, says so |
| A4 [artifact] | site/src/content/docs/benchmarks.md: set tables, read tables per size, warm table, footprint, reproduce; 5M rows stated as not measured |
| A5 | suite 261226-144540-22adaf, exit 0, docs rules included |

5M prepare 369d9f failed (detent-agent --daemonize did not return in 120 s); set/read skipped per lead ruling; the page says the rows are not yet measured.

## Result

Written: benchmarks/user-paths-2026-12-26.json, site/src/content/docs/benchmarks.md (rewritten; the old
hash, scale and whole-snapshot tables and the unverified footprint table are removed).

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

- Discarded the uncommitted foreground-start change to benchmarks/user_paths/run.py (the 5M attempt): the measured
  harness is commit 1514a971 and the page's Reproduce must match it. Saved as ~/.scratch/detent/bup-doc/foreground-5m.patch
  for agent-start-at-scale.
- Dropped the old footprint table (binary size, idle RSS): not remeasured at main, so not asserted.

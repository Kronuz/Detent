# benchmarks-user-paths: journal

State: waiting on jobs 261226-115545-464a79 261226-115549-e60edd 261226-115552-69d286 261226-115555-2dd5a4 261226-115558-ed6e85 261226-115602-2ee554 261226-115605-369d9f 261226-115607-5ff549 261226-115611-c3954c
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

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

# benchmarks-user-paths: journal

State: waiting on jobs 261226-091718-a7b33c 261226-091719-aa88f8 261226-091722-63b811 261226-091911-3514dd 261226-091917-451a9e 261226-091922-8c9694 261226-091927-d11eb0 261226-091935-028194 261226-091941-ad9073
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

1. Prepare jobs (light, setup only): 261226-091718-a7b33c (100K), 261226-091719-aa88f8 (500K),
   261226-091722-63b811 (5M), at Detent:20d10f4e. Exclusive (A2) at Detent:2ae17eb6 code: set/read 100K 261226-091911-3514dd / 091917-451a9e,
   500K 091922-8c9694 / 091927-d11eb0, 5M 091935-028194 / 091941-ad9073.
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

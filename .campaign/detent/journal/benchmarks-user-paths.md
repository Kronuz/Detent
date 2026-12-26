# benchmarks-user-paths: journal

State: waiting on jobs 261226-115414-0d32b1 261226-115415-0b3646 261226-115416-1379b6 261226-092027-7a7ee1 261226-092034-4c87be 261226-092039-b86768 261226-092041-ac0e40 261226-092046-76e0f5 261226-092050-f337fc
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

1. Chain at code Detent:2ae17eb6 (the first chain was cancelled when the branch moved):
   prepare (light, setup) 100K 261226-092007-5616ba, 500K 092027-7a7ee1, 5M 092041-ac0e40;
   exclusive A2 set/read 100K 092013-ab42fe / 092022-316c9b, 500K 092034-4c87be / 092039-b86768,
   5M 092046-76e0f5 / 092050-f337fc. Only journal commits until they end.
   100K set/read failed exit 125 without running (slot moved by an outside job); rerun as
   261226-115414-0d32b1 (prepare), 115415-0b3646 (set), 115416-1379b6 (read).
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

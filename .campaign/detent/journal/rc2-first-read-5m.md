# rc2-first-read-5m: journal

State: blocked on lead: the 5m-running cells need GenerationWriter limits for 5M records (src/detent_testing/generation_writer.cc, outside the file set)
Quest: .campaign/detent/quests/rc2-first-read-5m.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- f86e5a78/505f69cf: stale docs/perf md deleted, script docstring points at docs/results.
- 6d6ad7e6: first_read_export writes one generation and one table entry per namespace (D8);
  trusted_records.hh select/stage/derive/install take an optional entry name (default keeps the
  one-entry table); script gains `verify OUT` (40 keys on the 1-ns store, then a 1,000-ns export:
  the 40 keys plus one knob of each side1..side999). Probe job 261230-094131-3bdefb (no --for) compiles
  and runs it: Probe passed (done exit 0, 178 s): REPEAT verify records 5,099,900, namespaces 1000, values 1079 read by value (40 + 40 + 999).

## Next

1. Jobs submitted at 6d6ad7e6: A1 261230-095744-55266f (light); A2/A3 strict 5m-stopped 095827-eeb3ff,
   095832-e07bd5, 095838-61f62c, 095844-74c063, 095849-9aa68a and 5m-running 095856-223881, 095904-38da7c,
   095911-57e6a4, 095917-710c63, 095922-b343ac (prefix 261230-); A4 suite 261230-095928-13525b.
   When they end: `campaign brief`, then step 2. Do not change code (strict evidence).
2. Write the results into docs/results/first-read-repeat.md (5M section, every job id; slowest-sample phases for runs under 200/200).

## Blocked on

5m-running (A2/A3) jobs 261230-095856-223881, -095904-38da7c, -095911-57e6a4, -095917-710c63,
-095922-b343ac failed: `first_read_phases --publish-into` opens the 5M store through
`detent::testing::GenerationWriter`, whose recovery limits are the defaults
(`src/detent_testing/generation_writer.cc:120-122`: `options.limits = {8192*segment, 1000000, 8192}`
sets no `recovery_limits.records/bytes/pages`; `ViewLimits` defaults are records 500,000, bytes 256 MiB,
include/detent_local/view.hh:24-25). `paged_limits` copies them to `paged::Limits`, and
`validate(const PageHeader&)` (`src/detent_local/paged_layout.cc:33-37`) requires
`h.keys <= records + namespaces`: 5,000,000 keys > 500,000 + 4,096, so the open throws
"invalid paged local image". Not the D8 export (the reader core, `ViewLimits::prepared()`, reads it:
5m-stopped passed) and not the ordinal or one-`primary` assumption. Read from code; no probe run.
Options: 1 (recommended) add the generation_writer.cc/.hh files to this quest and an optional limits
argument (`GenerationWriter(store, layout, ViewLimits)`, default unchanged) that publish-into sets to
the export's sizes (records 5.1M, bytes/pages as first_read_export's `view`); 2 a publisher inside
first_read_phases.cc over `DiskStore` with its own limits (copies the writer's delta path, larger); 3
measure 5m-stopped only and drop the running cell.
Also in my set, not yet fixed so as not to void passing jobs: the script's finally-block `os.wait4` after
Popen's poll raises ECHILD and hides the real message; fix with `agent.kill(); agent.wait()` plus
`resource.getrusage(RUSAGE_CHILDREN)` deltas, in the same round as the writer change.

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

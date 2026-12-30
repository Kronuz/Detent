# rc2-first-read-repeat: journal

State: waiting on jobs 261229-200241-0d8694 to 261229-200432-f8da80 (22, in Evidence)
Quest: .campaign/detent/quests/rc2-first-read-repeat.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Driver `docs/perf/first-read-repeat.py` (prepare 10k|5m, measure CELL, selftest, report) at
  b4e5b051. Branch code equals main 67c9f765 (only `.campaign/` differs). Smoke job
  261229-192211-263ab2 (light, prepare 10k+5m, one run stopped:1, probes the test writer on the
  5M store).
- Round at 6ce44687: selftest passed (261229-200241-0d8694); 20 10K cell jobs and the A4 profile
  queued with `--inputs` (src, include, first_read_phases.cc, the driver), so a later change to
  the exporter does not void them. 10K build and stores verified in 261229-200247-b7a531's log.
- 5M store: the r12 store directory is gone; its records survive as the pinned corpus
  `.scratch/dense/corpus-5m.bin` (SHA-256 bb87ae5d...c835, dense-pages-model's extract of
  `5000000-restore-r12/agent-0/generations`). prepare converts it to the varint body
  (`one-knob-type-corpus.py`) and exports it with main's `first_read_export` (1 namespace).

## Next

1. When the 10K round ends (strict jobs wait on the CPU speed limit, 58% at 20:15): read each
   log's `REPEAT cell` lines (`first-read-repeat.py report LOG...`), fill the note's Results with
   every job id, and paste `campaign brief`'s table here.
2. Cells whose runs miss 200/200: their `slowest` phases plus the A4 profile job; more profile
   jobs only if a miss needs finer phases.
3. A6: propose the PLAN.md row (the measured limit as RC-2's first-read statement) to the lead;
   PLAN.md is not in this quest's set.
4. A2 after the lead rules on Blocked on: 5m-stopped and 5m-running, two jobs each, `--for A2,A3`.

## Blocked on

A2 (the 5M cell) only, on the lead: a file outside my set. Main has no writer of a 5M store that
the reader core reads. `first_read_export` writes the pre-D8 one-entry table (one entry named
`namespace`, `disk_store_entry`, through `tests/detent_local/trusted_records.hh` `select`), so
`detent_get` on `primary:*` answers `unavailable` (jobs 261229-193500-f37cf1, 261229-195627-7e0531:
"first value differs: unavailable"). The test writer opens that store, but its limits (64 MiB
heap ledger, default view records) cannot publish 5M records itself.

1. Recommended: add `tests/detent_system/first_read_export.cc` and
   `tests/detent_local/trusted_records.hh` to this quest's set. The export writes one table
   entry per namespace, named after it, as the agent writes them (D8); `select` takes the entry
   name and keeps `disk_store_entry` as its default for the store-level tests. Small, and it
   also gives reader-get-identity's A4 a 5M store the core reads.
2. Add `src/detent_testing/generation_writer.cc`: writer limits sized from the store, publishing
   the corpus through `Snapshot`. Larger and slower (5M knobs through one snapshot).
3. Move A2 to a follow-up quest.

The 10K cells (A1, A3, A4, A5) do not wait on this: their jobs build neither file.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | [artifact] `docs/perf/first-read-repeat.md` (results pending); five jobs per cell, two runs each (pending): stopped:1 261229-200247-b7a531 261229-200253-f675e0 261229-200258-0f86d1 261229-200304-6b8bbc 261229-200310-5f16d0; running:1 261229-200315-97c3d6 261229-200320-6a02cb 261229-200325-45c986 261229-200330-5f2fd2 261229-200335-bdf343; stopped:1000 261229-200340-76387f 261229-200345-2f4a12 261229-200350-48dae7 261229-200355-c8de18 261229-200400-a3b1c8; running:1000 261229-200405-059420 261229-200410-37d047 261229-200416-0a1d64 261229-200422-389938 261229-200427-e1db53 |
| A2 | blocked (see Blocked on) |
| A3 | every A1 job is an A/A pair of runs (pending) |
| A4 | 261229-200432-f8da80 gate profile, both states, 1 and 1,000 namespaces (pending); each run's `slowest` samples with phases |
| A5 | 261229-200241-0d8694 selftest (pending) |
| A6 | [decision] pending the numbers |

Other jobs: 261229-192211-263ab2 and 261229-195611-d15051 (smokes, cancelled before they ran); 261229-193445-736b96 (selftest, passed at ccad24ec); 261229-193500-f37cf1 (5m-stopped at ccad24ec, superseded by the publisher change: its build showed the test writer opens the 5M store and refused only the `n0` delta target); the 22 round-1 jobs at ccad24ec and the 25 of the 5717162e round cancelled before they ran, superseded by the exporter decoupling; 261229-195627-7e0531 (5m-stopped at 5717162e, failed: unavailable); 261229-195629-ed5fab (cancelled while running, same store).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- R1 The 5M `5000000-restore-r12` store is the pinned r12 corpus (`.scratch/dense/corpus-5m.bin`,
  SHA-256 bb87ae5d...c835) converted to main's varint body and exported by main's
  `first_read_export` as one namespace: the r12 store directory is gone and main reads only the
  current format. 40 integer keys without overrides, sampled with seed 0x524541444552.
- R2 A1 is an [artifact] criterion, so the 10K cell jobs are tagged A3; the A1 row cites them.
- R3 Each job is one cell, two runs back to back (an A/A pair, A3); five jobs per 10K cell, two per
  5M cell. Strict jobs are capped at 10 minutes by the tool (D135's 30 is the outer bound).
- R4 A run below 200/200 still passes its job: the job fails only on a failed read or publisher.
- R5 `first_read_phases --publish-into DIR NAMESPACE`: the gate's publisher over the 5M store's
  `primary` namespace; `--publish DIR N` is unchanged, both one function.

# rc2-first-read-repeat: journal

State: ready for review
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
- 5M store: the r12 store directory is gone; its records survive as the pinned corpus
  `.scratch/dense/corpus-5m.bin` (SHA-256 bb87ae5d...c835, dense-pages-model's extract of
  `5000000-restore-r12/agent-0/generations`). prepare converts it to the varint body
  (`one-knob-type-corpus.py`) and exports it with main's `first_read_export` (1 namespace).

## Next

1. Read the smoke; then round 1: State ready for review, submit selftest (A5), 5 strict jobs per
   10K cell (A1, A3), 5m-stopped (A2, A3); State waiting on jobs.
2. 5m-running: needs a publisher over the 5M store (see Blocked on if the probe refuses).
3. Misses: `first-read-gate.sh profile` strict jobs for the cells that miss (A4).
4. Write `docs/perf/first-read-repeat.md` from the logs (`first-read-repeat.py report`).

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
| A1 | [artifact] `docs/perf/first-read-repeat.md` (results pending); five jobs per cell, two runs each: stopped:1 261229-195637-157442 261229-195639-648379 261229-195641-5256b5 261229-195644-0e675d 261229-195646-30bd8d; running:1 261229-195648-ba8eb7 261229-195650-d8ed97 261229-195653-b44661 261229-195655-e97765 261229-195658-cac4d6; stopped:1000 261229-195700-d3e87a 261229-195702-0bb1f2 261229-195704-32dd7a 261229-195707-a2ae9f 261229-195709-cf1a2f; running:1000 261229-195711-ecef8b 261229-195714-edd75b 261229-195716-174cb9 261229-195718-4bc72a 261229-195720-862628 (pending) |
| A2 | 5m-stopped 261229-195627-7e0531 261229-195629-ed5fab; 5m-running 261229-195632-a591d8 261229-195634-7ce2b3 (pending) |
| A3 | every A1 and A2 job is an A/A pair of runs (pending) |
| A4 | 261229-195722-944d4b gate profile, both states, 1 and 1,000 namespaces (pending); each run's `slowest` samples with phases |
| A5 | 261229-195624-c6b538 selftest (pending) |
| A6 | [decision] pending the numbers |

Other jobs: 261229-192211-263ab2 and 261229-195611-d15051 (smokes, cancelled before they ran); 261229-193445-736b96 (selftest, passed at ccad24ec); 261229-193500-f37cf1 (5m-stopped at ccad24ec, superseded by the publisher change: its build showed the test writer opens the 5M store and refused only the `n0` delta target); the 22 round-1 jobs at ccad24ec cancelled before they ran.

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

# rc2-first-read-repeat: journal

State: waiting on jobs 261229-193500-f37cf1 261229-193504-3dec3a 261229-193507-6dd180 and the 20 10K cell jobs in Evidence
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

Nothing yet.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | [artifact] `docs/perf/first-read-repeat.md`; 10K cell jobs, five per cell, two runs each, in order stopped:1, running:1, stopped:1000, running:1000: 261229-193524-fb52ba 261229-193528-6fe26e 261229-193533-e6c809 261229-193537-665dcc 261229-193541-f6c21f 261229-193545-ff8aa1 261229-193549-83915e 261229-193553-9df6e7 261229-193558-8162da 261229-193602-96c3df 261229-193605-f80cab 261229-193610-45b41f 261229-193614-2d4e3e 261229-193619-772df8 261229-193623-67dbf4 261229-193628-8e6ab8 261229-193632-312fab 261229-193635-df2905 261229-193640-f316b3 261229-193644-465b90 (pending) |
| A2 | 5m-stopped: 261229-193500-f37cf1 261229-193504-3dec3a (pending); 5m-running: see Blocked on |
| A3 | every cell job above is an A/A pair (pending) |
| A4 | 261229-193507-6dd180 gate profile, stopped and running, 1 and 1,000 namespaces (pending); each run's `slowest` field |
| A5 | 261229-193445-736b96 selftest, passed |
| A6 | [decision] pending the numbers |

Other jobs: 261229-192211-263ab2 (smoke, cancelled by the tool before it ran).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

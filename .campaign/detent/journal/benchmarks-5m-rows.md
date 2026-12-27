# benchmarks-5m-rows: journal

State: waiting on jobs 261226-190023-94e198 261226-190025-a1ec3c
Quest: .campaign/detent/quests/benchmarks-5m-rows.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- No harness change needed: run.py takes the knob count (capacity profile above 500,000). Round 1: prepare the 5M store (light job 261226-182917-2c905b, ROOT /Users/kronuz/.scratch/detent/benchmarks-5m-rows/stores), then exclusive set and read jobs (A1), then artifact + page.

- Submitted: prepare 261226-182917-2c905b (light, 30 min); exclusive set 261226-182950-b820af and read 261226-182952-b04ef4 (--after prepare, --slot, 10 min each: the tool caps exclusive at 10 min and a --long job proves no criterion, so the quest's 30-minute figure is not reachable; 100k/500k cases ran 88-115 s).
- Prepare 2c905b done (load 357.3 s, agent 14.4 s, store 135,030,981 B). Set b820af failed: `detent-authority --daemonize` bounds startup at 30 s and the 5M clone needs ~50 s. Fix (harness only): the authority and agent run in the foreground (patch saved earlier by the user-paths contributor, without its delivery-heap hunk). Read b04ef4 still running at the old code: its numbers are valid for reads (reads never start the authority); rerun at head if brief does not count it.
- Smoke of the harness change at 20,000 knobs (light), then set at 5M exclusive.
- Smoke 9db06f passed (20,000 knobs: set p50 168.5 ms, as before). Read b04ef4 finished but quiet invalidated it (CPU speed limit 76% at 18:44:56, exit 124): rerun. Set/read 5M resubmitted at the foreground harness commit.
- Jobs: set 261226-184833-b573ff, read 261226-184836-0a63f5 (exclusive, 10 min, 1 retry; A1).
- Jobs b573ff/0a63f5 passed but were submitted without --inputs, so their identity is the whole tree and the page/artifact commit made them "other code". Resubmitted with --inputs: set 261226-190023-94e198, read 261226-190025-a1ec3c (A1). First-run numbers are already in the page and artifact; after these finish, replace them with these jobs' numbers, then `campaign verify` for A4.

## Next

1. Submit set/read 5M exclusive jobs --after the prepare; wait; if a case exceeds 30 min, split it or state the limit (quest Decisions).
2. Artifact benchmarks/user-paths-2026-12-26.json gets the 5M rows (or a new dated file), then the page.

## Blocked on

<What, and who decides. "Nothing" when nothing.>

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

# completion-darwin-aio-wake--spin: journal

State: waiting on jobs 261206-224332-470f32 261206-224338-4276cb
Quest: .campaign/detent/quests/completion-darwin-aio-wake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Spin arms on the task branch (completion repo): `CompletionSpin{loop, worker}` on BsdCompletionQueue
(owner spins on ready_ once per primitive before the descriptor wait; worker spins on try_acquire
before the semaphore wait), off by default. Probe gains SPIN_US (arms worker-aa, loop-B, worker-B,
both-B, all stamped like `worker`) and per-run CPU (getrusage: us per timed write, vcsw per
write, CPU us per idle second). Pool: ~/.scratch/detent/completion-darwin-aio-wake--spin/pool.py.

## Next

1. Smoke passed locally (2x40, every arm; spins hit only where on). Strict rows 1 (gap 500) and 2 (gap 0) submitted.
2. Second row at a short gap only if worker spin needs the back-to-back case shown.
3. One exclusive run of the recommended arm; Result table; FINDINGS s10 note only if recommended.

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

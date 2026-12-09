# journal-append-one-barrier: journal

State: working
Quest: .campaign/detent/quests/journal-append-one-barrier.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

A1 design note ready: journal `docs/mechanisms/append.md` (barriers before and after, the
whole-batch recovery rule with its damage check, record-order rows O1, O3, O4). The lead decides
whether it needs a design review; building meanwhile.

## Next

1. Code: `AppendMutation` writes then one `SyncData`; `recover` scans whole batches from the
   generation's start, truncates the tail, ends with `SyncData`; `append_footprint` drops the
   pending manifest.
2. Tests: `owned_append` sweep (A2), `owned_barrier` (A3), mutants `append-accepts-torn`,
   `recover-skips-barrier`; docs record-order, recovery-sync, sync-mode, ARCHITECTURE.
3. A4: `journal_bench plain|full` before (c0e0e75) and after, exclusive.
4. A5: suite, TSan, CI.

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

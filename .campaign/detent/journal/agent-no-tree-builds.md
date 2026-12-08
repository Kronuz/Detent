# agent-no-tree-builds: journal

State: waiting on jobs 261208-074453-a81dab 261208-074457-077091 261208-074501-69b46e 261208-074505-ffc2ca
Quest: .campaign/detent/quests/agent-no-tree-builds.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

T1 (design): the inventory in docs/design/agent-no-tree-builds.md, drafted with B1-B7, D1-D7, Q1-Q2
and the 100K relay smoke's numbers (ae7065). Probe harness in .scratch/agent-no-tree-builds/
(probe.py, row.sh, attrib.py; never edit them while their jobs are queued: the jobs pin their bytes).

## Next

1. Fold P1 (077091), P2 (69b46e), P3 (ffc2ca) and smoke a81dab into the doc's PENDING cells: B1's
   packer share and per-update cost at 1M, B2's direct-arm boot build, B3's pages-delta receive
   (P3 bulk), B4 compaction, B7 restart; then the summary; drop PENDING; commit.
2. State "ready for review" (lens design); hand back with Q1, Q2 for the lead.

## Messages

- Lead (Q1, Q2 rulings): recorded as PLAN.md D194 (B1 stays) and D195 (direct arm stays, B2
  listed); cited in the doc's D3, D4, inventory verdicts and "Questions ruled". A2's avoidable set
  is what the inventory shows after the 1M probes; none so far, so A2 reads the listed builds.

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

- Release workload, until last-mile-reads' A1 lands: the capacity fixture `1000000-main` (1M keys,
  4 namespaces), authority -> mirror relay (pages) -> one agent, steady 1- and 10-key
  transactions; the relay-less arm (agent on the authority, records) priced beside it.
- The probe harness lives in the worktree's .scratch (outside the quest's file set, a doc only);
  jobs name it by absolute path, so their identity holds its bytes.

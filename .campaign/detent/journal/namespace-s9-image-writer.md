# namespace-s9-image-writer: journal

State: working
Quest: .campaign/detent/quests/namespace-s9-image-writer.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2026-12-29 Writer `write_seeded_image` (W6 body -> FrameInput -> PagedSnapshotPlanBuilder, no base -> one FreshEmpty DiskStore cycle -> owner.lock and leases unlinked -> chown) and test `test_local_seeded_image` (two writer runs, the second in a child process, vs an agent build one namespace per cycle; A4 contents; reader core) written. Iteration job 261229-192225-78fc57 builds it and writes the digest file to `.scratch/s9-image/`.

## Next

1. Read the iteration job; fix; commit `tests/detent_local/seeded_image.sha256` from its output.
2. Mutant refs `refs/mutants/namespace-s9-image-writer/{ordinal-1,random-generation-id,stray-lease}`.
3. Round: suite (A2, A4, A6), 5M light job (A2), fails-without x3 (A5), push for CI (A3, A6).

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
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

1. Input is a W6 session body (the bytes a response carries, what `--frames FILE` will hold); only FullCopy frames with after 0, others refused.
2. One publication cycle for every namespace (one response, as the coordinator), so `selected` is at sequence 1.
3. The writer runs the real FreshEmpty DiskStore and then unlinks `owner.lock` and each `.lease`, rather than writing files itself: the bytes are the agent's by construction and no layout code is duplicated.
4. File mode default 0644 (the agent's `--system` default); directory 0700 plus the read/search bits the file mode grants.
5. T6 excludes `selected` and `change` besides `.lease` and `owner.lock`: their sequence and words count cycles (the agent test publishes one namespace per cycle).
6. The test's second writer run is a child process, so a per-process salt cannot pass as identity.

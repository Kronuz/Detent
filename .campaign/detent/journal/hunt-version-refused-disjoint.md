# hunt-version-refused-disjoint: journal

State: waiting on jobs 261231-085318-267d02 261231-085321-ae710d 261231-085324-163de6
Quest: .campaign/detent/quests/hunt-version-refused-disjoint.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Finding: the dialer already counts (links.h offer catches HelloRefused; N3 predates the disjoint reply). Added test `consensus_transport_hello_version (disjoint() case)` (exact 1/1, no link) and the hello.md table. Mutant: branch mutant-dialer 3ef77d015c16 drops the dialer count.

## Next

1. <step>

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
| A1 | 261231-085318-267d02 |
| A2 | 261231-085321-ae710d (fails-without at mutant 3ef77d015c16, branch mutant-dialer) |
| A3 | consensus docs/mechanisms/hello.md, per-end table (22da146) [artifact] |
| A4 | suite 261231-085324-163de6; CI on pushed 396cdd2 |

## Result

Test only plus doc: the dialer already counted (N3 was stale). Pending jobs above; A4 needs suite and CI green.

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

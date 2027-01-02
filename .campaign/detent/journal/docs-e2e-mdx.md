# docs-e2e-mdx: journal

State: waiting on jobs 270102-070844-07d038 270102-070849-d1655b 270102-070854-61b321
Quest: .campaign/detent/quests/docs-e2e-mdx.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Code at 2d2b6f55 (+ default fresh build, so the quest check `python3 tests/docs/run_e2e.py` runs): run_e2e.py accepts `{/* e2e:begin .. e2e:end */}` (MDX has no HTML comments), runs the unlisted `index` page before `next` (SPLASH), reports the page's real file name; index.mdx asserts its quick start. Mutant A2: branch mutant/docs-e2e-mdx-a2 (658b61c3) publishes 2 where the page asserts 1.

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
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

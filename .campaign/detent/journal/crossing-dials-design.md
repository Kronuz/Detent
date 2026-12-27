# crossing-dials-design: journal

State: working
Quest: .campaign/detent/quests/crossing-dials-design.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2026-12-27: read the review (F1, F2, probes), hunt-rotate-stream-both's journal, links.h (offer :217-264, adopt :342-421, wins :541-547, D3 :593-607), crossed_rotation, host-connection.md. Executable model of two crossing dials, rules main/landed/A/B/C/E/E2: consensus worktree .scratch/crossing-dials-design/model.py; job 261227-120043-e66ca6: E and E2 0 violations in every pass, A/C 65 of 41163 rotation orders (a wait that times out), B 1500, landed 4776, main 6173. New site found: row 13 (L's replacement dial crosses H's dial L already accepted). Probe of F1, F2 and row 13 at consensus:ce49055: job 261227-120215-3074f0 (.scratch/crossing-dials-design/probe.sh).

## Next

1. Write docs/design/crossing-dials.md (recommend E2: the higher node answers a crossing dial after its own dial's answer; no wire change), read probe job 261227-120215-3074f0, commit, State ready for review.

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

# http-early-reply-drain: journal

State: waiting on jobs 261223-080404-846656 261223-080406-ec7f3d 261223-080408-902177
Quest: .campaign/detent/quests/http-early-reply-drain.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Round 1 code at http:9ba985a (http:731977a the linger, http:9ba985a the cap check). Local
  iteration on macOS: limits_test [L] all ok plain and TLS; suite 17/17. Mutants run locally
  (not evidence): no linger kills every [L] check (0 of 20 413s read, plain and TLS); cap x64
  in linger_bytes kills the cap check (256 MiB accepted); deadline removed kills the inactivity
  and request_timeout checks (held 3 s).
- Jobs submitted at http:9ba985a: 846656 (A1,A2 limits_test), ec7f3d (A1 fails-without, linger
  removed, own slot), 902177 (A3 suite).

## Next

1. When the jobs end: paste `campaign brief`'s Evidence table, write the Result.
2. Push the branch (done after this commit) and let CI run (A4, TSan included).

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

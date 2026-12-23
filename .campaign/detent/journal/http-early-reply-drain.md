# http-early-reply-drain: journal

State: ready for review
Quest: .campaign/detent/quests/http-early-reply-drain.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Round 1 (implementation): lingering close in http_asio/connection.h + connection_io.h
  (`linger`, `send_close_notify`, `linger_bytes`); tests in test/limits_test.cc section [L]
  (plain and TLS). Building in http worktree .scratch/build (RelWithDebInfo, Ninja).

## Next

1. Build, run limits_test [L] plain+TLS, then the suite locally under quiet light.
2. Docs: docs/TRANSPORT.md (rejections), docs/mechanisms/coroutine-handlers.md (lifecycle table),
   ARCHITECTURE.md, CHANGELOG.md.
3. Commit, State ready for review, submit A1 (limits test + fails-without at the linger removed),
   A2 (limits test), A3 (campaign verify); State waiting on jobs.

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

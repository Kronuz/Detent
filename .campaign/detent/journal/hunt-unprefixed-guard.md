# hunt-unprefixed-guard: journal

State: waiting on jobs 261222-144752-4a8ef4 261222-144757-bccb1c
Quest: .campaign/detent/quests/hunt-unprefixed-guard.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Widened tests/docs/check_unprefixed.py: piece/built path rules, `version` key near a session-body key (window 160), FIXTURES (the 12 probe spellings) embedded and self-tested on every run (so test_unprefixed_api needs no CMake change).
- Tree: 4 legit refusal-test lines exempted by exact text (EXEMPT): test_service.cc `{"/v1","/v2"}`, test_relay_service.py `("/v1","/v2")`, and `removed = ",\"version\":2"` in test_frames_service.cc and test_session_request.cc. They assert the removed prefix/field is refused. No real unprefixed spelling on main; no product code touched.

## Next

1. Wait on the A1/A2 jobs.

## Blocked on

Nothing. (Lead may prefer rewriting the 4 exempt test lines, outside my file set.)

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | job 261222-144752-4a8ef4 (12 of 12 fixtures refused, tree 0 matches); miss at main shown by probe job 261216-142845-0896fb (10 of 12 missed) |
| A2 | verify 261222-144757-bccb1c |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

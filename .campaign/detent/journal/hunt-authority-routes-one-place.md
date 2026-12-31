# hunt-authority-routes-one-place: journal

State: waiting on jobs 261231-113317-0362b8 261231-113320-a08363 261231-113323-accdeb
Quest: .campaign/detent/quests/hunt-authority-routes-one-place.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 297e27db test (A1, passes at its parent code); e498ddec route table in service.cc (Route enum, find_route, publishes); prepare's dead 404 branch gone. Local build running in .scratch/build.

## Next

1. Local test green, then State evidence round, submit A1 at head and at 297e27db (test on old code), A3 via campaign verify.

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
| A1 | 261231-113317-0362b8 (head), 261231-113320-a08363 (the same test on the old routes, c4ab52eb) |
| A2 | `src/detent_authority/service.cc`: "constexpr std::pair<std::string_view, Route> routes[]" |
| A3 | 261231-113323-accdeb |

Examined: 261231-105728-670d22 (round 1 suite) failed test_unprefixed_api (a versioned path string in the new test, removed) and test_set (HTTP deadline; passed in round 2's suite).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

| A2 | `src/detent_authority/service.cc`: "constexpr std::pair<std::string_view, Route> routes[]" |

Note: first suite job failed test_unprefixed_api (my test held a versioned path string; removed) and test_set (HTTP deadline, a load flake; the rerun decides). Old-route A1 base is c4ab52eb (297e27db plus the test fix).

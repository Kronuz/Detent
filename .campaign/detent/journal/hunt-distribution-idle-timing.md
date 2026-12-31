# hunt-distribution-idle-timing: journal

State: working
Quest: .campaign/detent/quests/hunt-distribution-idle-timing.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- <The current step, precisely enough for a fresh contributor to continue it.>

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

## State (contributor)
Blocked on lead: the subject test no longer exists on main.

## Blocked on
tests/detent_authority/test_distribution_ownership.cc (and the ctest names test_authority_distribution_idle_*, _ownership, _poll_publisher, _held_header, _large_scope) was deleted by Detent:2eae2626 "Remove the one-shot route, v1 sessions and the authority's v1 export", which is in main after the CI run's b41e9550 (`git log b41e9550..main -- <file>` shows only that deletion; `git grep delivery_captures|distribution_idle -- tests src` finds nothing). No idle check at lines 322-337 exists to fix, so A1/A2 have no target.
Recommendation: close the quest as obsolete (done by removal). If the lead wants the same "idle agent ships nothing" property covered by the successor (tests/detent_authority/test_distribution_service.cc), that is a new quest with its own criteria.

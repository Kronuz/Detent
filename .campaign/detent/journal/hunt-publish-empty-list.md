# hunt-publish-empty-list: journal

State: waiting on jobs 261222-125216-363824 261222-125302-febe95 261222-125220-234a0b (suite)
Quest: .campaign/detent/quests/hunt-publish-empty-list.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Code at consensus:7c51134: check_names (admission_join.h) runs first in publish; tests in founding_test.cc publish_refuses; mutant publish-unchecked (e05555f) in admission_mutants.py; CHANGELOG Fixed entry.

## Next

1. Suite 261222-125220-234a0b and plain test 261222-125302-febe95 still running at 7c51134 (suite budget 90 min): next agent runs `campaign wait --quest hunt-publish-empty-list`, pastes brief table, then done.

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
| A1 | fails-without 261222-125216-363824 (mutant e05555f: exit 139, SIGSEGV on the empty list); plain pass 261222-125302-febe95 (queued) |
| A2 | sweep table below; founding_test publish_refuses |
| A3 | pending suite job |
| A4 | CI at landing |
| A5 | CHANGELOG.md, 2026-12-22 Fixed entry |

Sweep (publish/stage path, caller input -> error type, all std::system_error after the fix):
| Input | Before | After |
|---|---|---|
| empty list | SIGSEGV (files.front()) | EINVAL, nothing written |
| name empty / . / .. / slash / leading NUL | std::invalid_argument from IO, earlier files staged | EINVAL, nothing written |
| null name | crash | EINVAL |
| name repeated | second rename ENOENT after first renamed (partial) | EINVAL, nothing written |
| secret file on a world-readable IO | EACCES named | unchanged |
| IO failures (create, write, sync, rename) | system_error named | unchanged |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

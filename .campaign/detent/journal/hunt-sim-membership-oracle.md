# hunt-sim-membership-oracle: journal

State: waiting on jobs 261229-190506-37749c 261229-190512-5833f5 261229-190518-c06349 (baseline 261229-190449-1884ac)
Quest: .campaign/detent/quests/hunt-sim-membership-oracle.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- consensus:83da21e (test/simulation_test.cc): check_committed_memberships also compares a node at its base with the group's configuration (newest memberships_ entry at or below the base, else founding). Mutant refs/mutants/hunt-sim-membership-oracle/install-keeps-base = consensus:478313f (core_log.h, head + the fault).

## Next

1. Jobs queued behind 45 (A1/A3 261229-190506-37749c, A2 fails-without 261229-190512-5833f5, suite 261229-190518-c06349; baseline 261229-190449-1884ac passed: 2000x10000 sim, run 76 s). Read each log whole when ended; A3 needs head run time <= 1.2x 76 s and seed counts; paste `campaign brief` table; write Result.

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

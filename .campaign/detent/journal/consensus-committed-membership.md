# consensus-committed-membership: journal

State: ready for review
Quest: .campaign/detent/quests/consensus-committed-membership.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 at consensus:fd1fd92: `Worker::committed_membership()` and
`GroupState::committed_membership` (driver.h) answer `Core::committed_membership()` (the
membership at the durable commit index, already kept by the Core) beside the latest. Tests:
driver_test `committed_membership` (joiner fed by hand: append, commit, two truncations, recover),
`committed_membership_lone` (held IO: lazy NoOp, then the change), worker_test
`--committed-membership` (install with m2 in the descriptor, m3 past it, reopen). simulation_test
`check_committed_memberships` (every step on membership seeds). Mutants
`committed-membership-latest` (worker.h), `core-committed-membership-latest` (core.h; the
simulation is not built with CONSENSUS_DRIVER_MUTANT, so its job copies the mutant core.h into
the job's checkout). Docs: DRIVER.md "Membership in GroupState", CHANGELOG 2026-12-07 Added.
Probe 261207-114105-dd1956 builds and runs them (no --for).

## Next

1. Read probe 261207-114105-dd1956; fix; then the round: A1 plain + fails-without jobs, A2
   simulation + core mutant, A3 grep, A4 suite; push for CI (TSan).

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

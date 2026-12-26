# consensus-lazy-learner-rest: journal

State: working
Quest: .campaign/detent/quests/consensus-lazy-learner-rest.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Cause (core.h `leader_at_rest`): `log_term(last_index()) != hard_.term` refuses rest to a lazy leader, which holds no entry of its term by design. Fix: accept it when `noop_deferred_` (commit == last is already required).
- Class (a lazy leader at rest is a new reachable state): every event that grows a resting leader's log must wake it, since `drive` returns at rest. Sites: Propose, ChangeMembership, Repair (wakes() in step), staged proposals (only via Propose), AppendNoOp (did not wake: `handle(AppendNoOp)` now wakes after placing). Tests per site: learner_behind (Propose), new_learner (ChangeMembership), noop_at_rest (AppendNoOp).
- Tests in test/lazy_noop_test.cc: Cluster (deadline-driven clock: wakes = ticks at next_deadline), learner_rest (A1), learner_behind + new_learner + noop_at_rest (A2), idle_wakes probe (A3).
- Commit plan: C1 tests only (before; A1 fails-without), C2 leader_at_rest (noop_at_rest fails-without here), C3 AppendNoOp wake + docs + CHANGELOG.

## Next

1. Compile probe 261226-151542-23333e (unversioned, test-only tree); then C1/C2/C3.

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

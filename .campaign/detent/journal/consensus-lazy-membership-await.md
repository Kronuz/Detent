# consensus-lazy-membership-await: journal

State: working
Quest: .campaign/detent/quests/consensus-lazy-membership-await.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 code written (uncommitted at this entry): Driver::admit submits AppendNoOp{0} ahead of a
ChangeMembership on a lazy leader (once per waiter and term, Waiter::noop); the change then waits
on the busy Core until the NoOp and its commit are durable. Worker::noop_deferred() accessor.
Tests: driver_test rows (membership block, A1), lazy_change_lost (A2). Mutant
change-skips-lazy-noop. Docs: lazy-noop.md rows and paragraph, CHANGELOG 2026-12-07.
Building under quiet light (build/ in the worktree).

## Next

1. Build and run driver_test rows/lazy_change_lost, driver_close_test, lazy_noop_test locally.
2. Commit, State ready for review, submit A1 (fails-without on rows) and A2 jobs, verify A1/A4.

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

- R1 The await lives in the Driver's admission, not in the Core and not as three chained calls.
  The Core cannot hold a ChangeMembership across steps without bypassing the Worker's admission
  plan for the configuration append; chained append_noop/committed calls need loop hops and a
  placement that a concurrent write or a re-election invalidates. In admission the change stays
  unsubmitted while the Core is busy with the NoOp and its commit, and every error is the Core's
  own answer to the change (NotLeader, LogFull, Busy), so it matches a non-lazy leader by
  construction.
- R2 For a lone voter the Core takes no message while busy (Core::handle(Receive) returns on
  busy()), so leadership cannot be lost between the NoOp's append and its durable commit; A2's
  test loses it while the change waits behind the held NoOp batch, the message queued in the
  inbox, which the Core processes after the commit and before the change.
- R3 Waiter::noop (ask once per term) guards a livelock if the Core ever refuses the NoOp (LogFull):
  without it admission would re-ask forever with the Worker's output non-empty. Unreachable today
  (a lazy leader is elected with room for its NoOp; only the NoOp or a write grows its log), so
  no test; documented in lazy-noop.md's table.
- R4 Core's ChangeMembership path (append NoOp, NotReady) and can_change_membership() stay as they
  are: Core-level callers keep D3(a) as written; no consumer reads can_change_membership().

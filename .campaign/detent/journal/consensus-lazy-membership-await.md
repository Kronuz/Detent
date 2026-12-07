# consensus-lazy-membership-await: journal

State: waiting on jobs 261207-090654-03b836 261207-090658-cd07e1 261207-090701-236987 261207-090705-201c36 261207-090708-1a04ca 261207-091744-4516f1
Quest: .campaign/detent/quests/consensus-lazy-membership-await.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 at consensus:70de859: Driver::admit submits AppendNoOp{0} ahead of a ChangeMembership on
a lazy leader (once per waiter and term, Waiter::noop); the change waits on the busy Core until
the NoOp and its commit are durable. Worker::noop_deferred(). Tests driver_test rows (A1),
lazy_change_lost (A2); mutant change-skips-lazy-noop; lazy-noop.md and CHANGELOG 2026-12-07.
Local (quiet light, RelWithDebInfo): driver_test rows 30 checks, lazy_change_lost 14, all 1209;
driver_close_test 2534; lazy_noop_test ok; driver_mutants.py check applies.

## Next

1. Read the jobs whole when they finish; check CI on the pushed branch (TSan, platforms) for A4;
   paste `campaign brief`'s Evidence table; fill Result.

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
| A1 | 261207-090654-03b836 (rows at 70de859); 261207-090701-236987 (fails-without, mutant change-skips-lazy-noop) |
| A2 | 261207-090658-cd07e1 (lazy_change_lost at 70de859); 261207-090705-201c36 (fails-without, same mutant) |
| A3 | 261207-091744-4516f1 (grep check); [artifact] docs/mechanisms/lazy-noop.md: NotReady caveat replaced by the Driver's await (rows in the event table, paragraph after it, mutant list); CHANGELOG.md 2026-12-07 Changed |
| A4 | suite 261207-090708-1a04ca; CI on quest/detent/consensus-lazy-membership-await (pushed at 70de859) |

Messages: none received.

Examined: 261207-090654-03b836 (A1 rows) finished during the first wait; the rest pending at 09:17.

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

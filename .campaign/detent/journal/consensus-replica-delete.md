# consensus-replica-delete: journal

State: waiting on jobs 261201-032212-b7a81b 261201-032218-873280 261201-032220-01f1d4 261201-032222-73f27f
Quest: .campaign/detent/quests/consensus-replica-delete.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 at consensus:5106335, pushed (CI: A5). Jobs: build 261201-032212-b7a81b; A1
261201-032218-873280 (log, snapshot, refused); A2 261201-032220-01f1d4 (crash); A3
261201-032222-73f27f (mutant leave-skips-delete, --fails-without on `log`).
Local runs (quiet light, build/): log 53 checks, snapshot 91, refused 63, crash 1156 checks:
21 disk operations, 21 cuts, 12 old replicas (6 closed in the table, 6 still in the log), 9
deleted, no other outcome.

## Next

1. When jobs and CI finish: paste `campaign brief`'s Evidence table, Result, State ready for review.
2. If the lead takes option 1 of msg-498 (journal deletes a released group): leave drops
   not_at_rest; `refused` becomes the released-group delete case.

## Blocked on

Partly, the lead (msg-498): journal's delete_group takes only a closed group, and a consensus
group closes into the host table only when its last record is a checkpoint covering every batch;
a removed replica with batches after its checkpoint is released (status stored) and cannot be
deleted. Options sent: (1, recommended) journal deletes a released group too (floor = last
durable sequence); (2) consensus re-checkpoints the image first, O(image) per drain; (3) a
tombstone checkpoint format. Until ruled, leave deletes a group that closed into the table and
fails with `not_at_rest` (nothing deleted, the replica intact) otherwise.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | job 261201-032218-873280 (queued) |
| A2 | job 261201-032220-01f1d4 (queued) |
| A3 | job 261201-032222-73f27f (queued) |
| A4 | [artifact] consensus `docs/DRIVER.md` "Leave and rejoin" (consensus:5106335) |
| A5 | CI on quest/detent/consensus-replica-delete at consensus:5106335 |

## Result

<When ready for review: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- No journal pin bump: consensus pins journal:e860d7b, which contains journal:d89528f
  (`git merge-base --is-ancestor` checked).
- leave is the host's assertion that this incarnation is out of the group's committed
  membership; the Driver does not check its own view: a removed replica stops hearing appends
  once its removal commits (Core::peers), so it may never see the removal itself.
- The delete runs inside close_step on the loop, right after the Worker closed the Store into
  the table, so nothing can reopen the id between the close and the delete.

# consensus-replica-delete: journal

State: working
Quest: .campaign/detent/quests/consensus-replica-delete.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Driver::leave(GroupId) in include/consensus/driver.h: close as close() does, then, on the loop
in close_step right after the Store closed into the host table, journal's Host::delete_group.
Test test/driver_leave_test.cc (3 voters on faultfs hosts; node 3 removed, checkpoints, leaves,
is added back as learner incarnation 4 and catches up by log or by snapshot).

## Next

1. leave + test + mutant leave-skips-delete (driver_mutants.py), DRIVER.md "Leave and rejoin".
2. faultfs crash sweep of the leave (A2), case `crash` of driver_leave_test.
3. Build job, then A1/A2/A3 jobs; campaign verify --for A1; push for CI (A5).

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
| <A1> | <from `campaign brief`> |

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

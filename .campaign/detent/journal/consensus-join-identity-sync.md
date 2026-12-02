# consensus-join-identity-sync: journal

State: ready for review
Quest: .campaign/detent/quests/consensus-join-identity-sync.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 code written in the consensus worktree (quest/detent/consensus-join-identity-sync):
building `admission_nodes_test` and running `save`, `issue` locally.

## Next

1. Local green for `save` and `issue`; local `crash` with faultlab's include added by hand.
2. Commit, submit A1 (save, fails-without at mutants save-raw-fsync, save-no-directory-sync), A3.

## Blocked on

Nothing yet.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | pending |
| A2 | Sweep below |
| A3 | pending |

## Result

Pending.

## Rulings I made

Pending.

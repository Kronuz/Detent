# consensus-committed-membership: The Driver answers the committed membership next to the latest one

Risk: high (a shared public API). The lead writes this quest; contributors read it and never edit
it. Its machine state is in `state.json`: `campaign status consensus-committed-membership`.

## Outcome

Xapiand's quest cluster (D5, msg-893) answers a group's `members` from the committed membership, but
the Driver exposes only the latest (appended) configuration (`GroupState::membership`,
`Worker::membership()`), which a new leader can still roll back. After this quest the Core keeps the
membership in force at or below the commit index, and `GroupState` and the Worker answer it beside
the latest one, through every path that changes either: append, commit, truncation on a conflicting
leader, snapshot install, restart (reopen) and a lazy leader's NoOp.

## Acceptance criteria

- A1 Tests, each checking the two values: a change appended but not committed shows in the latest
  and not the committed; it shows in both once committed; a conflicting leader truncates it and
  both name the earlier membership; a snapshot install and a reopen restore the committed one; a
  single voter's change is committed at once. Each fails without the fix (--fails-without).
- A2 The committed membership never runs ahead of the commit index, and never moves backwards, in
  the simulation over leader changes and partitions (an invariant check added to the existing
  simulation): a job over N seeds, and a mutant (committed taken from the latest) it kills.
- A3 [artifact] The Driver's API docs and CHANGELOG name both values and when each changes.
- A4 The suite, TSan and CI pass.

## Contracts

Provides, in `consensus:driver`: `GroupState::committed_membership` (and the Worker's accessor) next
to the existing latest membership, whose name and meaning stay. Consumed by Xapiand cluster's
`members`. No wire or format change.

## Decisions

- Lead: one added field next to the existing one (no rename of `membership`); the contributor names
  the accessor to match `GroupState`'s style and records it.

## May land early

None: a public API.

## Tasks

None; one contributor (implementation, strong tier, high effort).

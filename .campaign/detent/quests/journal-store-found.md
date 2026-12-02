# journal-store-found: A shared Store can found a group whose first record is its first publication

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status journal-store-found`.

## Outcome

A shared `Store` can take a new group incarnation's table entry and hold without staging any record, so the group's first publication (a checkpoint with its artifacts) is the group's first record and its single commit point. A crash before that record leaves the group absent on reopen; after it, whole. `Store::create`'s existing behavior (an empty v1 checkpoint staged at once) is unchanged for its callers. Needed by consensus-create-from-capture (Xapiand's strata re-found, msg-566, D182): today a cut between `create`'s first turn and the capture's checkpoint reopens the group as `stored` with only an empty checkpoint, which consensus recovers as a fresh group at base 0, term 0.

## Acceptance criteria

- A1 A test founds a group through the new path, publishes a checkpoint at a nonzero sequence with artifacts, and reopens it whole, by value (sequence, artifact bytes, identity).
- A2 Crash at every durable step of the found path (the turn log's cut loop, each cut ended as the crash model allows): reopen finds the group absent or whole, never `stored` with no checkpoint. A mutant that stages the empty checkpoint first (today's `create`) fails it.
- A3 Refusals: founding an id that exists, or publishing anything but a checkpoint first, fails with a named error and leaves nothing.
- A4 [artifact] journal docs/mechanisms state the found path and its commit point; CHANGELOG line.
- A5 The suite, ASan, TSan and CI pass.

## Contracts

Provides `journal:store-found`, consumed by consensus-create-from-capture (consensus re-pins journal to it).

## Decisions

Lead, 2026-12-01: option 1 of consensus-create-from-capture's block (journal at Detent:6a9c76d3). Not chosen: a consensus-only synchronous section (blocks file syncs on the loop, atomic only while turns are idle, unbounded under load), and refusing partial groups at recovery (changes strata's open rule 3, Xapiand's contract).

## May land early

None: public API with a durability contract.

## Tasks

One contributor: implementation, strong tier, high effort; durability review.

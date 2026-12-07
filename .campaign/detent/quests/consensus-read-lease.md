# consensus-read-lease: A member holds a read lease that ends before any later-term leader can be elected

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-read-lease`.

## Outcome

With `Timing::lease_drift` set, a member holds a read lease that ends, on its own clock, before any
leader of a later term can be elected, for clock rates within the drift bound. The leader's lease
runs from the send time of the newest append a quorum answered; a follower's from the leader's
grant, anchored at the send time of the follower's own answer, so no clock is compared across
hosts. `Core::lease_until(applied)` answers it. With `lease_drift` 0 nothing changes. The design
is Detent docs/design/voter-read-freshness.md "Lease" (Where it lives 1-6, Leader, Follower,
Safety, the two consensus lifecycle tables), reviewed at the design lens of voter-read-freshness
(D189).

## Acceptance criteria

- A1 [decision] The lease lifecycle tables pass a design review: the D-row that records the
  voter-read-freshness "Lease" design review's acceptance.
- A2 Safety under drift: the simulation runs per-node clock rates within +-1% with an oracle that
  fails any lease held at a real time after a later-term leader's election, over stalls, restarts,
  partitions, membership changes and leadership transfers, for N seeds; consensus_simulation and
  liveness unchanged with `lease_drift` 0. Mutants, each killed by a job: anchor at grant arrival,
  the rate factor k dropped, the start guard dropped, a frame stepped at a stale Tick, TimeoutNow
  before granted leases end.
- A3 One test per lifecycle transition: a grant from another leader, term or unknown echo is
  ignored; grant entries drop on a term, leader or role change; a lone voter is always leased; a
  lease is void after a transfer; a restarted voter grants no vote for `election_min` after Start.
- A4 [artifact] `docs/mechanisms/read-lease.md` states the bound, the anchors, the clock source per
  platform and the grant's bytes per append; no message is added (CHANGELOG names the change).

## Contracts

Provides `Timing::lease_drift` (0 disables), `Core::lease_until(applied) -> time_point` (the end of
the member's lease covering `applied`, or none), `Receive::at` (the host's receive time for a
frame, stepped at `max(now, at)`), and the grant field in AppendRequest/AppendResponse (codec). Two
behavior changes: a restarted voter refuses votes for `election_min` after Start, and TimeoutNow
waits for granted leases to end. Consumed by Detent voter-read-freshness (pin bump).

## Decisions

- D189 (owner): leases, not a round per read. Lease answers are bounded-stale, not linearizable.
- The lease lives in consensus (design "Where it lives").
- Open, for the design reviewer of voter-read-freshness: the clock source (steady vs boot/continuous).

## May land early

None: the grant is a wire change and the vote guard changes behavior.

## Tasks

None; one contributor (implementation, strong tier, high effort).

# consensus-read-lease: A member holds a read lease that ends before any later-term leader can be elected

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-read-lease`.

## Outcome

With `Timing::lease_drift` set, a member holds a read lease that ends, on its own clock, before any
leader of a later term can be elected, for clock rates within the drift bound, over state that holds
every write acknowledged before its anchor. The leader's lease runs from the newest appends a quorum
of the membership in force answered, among those sent while `reads_at_commit()` held; a follower's
from the leader's grant, anchored at the send time of its own answer, so no clock is compared across
hosts. `Core::lease_until(applied)` answers it. With `lease_drift` 0 nothing changes. The design is
Detent docs/design/voter-read-freshness.md "Lease" at Detent:ca82c984 (fix round 2: R1-R3) (Where it lives 1-7, Leader,
Follower, Safety, the leader, follower and vote-guard tables) and the "Proposed consensus quest" in
the voter-read-freshness journal, whose seven changes this quest builds.

## Acceptance criteria

- A1 [decision] The three lifecycle tables pass a design review: the D-row that records the
  voter-read-freshness "Lease" design acceptance.
- A2 Safety under drift: the simulation runs per-node clock rates within +-1% with an oracle that
  fails any lease held at a real time after a later-term leader's election and any answer missing a
  write acknowledged before its anchor, over stalls, restarts and reopens, partitions, membership
  changes (the leader removing itself included), transfers (aborted ones included) and Gone or
  LeaderGone reaching part of a quorum, for N seeds; consensus_simulation and liveness unchanged
  with `lease_drift` 0. Mutants, each killed by a job: anchor at grant arrival; start guard dropped;
  frame stepped at a stale Tick; TimeoutNow before granted leases end; appends sent before
  `reads_at_commit()` counted (L1); leader counted outside the membership in force (L2); an aborted
  transfer ends Void and keeps leading (L3); Gone clears the guard (L4); answers matched by token
  alone across a reopen (L4); an undominated entry dropped (L6); a lone voter leased before
  `reads_at_commit()` (R1); Void recording, or an abort returning to Lapsed, before
  `reads_at_commit()` (R2); TimeoutNow sent before the leader's clock passes `s_g + E - d` (R3). The
  design's model (Detent docs/design/voter-read-freshness-model/lease_model.py) is the reference
  for each rule.
- A3 One test per lifecycle transition: a grant from another leader, term or unknown echo is
  ignored; entries drop on a term, leader or role change; dominated entries drop and undominated
  ones stay; a new leader whose commit trails an acknowledged entry grants nothing below it; a lone
  voter is leased once `reads_at_commit()` holds (at once with its NoOp deferred, else once it
  commits); an abort before TimeoutNow resumes reads within `l_L` plus
  a heartbeat, an abort after one steps down; frames stamped after the pass's Tick still heartbeat.
- A4 [artifact] `docs/mechanisms/read-lease.md` states the bound, the anchors, the clock source per
  platform and the grant's bytes per append; no message is added (CHANGELOG names the change).

## Contracts

Provides `Timing::lease_drift` (0 disables; invalid with `quiesce`), `Core::lease_until(applied)`
(the end of the member's lease covering `applied`, or none), `Receive::at` (the host's receive time;
every input steps at `max(now, its time)`), the grant `lease{echo, remaining, index}` on
AppendRequest and the rpc identity `(start, token)` (codec). Behavior changes, only with
`lease_drift` set: a vote guard that refuses pre-votes and untransferred votes while leading and for
`election_min` after a leader's frame, Start (reopen included) or leaving leadership, which Gone and
LeaderGone keep; a transfer is Void from its start (recording only while `reads_at_commit()` holds),
TimeoutNow leaves once the leader's clock passes `s_g + E - d` (`s_g` the newest `s_q` it granted
with), an abort before any TimeoutNow returns to Unconfirmed or Lapsed, and an abort after one steps
the leader down. Consumed by Detent voter-read-freshness (pin bump).

## Decisions

- D189 (owner): leases, not a round per read. Whether bounded-stale follower answers are acceptable is the owner's (L5, open).
- The lease lives in consensus (design "Where it lives").
- Clock source: the design's per-platform choice (CLOCK_MONOTONIC_RAW on macOS, N7).

## May land early

None: the grant is a wire change and the vote guard changes behavior.

## Tasks

None; one contributor (implementation, strong tier, high effort).

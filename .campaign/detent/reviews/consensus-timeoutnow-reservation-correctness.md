# consensus-timeoutnow-reservation review: correctness

Commit: consensus:3a2904cec21128c28fadc77e1fae3a3a6af15c14
Verdict: APPROVE
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261201-091643-0077a4 (membership_test at the fix: 670 checks, 0 failures; audit rows Tick 3,
  TimeoutNow 3, ChangeMembership 2, others 1 or 0).
- 261201-091645-1bfe71 (the tests over main's admission.h fail, the target Fenced 'persistence lacks
  preowned reservation') and 261201-091648-fdd7d9 (TimeoutNow no-op mutant killed): A1 and A2's
  fails-without.
- 261201-091654-e36fff (suite) and 261201-091726-70e79d (TSan) at 3a2904c: A3 locally; CI
  46702106425 was still running when I read status, so it is the lead's to confirm.

## What I checked myself

1. Q1, the A2 table. I enumerated every handler in core.h at 3a2904c, every Persist site (767,
   836, 1056, 1104, 1109, 1210, 1594, 1604, 1692), and each Persisted completion's chain
   (core.h:769-805: become_leader if elected, else advance_commit, then drive(tick=false), which
   never campaigns or proposes). Only three paths campaign: a Tick's drive (quorum 1 at once), and
   the tail of handle(Receive) (core.h:1214-1215) after a pre-vote quorum or an acted TimeoutNow.
   Both tail paths need `!busy()`, so an acting TimeoutNow's ballot is always the event's first
   Persist (it never changes the term: receive_message requires `request.term == hard_.term` and
   `leader_ == source`). A quorum-1 win's chain is ballot, no-op and commit, and nothing after
   (the new leader stages nothing, and drive(false) proposes nothing). A pre-candidate can't reach
   quorum 1. prevote_ is set only above quorum 1 (core.h:1523), and every log change that could
   shrink the quorum goes through follower() (AppendRequest, InstallPrepared), which clears it.
   Every other Receive persists at most one hard: a step-down's term, or a leader's advance_commit
   in the no-batch branch (core.h:1211-1213), which takes staged proposals onto the staged permit
   (worker.h:1176-1181). A truncating AppendRequest persists one batch no larger than its planned
   `storage_batch_size(true, true, entries, total)`. A configuration applied on append can't
   trigger a campaign. Read, ReadIndex*, Repair, RequestInstall, TransferLeadership, Wake,
   LeaderGone, PeerLimits and Applied don't persist. The table is complete, and TimeoutNow was its
   only under-reserving row.
2. Q2, the audit against worker.h, with mutants on other rows: probe job 261201-095704-eeedfd,
   scripts `run-mutant.sh` and `mutant.py` under
   `.scratch/detent/review-consensus-timeoutnow-reservation-correctness/`. Each mutant is applied in
   a review slot, then consensus_membership_test is built and run. The unmutated control passes
   with 670 checks and 0 failures.

   | Mutant | Result | Audit line (Cores) |
   |---|---|---|
   | Tick: ballot, commit (no-op dropped) | killed, 12 failures | `Tick at node 1 funds its Persist 2 (43 bytes; the plan reserves 2)` |
   | VoteResponse: hard only | killed, 24 failures, all from the audit | `VoteResponse ... funds its Persist 1 (43 bytes; the plan reserves 1)` |
   | ChangeMembership: entry only | killed, 8 failures | `ChangeMembership ... funds its Persist 2 (...; the plan reserves 1)` |
   | AppendResponse: nothing | killed, 110 failures | 106 `AppendResponse ... Persist 1 (...; the plan reserves 0)` |
   | AppendRequest: nothing | killed, 288 failures | 282 `AppendRequest ... Persist 1` |
   | PreVoteResponse alone: ballot, commit | survived, 0 failures | none: no quorum-1 pre-vote win exists (N1) |

   The audit funds slot by slot with byte bounds, as worker.h:1174-1185 does, and it catches a
   missing slot on any row the cluster reaches, not only TimeoutNow. The VoteResponse mutant is
   killed by the audit alone, with no Worker test involved.
3. Q3, the cost of reserving three slots on every TimeoutNow. The pack equals a Tick's, and
   validate_configuration (worker.h:731-736) requires the control pool to fund it, with
   control_slots at 3 or more. A follower target holds no other control permit except an install's
   cutover permit, whose `cutover_debt_` already returns Busy. The unused no-op and commit slots
   go back as soon as Core is idle after the event (worker.h:1223 `if (!core_->busy())
   release_pack()`): at once for a TimeoutNow that does not act, and when the ballot completes for
   a multi-voter candidate. Under Pressure, the leader resends TimeoutNow every heartbeat
   (core.h:1544) until the transfer aborts at election_max. After that the target's own Tick
   campaigns, with the same pack. This adds no new way to refuse or stall a handoff.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| N1 | no | nit | PreVoteResponse's no-op and commit slots are unreachable: a pre-vote quorum never wins at once. A mutant dropping them survives, and the journal already says so. Keeping them is right: one plan branch for both campaign starters (one shape) costs nothing, because the slots go back at once. | eeedfd prevote-noop; core.h:1523, follower() | Keep as is (recommended), or give PreVoteResponse its own ballot-only row. The owner decides; neither is blocking. |
| N2 | no | nit | The audit keeps a pack until `admit` returns, where worker.h:1223 releases it once Core is idle. A Propose replaces the pack (membership_test.cc admit), where worker.h:787 keeps it. An event whose plan_event throws is still stepped, unaudited. With ProbeCluster's synchronous completions these never differ, and Core emits no Persist after it goes idle. | membership_test.cc ProbeCluster::admit, fund | Optional: release the pack in `fund`/`consume` once `!core->busy()`, to match the Worker exactly. |
| N3 | no | gap | The audit reaches 11 rows. Gone, SnapshotResponse, Install*, ReadIndex*, InstallPrepared and the request events rest on code reading. My reading agrees with the table: at most one hard each. | 0077a4 audit print; core.h:1183-1213 | None needed for this quest. |

## Not run

- CI 46702106425: it was still running at review time.
- No Worker-level probe of a multi-voter TimeoutNow under a control pool exhausted by other
  holders. Q3 rests on worker.h:731-736 and 1223 and on the passing suite (e36fff).
- Session: I ran as a subagent of the lead, not in a session of my own titled
  `detent · reviewer consensus-timeoutnow-reservation correctness`.

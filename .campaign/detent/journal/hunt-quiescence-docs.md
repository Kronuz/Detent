# hunt-quiescence-docs: journal

State: ready for review
Quest: .campaign/detent/quests/hunt-quiescence-docs.md (the lead's; never edit it)

## Doing

- Rewrote the Rest bullets (leader rests, follower rests, a rest ends) of consensus
  `docs/mechanisms/quiescence.md` (the page lives under docs/mechanisms/, not docs/) to match core.h
  at consensus main 55440171. Commit on quest/detent/hunt-quiescence-docs (not pushed).

## Next

1. Lead checks the rules below (A2).

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | `docs/mechanisms/quiescence.md` contains "AppendNoOp" (rest-ends bullet) |
| A2 | [manual] the lead, 2026-12-27, checked the page at consensus:fe07885 against core_drive.h:37-48 (`wakes`), :69-78 (`leader_at_rest`), core_election.h:90-97 (`handle(AppendNoOp)` wakes a resting leader when it places the NoOp) and core_receive.h:175-182 (follower rest: commit covers the log, committed membership, leader votes and is not leaving, no reinstall, no forwarded read); each stated rule holds. The page omits the per-peer keepalive and blocked conditions of leader_at_rest, a detail below the page's level |

Rules the page states, with the implementing line:

1. Leader rests only with `Timing::quiesce`, started, role Leader, not busy, nothing staged, no read, no transfer, replicas to replicate to, not a witness: core_drive.h:70.
2. Commit index durable == last index; last entry is of the leader's term unless `noop_deferred_` (lazy leader rests): core_drive.h:71.
3. Membership in force committed, no voter leaving, leader votes in it, a peer per replica: core_drive.h:72-73.
4. Each replica: no flight, snapshot, install request, keepalive or block; matched == last index; told == commit index (acknowledged an append carrying the commit): core_drive.h:74-76.
5. Rest is entered at the end of every step: core_lifecycle.h:122. No timer armed at rest: core_drive.h:12, drive() returns core_drive.h:93.
6. Wake list, leader: any Receive, Propose, Read, ChangeMembership, TransferLeadership, PeerLimits, Repair: core_drive.h:45-47; Wake (any role): core_drive.h:38; step() applies it: core_lifecycle.h:120.
7. AppendNoOp is not in `wakes()`; handle(AppendNoOp) wakes a resting leader once the NoOp is placed (a non-lazy leader rejects Current, a busy or non-leader one rejects, none wakes): core_election.h:90-97.
8. Leader wake effect: heartbeat at once, CheckQuorum window restarts, peers told reset so it rests again after every replica acknowledges: core_drive.h:50-55.
9. Follower rests on an append whose commit covers its log, committed membership, source votes and is not leaving, no reinstall, no forwarded read: core_receive.h:179-180 (same assignment ends it on a frame that leaves it behind).
10. Follower wakes on another member's PreVote/VoteRequest (not its leader's): core_drive.h:41-44; on a forwarded read: core_reads.h:62; on RequestInstall: core_snapshot.h:244; wake effect (election timer runs, re-ack due): core_drive.h:56-57.
11. Role change ends rest: follower() core_election.h:30; candidate core_election.h:140; leader core_election.h:175.

## Result

`docs/mechanisms/quiescence.md` lines 16-37. Points at lazy-noop.md for the lazy leader's rest. No code change.

## Rulings I made

- The page is docs/mechanisms/quiescence.md; the quest's `docs/quiescence.md` path does not exist.
- Added the follower wakes on a forwarded read and RequestInstall, and the follower-rest exclusions, since the code has them and the page claimed to list the wakes.

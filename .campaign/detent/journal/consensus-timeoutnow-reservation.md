# consensus-timeoutnow-reservation: journal

State: waiting on jobs 261201-091645-1bfe71 261201-091648-fdd7d9 261201-091654-e36fff 261201-091726-70e79d
Quest: .campaign/detent/quests/consensus-timeoutnow-reservation.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 code done on the quest branch: consensus:8671ce3 (tests), consensus:3a2904c (fix).
Mutant: local branch `mutant/timeoutnow-noop-dropped` (consensus:655c1c3, never pushed): the fix
with TimeoutNow planning hard, hard (no no-op).

## Next

1. Read the jobs' logs whole (0077a4 passed: 670 checks, 0 failures, audit rows as tabled); 1bfe71
   (tests over main's admission.h) must fail with the target Fenced 'persistence lacks preowned
   reservation' and the audit's TimeoutNow Persists 2 and 3 unfunded; fdd7d9 (mutant) must fail;
   e36fff suite; 70e79d TSan.
2. Pushed consensus:3a2904c; CI run 46702106425: watch with `gh run watch -i 120`.

## Blocked on

Nothing.

## A2: what each admitted event may persist against its plan

Persist sites in core.h at consensus:901b677: 767 (Tick's staged flush), 836 (InstallPrepared),
1056 (propose_membership), 1104/1109 (Propose), 1210 (Receive), 1594 (campaign), 1604
(become_leader), 1692 (advance_commit). Sizes (storage.h:89): hard 34 bytes, no-op batch 43.
The Worker draws each Persist from the event's pack in order (worker.h:1175-1185); a batch
carrying proposals is the staged permit's, whose continuation funds the next once the pack is
spent. "audit" is membership_test's ProbeCluster audit: every admitted event's Persist chain is
funded slot by slot, as worker.h does; it prints each row's longest chain.

| Event | What its handling may persist | Plan | Evidence |
|---|---|---|---|
| Tick (follower, candidate) | campaign's ballot (1594); quorum 1: elected, its completion appends the no-op (800, 1604), whose completion commits (1692) | hard, noop, hard | audit Tick = 3 (lone voter) |
| Tick (leader) | D3 removal (1568 -> 1056) and its commit; staged proposals (767, staged permit) | the removal's ChangeMembership plan, else none (worker.h:752-755) | audit (handoff's removal); driver_replace_test |
| Start | none: a lone voter's election is made due, the next Tick funds it (748-762) | none | audit Start = 0 |
| Propose | the staged batch (1104, 1109) and its commit | staged permit and continuation (worker.h:767-777) | audit Propose (commit_one) |
| ChangeMembership | Configuration entry (1056); quorum 1 commits it on its completion (1692) | entry, hard | audit ChangeMembership = 2 |
| Receive AppendRequest | one batch (1210); its completion delivers only (a follower's advance_commit returns, 1679) | one batch | audit AppendRequest = 1 |
| Receive AppendResponse | advance_commit's hard (1206 -> 1692) | hard | audit AppendResponse = 1 |
| Receive VoteRequest | ballot or newer term (1210) | hard | audit VoteRequest = 1 |
| Receive VoteResponse | a win's no-op (1335 -> 1604; its commit waits for peers: lead() zeroes matched), or a newer term's hard (34 <= 43) | noop, hard | audit VoteResponse = 1 |
| Receive PreVoteRequest | none: answered at once (1183-1186) | none | audit PreVoteRequest = 0 |
| Receive PreVoteResponse | a quorum campaigns (1215): the ballot; quorum 1 adds no-op and commit | hard, noop, hard | audit PreVoteResponse = 1; quorum 1 unreachable here (pre-votes start only above quorum 1, follower() clears them) |
| Receive TimeoutNow | campaign (1216): quorum 1 wins at the ballot's completion, then no-op and commit | **was hard alone: under-reserved**; now hard, noop, hard | Worker and Core handoff tests; audit TimeoutNow = 3; mutant |
| Receive Gone | none: leader_lost returns before persistence (1189-1192) | hard (unused) | code |
| Receive SnapshotResponse, InstallRequest, InstallRequestResponse, ReadIndexRequest, ReadIndexResponse | a newer term's hard, or a leader's advance_commit (1206) | hard | code |
| Read, Repair, RequestInstall, TransferLeadership, PeerLimits, Wake, LeaderGone | none (no persist site reachable) | none | code |
| internal: Persisted | the admitted event's continuations, from its pack | the event's | audit |
| internal: Applied | none: deliver, ready_reads (987-994) | n/a | code |
| internal: InstallPrepared | a caught-up install's hard (836) | its cutover permit (worker.h:1081-1082) | code |

Under-reserved: TimeoutNow only. Fixed by planning it in PreVoteResponse's branch.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261201-091643-0077a4 passed at consensus:3a2904c (Worker target leads, commits "after" after "before" in term+1); fails without: 261201-091645-1bfe71 (tests over main's admission.h) |
| A2 | table above; 261201-091643-0077a4 (audit rows); mutant timeoutnow-noop-dropped: 261201-091648-fdd7d9 |
| A3 | suite 261201-091654-e36fff; TSan 261201-091726-70e79d; CI run 46702106425 |

Jobs examined:
- Round 0 (harness bug, superseded by the rebuilt commits): 261201-091247-1b25e1 failed only
  "the lone voter promotes 2 beside itself, leaving" (WorkerGroup::change waited for the
  promotion in force, but the D3 removal follows within one 5 ms step; it now waits for
  ProposalPlaced); 261201-091304-d25e8c (at main's admission.h) failed with
  `the target is not fenced (persistence lacks preowned reservation)` and the audit's
  `TimeoutNow at node 2 funds its Persist 2 (43 bytes; the plan reserves 1)`;
  261201-091255-c46c9c (mutant) failed with `(foreign or oversized append reservation)` and
  `Persist 2 (43 bytes; the plan reserves 2)`. 261201-091251-e43fd2 cancelled (superseded:
  same command). 261201-091710-d5a83c cancelled (its regex missed driver_replace's names).

## Result

<pending>

Changelog line for the lead: "A received TimeoutNow reserves the no-op and commit a sole voter's
immediate win appends, so a lone-voter leader's handoff to a promoted learner commits (Xapiand
B28)."

## Rulings I made

- A1 lives in membership_test.cc (no CMake change): a WorkerGroup of Workers over PosixIO with
  FlushMode::plain under the build's .scratch/, as consensus_test.cc's journal tests do, not
  faultfs (linking faultlab needs CMakeLists.txt, held by another quest).
- A2's class sweep is an audit in ProbeCluster: every event the cluster admits (Tick, Start,
  Receive, Propose, ChangeMembership) is planned with plan_event and the Worker's leader-Tick
  rule, and every Persist it and its completions emit must fit the next slot; a proposal batch
  is the staged permit's. Steps tests make on a Core directly stay unaudited.
- TimeoutNow and PreVoteResponse share one plan branch: both start a campaign.
- Rewrote the two unpushed commits so the tests commit carries the harness fix (fails-without
  then runs the final tests over main's admission.h).

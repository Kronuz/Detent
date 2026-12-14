# consensus-append-answer-overlap: journal

State: waiting on jobs 261214-024907-b01cf7 261214-024909-c0d37a 261214-024910-cdfc76 261214-024920-206fda 261214-024921-e37c3c 261214-024922-fad515 261214-024924-dc67ac 261214-024925-2daf79 261214-024926-551407 261214-024928-36abe3 261214-024929-fd352c 261214-024931-c0b8aa 261214-024932-ab0f68
Quest: .campaign/detent/quests/consensus-append-answer-overlap.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Session 2. Probes f3c447 and ec96f0 read whole:

- f3c447 (4f71777): read_lease_test did not compile (overlap-crash passed a temporary's actions to
  the rvalue-deleted `find`). Fixed in consensus:5b32a16, which also prints each node's state at
  the end of append_overlap and drops the committed `test/transport/__pycache__` pyc.
- ec96f0 / 9f1dc7 (without the fix): every check failed, but for a harness reason. 9f1dc7's node
  states at 100-200 ms: leader 1 term 4, last 40, committed 0, busy; followers last 10, committed 0.
  The harness ran a Worker's turns back to back, so a leader's completion was followed at once by
  the Tick that persists its staged writes: no answer ever reached it unbusy, nothing committed (at
  the fix as well: its answers need the full step). The Driver's step delivers inputs before each
  turn; consensus:94fab9b makes the harness do the same.

consensus:37bd30b points the duplicate-recorded mutant at record_answer (its old mutation point
was refactored away; found 0 times). Probes a3f30c, 05c79f, 96a862 cancelled unrun: the evidence
jobs below run the same tests at the head.

Wire: no DTC2 or rpc-lane byte changes. No message or field is added; the change sends more
AppendResponses (an early one acknowledging the durable log) and more keepalive AppendRequests (the
snapshot keepalive's existing shape). `campaign check`'s "xapiand:cluster consumes consensus:rpc-lane"
warning is by file set, not by bytes.

### Design note

Today (consensus:1c52e44): a busy Core (one `Persist` outstanding) drops every Receive, and the
Worker refuses it (`Busy`, the host keeps it). Peers::admit keeps one input per connection, so the
frames behind it stay unread. A follower's answer to an append that changes its log or hard state
(a commit index included) goes out only after that persist. A leader is gated the same way: it
steps answers and sends (heartbeats, grants) only between its own persists, and with a flight out
(pipeline 1, Detent's) it sends no heartbeat. Under steady writes, at persist p:

- follower answer delay up to 2p (arrives during a persist, then its own);
- leader anchor age up to one flight cycle (~2p_F + p_L + rtt);
- follower lease left at grant ~ l - 2 x (grant spacing), spacing ~ one flight cycle.

So the follower alone answering early does not keep the leader's lease at p = 600: anchors come
once per flight. Arithmetic in "Rulings" 1; the test measures it.

The mechanism, "the lease step" (read-lease.md, new section):

1. What a frame's lease part is. At a follower, its leader's append in a durable term: the vote
   guard's contact, the grant, and an answer. At a leader, an answer in its term to its own start:
   CheckQuorum's `answered_`, `echo`, and the anchor credit.
2. When the Worker cannot step a Receive (Busy: a persist outstanding, a completion or application
   pending, maintenance due), it steps its lease part at once (`Core::lease_step(const Receive&)`,
   the frame not moved). If nothing else is left for the full step, the frame is done (Accepted:
   the connection's slot frees); otherwise it stays with the host (Busy) for its full step after
   the persist. The lease step is idempotent (the ring's first-answer rule dedups the answer; a
   grant already taken is dominated).
3. What an answer acknowledges. `matched` never exceeds the durable log D: with a log mutation
   outstanding, D = its replace_from - 1; otherwise the last index. An answer whose `matched` <= D
   (and whose term is durable) goes at once, in the full step too; one past D is sent after the
   persist, and the rpc's first answer also goes at once for its durable prefix (success,
   matched = D). The leader credits that one (anchor) and, for a flight in flight, does nothing
   else (`matched != through`). A follower lease step that fails the log check answers nothing for
   an append with entries (an earlier frame waiting for its full step may extend the log it
   checks); a keepalive's compacted refusal still answers.
4. Done (consumed) at a follower: no entry to add (every entry present and equal), no commit to
   learn, the witness bound unchanged, the answer complete (matched == previous + entries). A
   keepalive (previous 0, commit 0, no entries) is done.
5. Leader: with leases, a peer with a flight out longer than a heartbeat gets the snapshot
   keepalive's shape (`AppendRequest{term, rpc, 0, 0, 0, 0, {}, 0, start, grant}`) each heartbeat;
   while a persist is outstanding, a Tick sends those keepalives to every peer, and
   `next_deadline()` reports the heartbeat deadline. Nothing else of `drive` runs while busy
   (no entries, no CheckQuorum, no commit).
6. When the lease grant is taken: at the lease step, i.e. at the frame's arrival; `a` (ring) is the
   lease step's time, when the answer leaves.
7. Crash cases. (a) A follower crashes with a persist outstanding: every answer it sent
   acknowledged at most D, durable before the persist; it restarts from its durable log, which
   holds every acknowledged entry. (b) Its vote guard restarts at Start (the start guard), after
   every answer it sent, so it grants no pre-vote or untransferred vote before any lease anchored
   on it ends. (c) Term: lease steps and early answers only in a term already durable
   (`hard_.term == durable_.term`); an answer in a newer term waits for its persist, as today.
   (d) A leader that crashes loses only in-memory anchors (its restart waits E - d before a
   TimeoutNow, as today). (e) A leader's keepalive sent while its batch persists carries
   `durable_.commit_index` and its grant; nothing un-durable.

Without `lease_drift` nothing changes (lease step off, no keepalives, answers as today), so the
Driver and lease-free hosts keep today's behavior.

## Next

1. Read the evidence jobs whole (grep FAIL); fix what fails. consensus_completion_asio fails on
   consensus main on macOS (quest consensus-completion-asio): expected in the suite, not chased.
   Branch pushed at consensus:37bd30b for CI.

Jobs at consensus:37bd30b (mutant and without-fix commits made by test/read_lease_mutants.py and
.scratch/overlap/without_fix.sh on top of it):

- A1: 261214-024907-b01cf7 (append_overlap 300-600 and 100-200 ms); fails-without at
  consensus:7309940 (core.h, worker.h at main) 261214-024909-c0d37a; mutants flight-no-keepalive
  261214-024928-36abe3, worker-no-lease-step 261214-024929-fd352c.
- A2: read_lease_test 261214-024910-cdfc76; mutants ack-stepped 261214-024920-206fda, ack-batch
  261214-024921-e37c3c.
- A3: read_lease_test 261214-024910-cdfc76; mutants grant-unstepped 261214-024922-fad515,
  busy-no-keepalive 261214-024924-dc67ac, busy-no-credit 261214-024925-2daf79, busy-no-deadline
  261214-024926-551407, duplicate-recorded (retargeted) 261214-024931-c0b8aa.
- A5: suite 261214-024932-ab0f68; CI on the pushed branch. TSan: CI's.

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | pending: 261214-024907-b01cf7, fails-without 261214-024909-c0d37a, mutants 261214-024928-36abe3, 261214-024929-fd352c |
| A2 | pending: 261214-024910-cdfc76, mutants 261214-024920-206fda, 261214-024921-e37c3c |
| A3 | pending: 261214-024910-cdfc76, mutants 261214-024922-fad515, 261214-024924-dc67ac, 261214-024925-2daf79, 261214-024926-551407, 261214-024931-c0b8aa |
| A4 | [artifact] consensus `docs/mechanisms/read-lease.md` "The lease step" (bbdafb4); append-pacing.md pointer |
| A5 | pending: suite 261214-024932-ab0f68; CI at consensus:37bd30b |

## Result

<pending>

## Rulings I made

1. The leader side is in scope: A1 asks that the leader's lease never lapse at p 300-600, which the
   follower alone cannot give. With pipeline 1 a follower's anchor comes once per flight (send,
   up to 2p at the follower, up to p at the leader before it steps the answer and sends the next),
   so anchor age reaches ~2p_F + p_L > l_L = 978 at p = 600, and the follower's lease left at a
   grant is ~ l - 2 x spacing. Keepalives each heartbeat, and the leader crediting answers while
   busy, bound both by a heartbeat plus a round trip. Same files (core.h, worker.h).
2. Lease-gated: with `lease_drift` 0 nothing changes (the Driver refuses leases).
3. The early answer is a success acknowledging `D` (wire unchanged, no new message): the leader
   credits it and, its flight still out, ignores it (`matched != through`). One extra
   AppendResponse per append whose entries are not yet durable, and keepalives each heartbeat
   while a flight is out or the leader persists.
4. A frame whose lease step is all of it is Accepted (done), so Peers::admit's one input per
   connection frees and the next keepalive is read; any other stays Busy. Busy now may carry a
   side effect (the lease part, idempotent); the "retain the caller's event" contract holds.
5. Keepalives lower a witness's truncation bound to 0 until the next append reports it, as snapshot
   keepalives already did; a lease step that would change the bound is not done. Detent runs no
   witnesses.
6. A retained frame stepped again re-stamps the vote guard's contact at the Core's clock: later than
   its receipt, so the guard only lengthens (conservative), as a late full step did before.
7. append_overlap admits a node's frames before each Worker turn, as the Driver's step delivers
   inputs before each run_one (consensus:94fab9b). Back-to-back turns let a leader's Tick re-persist
   its staged writes right after each completion, so no answer reached it unbusy and nothing
   committed, at main and with the fix: a harness artifact, not the quest's mechanism.
8. The stray test/transport/__pycache__ pyc is removed from the branch (git rm --cached); the
   mutant runner runs with PYTHONDONTWRITEBYTECODE=1. .gitignore is outside the file set: unchanged.

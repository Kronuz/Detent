# consensus-append-answer-overlap: journal history

Moved from the journal (msg-1255: live part under ~150 lines). Not read by the Resume prompt.

## Doing, sessions 1-7

Session 7 (fix round 4, durability review r3 CHANGES at consensus:1ce81f2, D219; V5: table first,
class sweep). Table consensus:f24a16b (read-lease.md: maintenance, checkpoint preparing, checkpoint
captured, install, a compacted base; `Core::replaces`; the slot per held kind). Code and tests
consensus:76b6076:
- B1: `lease_append` returns `request.entries.empty()` below the base (core.h): a compacted
  keepalive is done. Tests: lease-table base-2 rows in own batch, commit and storage (keepalive,
  heartbeat done; append held); `--lease-slot` "slot, compacted" (keepalive in front of and behind
  a held resend at base 1). Mutant compacted-keepalive-held.
- B2 (a): `Core::replaces` (was covers): an append of the held append's term replaces it, covering
  or not; answers keep the cover. Tests: lease-table Core::replaces rows; `--lease-cover` rewritten
  (covering and non-covering replacement, another term and a TimeoutNow Busy); `--lease-slot`
  storage/own-batch/link rows updated, "slot, checkpoint" (redundant held resend, checkpoint
  preparing, next flight answered 2 and keepalive answered at once) and "slot, capture" (the same
  while the capture holds the Core); append_overlap `checkpoint` arm (each follower two checkpoints
  in the window, the second compacted), CTest consensus_append_overlap_checkpoint. Mutants
  append-replaces-covering, append-replaces-any-term; cover-commit, cover-probe retired.
- B3: guards gets R8's case (lease step's clock); frame-at-stale-tick names core.h's lease-step
  line; new step-at-stale-tick (full step, guards). held-unstamped: `--lease-install` holds frames
  through an install by value (no lease part, replacement, guard from receipt 1020: refused at
  1119, granted at 1120); retired as equivalent (Rulings 22), its job must pass at the mutant.
- F5: budgets uses Host transport only (no Core/Worker); main's CI aborted groups_test on
  macos-x86_64 too (46872116991 fetch-alongside-*). Jobs: 261214-160029-5f4175 (head),
  261214-160030-14a474 (main a02f17e), 30 runs each.
Probe 261214-155912-611ae1 at 76b6076, read whole (90 lines): read_lease_test every case ok;
worker_test lease-held 6/0, lease-slot 88/0, lease-install 15/0; append_overlap 300-600, 100-200 and
both checkpoint arms passed (300-600 checkpoint: 0 lapsed of 29217 passes, min 781, answer delay max
0 of 510; 100-200 checkpoint: 0 of 16285, min 781); lease-cover 4 FAIL: the test (entry 4 held
behind owed maintenance, so the heartbeat replaced it before it persisted), fixed at
consensus:a0a9561; probe 261214-160423-d0c73c lease-cover 18/0.

Session 6, fix probe 2cde80 (consensus:8d975b0), read whole (667 lines): read_lease_test every case
ok; worker_test lease-cover 9/0, lease-held 6/0, lease-slot 59/3; append_overlap 300-600 passed
(answer delay max 0 of 173; leader lease left min 783, p50 927, 0 lapsed of 10000; grants min 726)
and 100-200 passed (max 0 of 153; min 841, p50 937, 0 lapsed; grants min 712). The 3 lease-slot
failures are the new "slot, maintenance" block's first steps: x was not accepted at once (burst 1
owes maintenance after every completion and a Worker owing it takes no proposal), so the rest ran
without x. Test fixed (consensus:1ce81f2: x retried as a host's writer does). Main merged
(consensus:304545c). Probe 261214-133859-996444 at 1ce81f2 (worker_test lease-slot/cover/held,
read_lease_test all); the round's evidence is queued after it.

Session 6 (fix round 3, the sweep's first probe). 82cd67 (consensus:117829a), read whole (2 KB):
read_lease_test all ok but lease-table and leader-answers; worker_test lease-cover 9/0, lease-held
6/0, lease-slot 50/0; append_overlap 100-200 passed; 300-600 failed one line. Decided by the table:

- lease-table "own batch: one whose previous term differs ... held: none": the test. Its frame
  (term 1, previous 2, previous term 2) fails `valid()` (previous_term > term), so no step answers
  it. A term mismatch needs entries of an earlier term: the row now runs under leader 3 in term 2
  over 1..2 of term 1 (consensus:7d26569).
- leader-answers "lease until 2708, the flight sent at 1800": the test. 2708 = 1730 + 978: the
  Persisted that sends x's flights steps at the Core's last clock (answers received at 1730), and
  the harness stamps a frame's `sent` at the host clock (1800). Uncredited it would be 1720 + 978
  (the 1720 heartbeat's anchor), so the credit at arrival happened. A Worker ticks before each
  Persisted; the case now does (consensus:7d26569).
- append_overlap 300-600 "the leader's lease never lapses: 894 passes without it": d0132b
  (consensus:7d26569, read whole: lease-table and leader-answers ok; 300-600 traced) shows two
  things. (1) All 894 passes are one lapse at the window's start: leader 2 at 5886 (2 s after its
  election) with committed 0, its term's first commit at 6778, the lease held from 6780 to the
  end: the harness measured before any lease could exist (Ruling 21). (2) A hole the lapse check
  missed: leader 2 sent nothing from 8687 to 9279 while a maintenance operation ran 8734-9279 with
  applied 4 < committed 5 and the Core idle (x's application owed), grants at 9279 carrying 386 ms
  left (878 steady). The table's "the maintenance Tick drives as usual" was wrong (Ruling 18).
  Fixed: table consensus:e527b4d, code consensus:3a109db (an owed application steps during the
  operation with leases; runnable() reports it; worker_test "slot, maintenance"; mutant
  application-waits-maintenance), the below-base row consensus:85553b8, the harness window and an
  aging bound (lease left > l_L - 300 at every measured pass) consensus:8d975b0. Probe pending:
  261214-132144-2cde80 at consensus:8d975b0 (read_lease_test all, worker_test lease-cover/held/
  slot, append_overlap 300-600 traced and 100-200).

Session 5 (fix round 3, V5: table first, class sweep, evidence at one head). Probe
261214-113106-560b53 (consensus:9fb8f11), read whole: read_lease_test all ok, worker_test
--lease-cover 9/0 and --lease-held 6/0; append_overlap 300-600 FAILED: "every write taken commits
and applies at node 1/3: applied 11 of 12" (both followers busy at the end), "an append without
entries is answered 231 ms after it arrived", "the leader's lease never lapses: 331 passes without
it" (min -14980); 100-200 FAILED: "answered 20 ms after it arrived" (no lapse). 9454 and 6940
refusals of appends with entries.

Cause (its 3 s trace): a follower refused its leader's append while its Worker waited on its own
storage with the Core idle (6772 "refused 1<-2 rpc 65", node 1's IO 6741-7114 with nothing of its
own to persist): `hold` held only at a busy Core, so the keepalives behind (rpc 68, 70, 72) waited
231 ms. The harness ticks every ms, so maintenance (reclaim, 300-600 ms there) falls due every 16
turns: a Worker waits on maintenance IO most of the time. The leader refuses answers the same way
on its maintenance IO. The drain (3 x persist_max + 500) also ignored maintenance IO: each of its
four storage stages can wait one first.

Round 3 design (read-lease.md "The lease step", table at consensus:0bd4a96): one rule for every frame
the Worker cannot step (it waits for any reason, or its sender's frame is held): lease part at
arrival; done -> Accepted; else its sender's slot (one per connection) if empty or covered (append
and answer covers in `Core::covers`); else Busy; held frames stepped whole at the first turn that
can. Leader answers take the slot, so the whole-but-sends step, `fund_commit`, the Persisted
reorder and the busy guards in receive_answer/acknowledge go (back to main's code). covers stays:
the resend and commit-heartbeat rows need it.

Round 3 code at consensus:117829a (class sweep): `Worker::hold(Receive&)` (one Receive per sender,
`Core::covers`), `holds`, `steps_held` (a leased Worker steps held frames only when it does not
wait), `waits()` shared by submit and steps_held; `lease_step(receive)` without `funded`. Tests,
one per table row: read_lease_test `lease-table` (follower rows by value in own-batch, commit and
Worker-storage states; witness keepalive; Core::covers), `leader-answers` (leader rows),
`overlap-answer` rewritten (held answers credited, stepped whole one per persist end);
worker_test `--lease-slot` (the slot over maintenance IO with the Core idle, own batch, commit,
link order, output pending, a leader's held answers). append_overlap drains until every write
applies (Rulings 14). Mutants: 49, one per rule (read_lease_mutants.py; every search text occurs
once; tools/mutants.sh --check 17 and driver_mutants.py check 45 still apply). Probe
261214-124429-82cd67 (build, read_lease_test all, worker_test --lease-cover/--lease-held/
--lease-slot, append_overlap 300-600 and 100-200 each its own run), pending.

Session 4 (fix round 2, F1). Round 2's probes, read whole: 384483 (head consensus:bf80672) passes
every read_lease_test case and fails A1 in both arms: 300-600 "an append without entries is
answered 222 ms after it arrived", "the leader's lease never lapses: 525 passes without it", "a
follower holds its lease after every grant it steps" (min -15588: lease_until 0, a grant echoing a
stale answer); 100-200 "answered 3 ms after it arrived". 54cec4 (mutant lease-hold-off) fails the
same three plus the same arm-2 line (max delay 488 ms): the hold alone changes little.

Causes, confirmed by trace 261214-105005-61c9a6 (consensus:158e7d5, the full log at
~/.scratch/campaign/jobs/261214-105005-61c9a6/a1/log; `campaign job log` shows only its end):
leader 2 refused flight-completing answers ("refused 2<-1 answer rpc 24 success 1 matched 2") for
246-1043 ms each, and its lapse 5882-6349 ran exactly while both peers' answers waited; followers
refused entry and commit appends behind the held slot (1<-2 rpc 47 420 ms, 3<-2 rpc 88 338 ms).

- Follower: the one-append slot. A heartbeat with a commit to learn is not done (the commit needs a
  persist), so it takes the slot; the leader's next append (its whole answer came early, so the
  flight is done and it sends entries, or rpc_timeout 500 < a 600 ms persist resends them) finds
  the slot full: Busy, and the keepalives behind it wait out the persist (1308 refusals with a
  commit, 5308 with entries). Fix: a later append from the leader in its term that covers the held
  one (previous at or below, its entries, a commit as high, its read probe) takes its place.
- Leader: an answer that completes a flight (matched == through) is not done while the leader
  persists: Busy, so its link, and the keepalive answers behind it, wait out the persist. Anchors
  and echoes age by a persist, so the leader's lease lapses and grants echo stale answers. Fix:
  while it persists the leader steps an answer whole but for its sends (no replicate, probe or
  TimeoutNow); done. The drive after the persist sends them, and runs before the commit the
  answers allow persists (Persisted: deliver, ready_reads, drive, then advance_commit), so the next
  flight is not a persist later.

Session 3 (fix round 1). Durability review CHANGES at consensus:37bd30b
(`.campaign/detent/reviews/consensus-append-answer-overlap-durability.md`). Causes found:

- F3 (defect, core): every follower sets `witness_bound_` on each append, so a keepalive
  (data_matched 0) never matched it and its lease step was never done. Only a witness reads the
  bound: required only at a witness (consensus:e966d22). Test `read_lease_test keepalive`, mutant
  keepalive-witness-bound (consensus:2c2f387).
- F4 (test): overlap-leader kept 1's disk held after `complete_disk(1)`, so the batch's commit (a
  hard-state persist) stayed pending and `committed()` (the durable commit) at 2. The followers lack
  the entry during the hold by design (a leader sends an entry once it persists). Release the disk
  first (consensus:ccb927f).
- F2 (test): overlap-crash stepped 2's pre-vote with `at` = restart + 500 while 2's host clock stood
  at the restart: the Core's clock jumped 500 ms ahead of the clock the oracle reads, so every lease
  end 2 took after read 500 ms late in the oracle (acks within 500 ms after the true anchor flagged).
  A host's Receive::at never runs ahead of its Tick clock. Now the cluster runs 500 ms with 2 cut
  off and the pre-vote steps at 2's host clock (consensus:ccb927f).
- CI's consensus_mutants_apply_core/driver: my edits moved the text tools/mutants.sh ("sends before
  durability") and driver_mutants.py (ack-before-turn-barrier) mutate. The code keeps those lines
  verbatim (consensus:e966d22); both `--check`s apply all (17, 45) locally.
- F1 (A1): harness assumptions, not properties: "node 1 is elected" (start order under a 300-600 ms
  disk decides) and "> 50 applied" (pipeline 1 takes no write while the leader persists: at most one
  write per leader persist, a write plus its commit two persists, so ~13 in 12 s at 300-600). Now
  leader-agnostic, a write floor of one per three slowest persists, and a drain after which every
  taken write applies everywhere (consensus:8d34d37); it counts frames a follower refuses (Busy) by
  kind. The arms run as separate commands. Remaining expected cause of late answers: a non-done
  frame (entries, or a commit to learn) heads a link while the follower persists, and the keepalives
  behind it wait (Peers::admit's one input per link). Fix: without follower batching a leased
  Worker holds the first append it cannot step whole in the D15 slot, Accepted, so the link reads on
  (consensus:bf80672; lifecycle table in read-lease.md "The lease step"; mutant lease-hold-off).
- F5: the suite timed out building (48 of 132 targets) on a loaded host: a build-only job warms the
  slot before `campaign verify`.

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

Code: consensus:6157eb9 (append_overlap `reads` arm, CTest consensus_append_overlap_reads; the
leader checkpoints in the `checkpoint` arm), consensus:be052b8 (core.h, worker.h, tests, docs,
mutants: 54, every search text once; tools/mutants.sh --check 17 and driver_mutants.py check 45
still apply). Probe 261214-194951-12a838 at be052b8, read whole (135 lines): read_lease_test every
case ok; lease-cover 20/0, lease-install 16/0, lease-held 6/0, continuation-pack 2/0; append_overlap
all six arms passed (300-600 checkpoint: 0 lapsed of 33623, min 783, delay max 0 of 614, leader
checkpointed; 300-600 reads: 0 of 10000, min 787; 100-200 reads: 0 of 10000, min 877; 0 refused
frames in every arm). lease-slot 5 failures, all the test's setup: "slot, leader" 3's failure rewinds
it to x with a retry at rpc_timeout, and the loop never advanced the clock (y to 3 never resent);
the read's probe rode y's flight, which the harness did not answer; "slot, reads" submitted its
reads while the Worker waited (maintenance due) without retrying. Fixed consensus:2a396f7.
Not checked by the reads arm: reads completing. Most forwarded reads are rejected NotLeader (100-200:
52 taken, 6 ready, 39 rejected; 300-600: 7, 4, 3); the reviewer saw the same with and without
candidates ("not examined", follower-read mechanism). The arm checks B5's property (no link held,
no lapse), not read latency. Probe 261214-201922-b08c6d at 2a396f7, read whole (123 lines):
read_lease_test every case ok; worker_test whole 96369/0 (lease-slot 110/0, lease-cover 20/0,
lease-install 16/0, lease-held 6/0, continuation-pack 2/0); append_overlap six arms passed, 0 lapses.


## Rulings 1-21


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
9. A1's two harness checks replaced in round 2 (consensus:8d34d37) were assumptions, not
   properties; neither replacement loosens what A1 asks (D152):
   - "node 1 is elected" became "the elected node leads throughout". Which node wins the first
     election depends on start order under a 300-600 ms disk (each term record persists before a
     candidate's ballot goes out); A1 asks that the leader's lease never lapse, not node 1's. Round
     2 (384483): the 300-600 arm elected node 2, the 100-200 arm node 1, neither changed leader.
   - "> 50 applied" became "written >= (end - start) / (3 x persist_max)" plus a drain after which
     every write taken commits and applies at every node. With pipeline 1 (Detent's Flow) a leader
     takes no proposal while it persists (Core::takes), so a write's cycle is at least its entry
     persist, a follower's persist and the commit's persist: >= 900 ms at 300-600, at most ~13
     writes in 12 s. 50 was unreachable at main and with any fix (round 1, b01cf7: 8 accepted).
     Floors: 6 at 300-600 (12000 / 1800), 20 at 100-200 (12000 / 600); round 2 took 7 and 32. The
     floor is a liveness guard (a follower may also wait out its own persist, so a cycle can reach
     4 x persist_max), not a throughput claim; the drain check is stronger than the old count for
     completeness (every write, every node).
10. Fix round 2's two rules (consensus:9addf16, read-lease.md "The lease step"):
   - A held append gives way to a later one that covers it (Worker::covers). Dropping the held one
     loses nothing: its lease part was stepped at arrival, its log check is implied by the cover's
     (log matching), its entries and commit are in the cover's, its read probe is the cover's; a
     witness's truncation bound is reported again by the cover (newer). Anything else still Busy.
   - A persisting leader steps an answer whole but for its sends, and Persisted now runs deliver,
     ready_reads and drive before advance_commit. Lease-free hosts never step an answer while
     persisting, so at their Persisted advance_commit has nothing new except a lone voter's own
     batch, whose drive sends nothing (no peers): the reorder changes no lease-free behavior
     beyond sending what drive would have sent a persist later, all durable (entries persisted,
     the durable commit). advance_commit, like every persist, still waits for an idle Core.
11. Round 3 (V5) replaces both round 2 rules with one (read-lease.md, "The lease step"): any frame
   the leased Worker cannot step, for any wait or behind its sender's held frame, takes the lease
   step; done is Accepted, else its sender's slot (empty or covered), else Busy. One slot per
   sender, not one per Worker: frames of different connections never wait on each other.
12. Removed, subsumed by the slot: the whole-but-sends answer step, Worker::fund_commit, the
   Persisted reorder, and the busy guards in receive_answer and acknowledge (main's code again).
   A held answer steps whole once nothing persists, so the commit it allows is funded by its own
   Receive plan, as on main. Cost: the next flight to that peer waits for the persist's end, as
   on main; the lease does not (the anchor is credited at arrival).
13. Kept, the table needs it: `Core::covers` (moved from the Worker, with an answer rule: a
   leader's resend after rpc_timeout draws a second completing answer while the first is held).
14. append_overlap's drain (round 2 harness, Rulings 9) ran 3 x persist_max + 500 ms; 560b53's
   300-600 arm ended with both followers mid-persist (applied 11 of 12). Each of a write's four
   storage stages (leader entry, follower entry, leader commit, follower commit) may first wait
   out a maintenance operation as slow as a persist, which the window ignored. It now runs until
   every node applies the leader's last index, bounded by 8 x persist_max + 1000 ms. The check is
   unchanged (every write taken commits and applies everywhere); only the harness's wait for it
   grows, and it ends as soon as the check can pass (D152: nothing loosened).
15. With leases, D15's held chain steps only when the Worker does not wait (steps_held), and a
   later frame of its link waits behind it: link order. Lease-free D15 is unchanged (its chain
   steps at the next turn, refused or not).
16. A held frame whose whole step is refused for storage (Pressure) is dropped, as if lost on the
   wire: its sender resends after rpc_timeout. Its lease part was stepped at arrival; nothing it
   acknowledged is lost.
17. The V5 order sequences table, code, evidence with no park: I wrote the code after committing
   the table (consensus:0bd4a96) without a separate design-lens check; the lead's whole-mechanism
   re-review covers the table and the code together.
18. The table was wrong (lead: "fix the table first"): read-lease.md said "On Worker storage the
   Core is idle and the maintenance Tick drives as usual", but during a maintenance or checkpoint
   operation the Worker submits that Tick only when nothing is owed. By value (d0132b's trace,
   consensus:7d26569): leader 2 sent nothing from 8687 to 9279 while its maintenance operation ran
   8734-9279 with applied 4 < committed 5 (x's application owed, the Core idle), and its grants at
   9279 carried 386 ms (878 in steady state). Table first (consensus:e527b4d: what a turn steps
   during the operation, by what the Worker owes), then the code (consensus:3a109db): with leases an
   owed application steps during the operation (it needs no storage) and runnable() reports it.
   The class, each row by value: nothing owed (maintenance Tick drives: "slot, maintenance" after
   the application, an append each heartbeat), an application ("slot, maintenance", mutant
   application-waits-maintenance), a persist or completion (busy Core: keepalives, existing
   overlap-leader and "slot, leader"), output not taken (existing "slot, own batch" output check).
   Lease-gated, as Ruling 2: without lease_drift the application waits for the operation's end.
19. leader-answers was the test (prove by value, d0132b's READ_LEASE_TRACE): node 1 stepped a
   Tick at 1720 (lease 2598) and answers at 1730 (lease 2698 = 1720 + 978), then x's Propose and
   Persisted at 1800 with no Tick between: the Persisted's flights left at the Core clock 1730,
   so 82cd67's 2708 = 1730 + 978 is the credit at arrival (uncredited it stays 2698). The harness
   stamps a frame's `sent` at the host clock. A Worker steps a Tick before every Persisted; the
   case now does (consensus:7d26569). The harness's complete_disk keeps stepping Persisted alone:
   changing it would retime every case for a check only this one makes.
20. lease-table's term-mismatch row was the test: its frame (term 1, previous term 2) fails
   valid() (previous_term > term), so no step answers it. A valid mismatch needs entries of an
   earlier term: leader 3 in term 2 over 1..2 of term 1 (consensus:7d26569). The row's third
   kind, below the base, had no check: added (consensus:85553b8), with mutants refusal-late and
   base-refusal-late for the two refusals at arrival (52 mutants now).
21. append_overlap's window was a harness assumption (D152, nothing loosened): the 894 passes were
   all before the leader's first lease (d0132b: at 5886, 2 s after the election, committed 0;
   first commit 6778, lease from 6780 with no lapse after). A lapse needs a lease held, so the
   window runs 10 s from the leader's first lease, at least 2 s after its election, and a new
   check bounds that wait (3 s plus eight of the slowest operations: three storage stages, each
   possibly behind a maintenance operation). Tightened: the leader's lease must age by less than
   three heartbeats at every measured pass (left > l_L - 300), the doc's "anchors age by a
   heartbeat and a round trip, not by a persist"; the lapse check alone let Ruling 18's hole
   through at 300-600 ms (consensus:8d975b0).

# consensus-append-answer-overlap: journal

State: ready for review
Quest: .campaign/detent/quests/consensus-append-answer-overlap.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Session 8 (fix round 5: main's red worker_test, then durability review r4 CHANGES at
consensus:a0a9561, B3/B4/B5; V5: table first, class sweep). Main merged (consensus:7052509, journal
pin 496f8be) into the branch.

Step 1, consensus_worker on main (CI 49439265974, 10 checks, every leg). journal:bef285c makes an
append its batch and one barrier, a data sync (`IO::sync_data_files`), with no manifest: footprint
24 + n bytes and 0 entries (was 24 + n + 336, 1 entry). Every failure is its setup, not the Worker:
- "a failed sync fences the worker", "a fenced worker answers Fenced", "storage failure fences Core
  and Store while output is occupied", "terminal notice survives behind retained output without
  overwrite", "terminal notice drains exactly once and uncertain accounting stays fenced": FaultIO's
  injected barrier failure (`fail_sync`) failed only `sync_directory`, the old append's last
  barrier; the append now syncs data only, so nothing failed. FaultIO now fails a data sync too.
- "the continuation pack is 1191 bytes in 3 entries, not 183 in 0", "validate_configuration funds
  exactly that pack": the pack is three appends at the new footprint, 3 x 24 + 34 + 43 + 34 = 183
  bytes, 0 entries; the check stays exact (183, and 182 refused).
- "control pressure preserves ordinary pack, validated candidate and storage frontier": the arm
  relied on the campaign's three appends taking the control pool's 3 entries; appends take none
  now. Its pool is now exactly the continuation pack (183), which the held campaign fills.
- "partial campaign pack denial leaves recovered follower term unchanged", "partial pack acquisition
  refunds every pre-IO reservation": scarce pools {1359, 100} / {1191, 3} were "the least that funds
  the election" at the old footprint (1359 = the new journal's 168 + 1191). At 183 the pack fits in
  what the election leaves, so the recovered follower campaigns. Probe 261214-195921-748930 (read
  whole): with control = the pack (183), every condition holds from hard 351 = 168 + 183 to ~407,
  none at 1359/1191. The test now derives both from `continuation_pack` (consensus:2a396f7).
Code consensus:773258f (the first three), consensus:2a396f7 (the pools). a46f0e at 773258f: worker
96344 checks, only these 2 failed.

Step 2, the round-5 rules (table below first, then code):
- B3 (test): `--lease-install`'s turns after the install tick at 1000, below the held frame's
  receipt (1020), as R9; held-unstamped (consensus:30c738a's change) joins the mutant list, killed
  by `--lease-install`. Ruling 22 withdrawn.
- B4: while a maintenance operation is out with a cutover owed and the Core idle, a turn steps a
  heartbeat-only Tick (`Core::lease_tick`: the clock and `lease_heartbeat`, nothing of drive), so a
  leased leader sends each peer a keepalive each heartbeat; the capture still persists first.
- B5 (a)+(b): (a) a frame whose full step needs no storage is stepped whole at its lease step, done:
  PreVoteRequest, and ReadIndexRequest/ReadIndexResponse of a term at or below the node's (a later
  term persists); a leader admitting a read while busy sends its probe at the next drive. (b) a
  frame not done takes its sender's slot whatever the kinds: the held one is dropped, a message lost
  on the wire (`Core::replaces` goes). Busy only while not ready or output waits for the host.

Table (V5): every transition of the slot mechanism, expected outcome, the test that checks it by
value; "new" rows are round 5's, fails-without at the round-4 code or the named mutant.

| # | Transition | Expected | Test (by value) |
|---|---|---|---|
| L1-L7 | follower lease step, leader's appends (keepalive, heartbeat with or without a commit to learn, entries, all present, log-check failure, below the base), each persist state | as read-lease.md's follower table (answer min(v, D); done or held) | read_lease_test lease-table (round 4) |
| L8-L13 | leader lease step, answers (keepalive's, early, completing, failure in flight, superseded) | as the leader table (credited; done or held) | read_lease_test leader-answers (round 4) |
| L14 new | follower, ReadIndexResponse of its term, Worker waiting, an append held | stepped whole, done: Ready -> ReadReady once applied (at once here), NotLeader -> Reject at once; the held append stays and steps whole later | worker_test --lease-slot "slot, reads"; mutant reads-held |
| L15 new | leader, ReadIndexRequest of its term while persisting, a completing answer held | stepped whole, done: admitted; its probe goes at the next drive; answered Ready after the persist; the held answer stays | --lease-slot "slot, leader"; mutant reads-held |
| L15b new | leader persisting, a peer with no flight out, a ReadIndexRequest | admitted, nothing sent until the persist ends (the probe would carry the non-durable entry); then the probe goes and the read is answered Ready at the commit it arrived to | read_lease_test leader-answers "read:"; mutant admit-probes-busy |
| L16 new | PreVoteRequest while the Worker waits | answered at once (guard), done | --lease-slot "slot, storage" (refused at once); mutant prevote-held |
| L17 new | ReadIndexResponse of a later term | not done (its step persists the term): held, replacing | --lease-slot "slot, reads" (term 2 after the step) |
| L18 | vote, TimeoutNow, InstallRequest, Gone, PreVoteResponse, VoteResponse, SnapshotResponse, a term not yet durable | not done: held | --lease-slot "slot, link", lease-cover |
| S1 | slot empty, done frame | Accepted, slot empty | round 4 rows |
| S2 | slot empty, frame not done | held, Accepted | round 4 rows |
| S3 | slot holds F, done frame | Accepted, passes F, F stays | round 4 rows ("keepalive behind it") |
| S4a | holds append F, later append of F's term | replaces F | round 4 rows |
| S4b new | holds append F (term 1), append of term 2 | replaces F; stepped whole in term 2 | lease-cover "another term" (was Busy) |
| S4c new | holds append F, TimeoutNow; then an append | TimeoutNow replaces F, the append replaces the TimeoutNow; it never steps (term 1, follower) | --lease-slot "slot, link"; --lease-install (was Busy) |
| S4d new | leader holds a completing success, a failure from its sender | the failure replaces it; stepped whole: rewind, resend | --lease-slot "slot, leader" (was Busy); mutant held-same-kind |
| S4e new | leader holds a failure, a success | the success replaces it; no rewind | --lease-slot "slot, leader" |
| S4f | holds a success, a covering success | replaces | round 4 "slot, leader" |
| S5 | not ready, or output waits for the host | Busy (the host keeps it) | round 4 "slot, own batch" output row |
| S6 | another sender | its own slot | round 4 rows |
| S7 | a turn that can step a frame | the held frame steps whole; Pressure drops it | round 4 rows |
| S8 | crash | held frames lost, as on the wire | round 4 overlap-crash |
| S9 | install (no lease part) | every frame held, any later one replacing | --lease-install |
| S10 B3 | held frame stepped whole after an install, turns ticking below its receipt | the guard runs from its receipt (1020): pre-vote refused at 1119, granted at 1120 | --lease-install at 1000; mutant held-unstamped |
| T1 | maintenance op out, nothing owed | maintenance Tick: drive | "slot, maintenance" |
| T2 | application owed | stepped at once | "slot, maintenance"; application-waits-maintenance |
| T3 | Core busy (persist, completion, capture) | Tick: keepalives each heartbeat | "slot, leader", overlap-leader |
| T4 new | maintenance op out, cutover owed, Core idle | heartbeat step: a keepalive to each peer each heartbeat, no commit or entries, lease held | --lease-slot "slot, cutover"; mutant cutover-no-heartbeat |
| T5 | output not taken | nothing | "slot, own batch" |
| O1 new | append_overlap with each follower reading every 20 ms; checkpoint arm with the leader checkpointing too | A1's checks hold (no lapse, aging < 3 heartbeats, answers on arrival, grants leave a lease, every write applied) | append_overlap `reads`, `checkpoint`; fails without at consensus:a0a9561 |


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

## Next

1. Round 5 evidence at consensus:2a396f7 (Evidence); read each whole; then campaign verify; the (A1 arms and fails-without at
   consensus:a0a9561's core.h/worker.h, A2/A3, 54 mutants, warm build, verify), push, State.

Round 4 (done):

1. Read round 4's jobs whole (grep -a FAIL): A1 four arms pass, the four fails-without fail, A2/A3,
   53 mutants killed, 714398 passes (held-unstamped equivalent), suite fbfa07, F5 main f6215b, CI
   49426991682 (macos-x86_64 groups_budgets in particular). Fix what fails; then State ready for
   review and the lead's whole-mechanism re-review at max.

Older:

1. Read 261214-133859-996444 and the evidence jobs whole (grep -a FAIL); then `campaign verify`
   (after the warm build), push, CI.
2. Green: State ready for review at that head; evidence: A1 append_overlap 300-600 and 100-200 as
   two `--for A1` jobs, and `--fails-without` at .scratch/overlap/without_fix.sh's commit; A2/A3
   read_lease_test all + worker_test --lease-cover/--lease-held/--lease-slot; all 52 mutants of
   read_lease_mutants.py at their cases with `--fails-without --commit SHA`; a build-only job, then
   `campaign verify`; push; CI. State "waiting on jobs <ids>".
3. The lead launches the whole-mechanism re-review at max effort.

## Decisions

- Round 4 (D219, lead 2026-12-14): B1 a compacted keepalive is done (`entries.empty()`); B2 option
  (a), the newest same-term append takes the per-sender slot, covering or not; read-lease.md states
  the property for checkpoints as well as persists; B3 kill or retire the clock mutants by value;
  F5 attribute the macOS abort.

## Blocked on

Nothing.

## Evidence

Round 1 (consensus:37bd30b) is red (durability review F1-F5). Round 2 (bf80672): 384483 failed
(A1 both arms; read_lease_test all ok), 54cec4 (mutant lease-hold-off) failed the same lines.
df556a (slot warm-up build at bf80672) queued: cancelling it was refused by the permission
classifier; it only warms the slot. Round 3 trace, pending: 261214-105005-61c9a6 (consensus:158e7d5,
append_overlap 300 600 with a 3 s trace). Fix head consensus:9addf16 probe, pending:
261214-110548-d824c0 (read_lease_test all, worker_test --lease-cover and --lease-held,
append_overlap 300-600 and 100-200 each its own run). Every mutant point applies at 9addf16 (37 of
read_lease_mutants.py; tools/mutants.sh --check 17, driver_mutants.py check 45). d824c0 failed: every case
of read_lease_test and both worker modes pass, but append_overlap fenced its leaders ("persistence
lacks preowned reservation"): an answer stepped whole during a persist allowed a commit at
Persisted that no permit funded (the answer's own Receive plan never ran). Fixed at
consensus:9fb8f11 (Worker::fund_commit; mutant commit-unfunded). Probe, pending:
261214-113106-560b53 (the same set, 300-600 with a 3 s trace).

Round 3 sweep (consensus:117829a): 82cd67 failed lease-table, leader-answers (both the test,
Doing) and append_overlap 300-600 (894 passes lapsed); 100-200 passed; worker modes 9/6/50 checks,
0 failures. Diagnosis probe, pending: 261214-130806-d0132b at consensus:7d26569 (the test fixes and
lapse tracing; no code change), cited here so a later head keeps it.
d0132b failed only append_overlap 300-600 (Doing; Rulings 18, 21). Fix probe, pending:
261214-132144-2cde80 at consensus:8d975b0.
2cde80 passed all but 3 lease-slot checks (the test, Doing). Probe 261214-133859-996444 at
consensus:1ce81f2 passed (read whole, 25 lines): worker_test lease-slot 59/0, lease-cover 9/0,
lease-held 6/0; read_lease_test every case ok. Every evidence job below runs after it.

Round 3 evidence at consensus:1ce81f2 (pushed; CI run 49400306509), each job after probe
261214-133859-996444 (skipped if it fails):
- A1: append_overlap 300 600 261214-133944-42e125, 100 200 261214-133949-173de6; without
  the fix (core.h, worker.h at main, consensus:679e8eb on 1ce81f2), each must fail: 300 600
  261214-133947-d2ca9f, 100 200 261214-133951-8853f1.
- A2/A3: read_lease_test all, worker_test --lease-cover/--lease-held/--lease-slot
  261214-133953-c0f242.
- Warm build of the whole tree at 1ce81f2, for the suite: 261214-133955-6c9368 (after the five
  above); then `campaign verify`.
- Mutants (read_lease_mutants.py, each its plain case with --fails-without, slot
  detent-consensus-append-answer-overlap-mutants; ack-stepped and ack-batch for A2, the rest A3):
  anchor-at-arrival 261214-133958-d82504, duplicate-recorded 261214-134001-a13e4e,
  keepalive-commit-zero 261214-134005-bbf41b, deadline-after-frame 261214-134008-88bf0b,
  start-guard-dropped 261214-134011-5a34b1, frame-at-stale-tick 261214-134014-3200aa,
  earlier-tick-dropped 261214-134018-8558e6, leaving-unguarded 261214-134020-57e0ca,
  timeout-now-unguarded 261214-134024-2db77c, timeout-now-at-lease-end 261214-134027-d78275,
  trailing-counted 261214-134030-619325, leader-outside-counted 261214-134033-50f99a,
  abort-keeps-leading 261214-134036-d1bd02, gone-clears-guard 261214-134039-3acafd, token-alone
  261214-134042-f69197, undominated-dropped 261214-134045-2de14a, lone-early 261214-134048-9cf2a5,
  void-records-early 261214-134052-3a777c, void-credits-early 261214-134055-e9d912, lone-unguarded
  261214-134058-8b1f42, held-unstamped 261214-134101-2404b6, stamped-without-lease
  261214-134104-21552d, ack-stepped 261214-134107-7de311, ack-batch 261214-134110-8aed80,
  grant-unstepped 261214-134114-f69677, keepalive-witness-bound 261214-134118-d3917e,
  busy-no-keepalive 261214-134121-85f409, busy-no-credit 261214-134124-c1c611, completing-done
  261214-134126-6bd425, superseded-progress-done 261214-134129-c31a39, commit-done
  261214-134132-d11d23, entries-done 261214-134135-428440, partial-done 261214-134138-0b55df,
  base-refusal-late 261214-134141-74bfdb, refusal-late 261214-134144-08ee81, cover-commit
  261214-134146-1adc16, cover-probe 261214-134149-e8cf27, answer-cover-off 261214-134152-a108cc,
  answer-cover-any 261214-134155-d5ab82, busy-no-deadline 261214-134158-fb7843,
  flight-no-keepalive 261214-134200-99f510, worker-no-lease-step 261214-134203-156ab5,
  lease-step-busy-only 261214-134207-005e6a, held-passed 261214-134210-fd61ec, done-held
  261214-134212-224acd, lease-hold-off 261214-134216-421cb4, hold-busy-only 261214-134218-f07e41,
  held-while-waiting 261214-134222-db8d4d, application-waits-maintenance 261214-134225-f64b20,
  held-uncovered 261214-134229-ed7ffd, held-any 261214-134233-06555e, driver-serves-leases
  261214-134237-50845c

Round 4 evidence at consensus:a0a9561 (pushed; CI run 49426991682), each after probe
261214-160423-d0c73c (passed):
- A1: append_overlap 300 600 261214-161005-b2acfd, 100 200 261214-161007-6296ac, 300 600 checkpoint
  261214-161009-2fb96c, 100 200 checkpoint 261214-161010-6470e7. Without the fix, each
  must fail: core.h and worker.h at main (consensus:96c369c on a0a9561) 300 600
  261214-161013-2143e9, 100 200 261214-161014-bff3ce; without round 4's B1/B2
  (core.h and worker.h at 1ce81f2, consensus:4560569 on a0a9561) 300 600 checkpoint
  261214-161017-98219b, 100 200 checkpoint 261214-161018-5b1548.
- A2/A3: read_lease_test all, worker_test --lease-cover/--lease-held/--lease-slot/--lease-install
  261214-161020-1f9a43.
- A5: warm build 261214-161318-645e17, then `campaign verify` suite 261214-161320-fbfa07; TSan and
  the platforms in CI 49426991682.
- B3: retired held-unstamped's equivalence, --lease-install and --lease-held at its mutant
  (consensus:30c738a) must pass: 261214-161310-714398.
- F5: groups_budgets 30 runs at a0a9561 261214-160826-0a4ac9, at main a02f17e 261214-160832-f6215b.
- Mutants (read_lease_mutants.py, 53, each its plain case with --fails-without, slot
  detent-consensus-append-answer-overlap-mutants; ack-stepped and ack-batch for A2, the rest A3):
  anchor-at-arrival 261214-161022-7639c2, duplicate-recorded 261214-161025-aa9c7f,
  keepalive-commit-zero 261214-161027-78a4a4, deadline-after-frame 261214-161029-b3cee3,
  start-guard-dropped 261214-161031-899900, frame-at-stale-tick 261214-161033-7d28c7,
  step-at-stale-tick 261214-161036-b7a942, earlier-tick-dropped 261214-161038-ae856a,
  leaving-unguarded 261214-161040-1fc173, timeout-now-unguarded 261214-161042-7ec30d,
  timeout-now-at-lease-end 261214-161045-b829be, trailing-counted 261214-161047-3e16df,
  leader-outside-counted 261214-161050-9e00f2, abort-keeps-leading 261214-161052-a1d7cb,
  gone-clears-guard 261214-161054-d50258, token-alone 261214-161057-8d057d, undominated-dropped
  261214-161059-281d57, lone-early 261214-161102-f07739, void-records-early 261214-161105-ea17d2,
  void-credits-early 261214-161107-beb941, lone-unguarded 261214-161110-425325,
  stamped-without-lease 261214-161113-61e069, ack-stepped 261214-161116-3b8fa2, ack-batch
  261214-161118-dc23f3, grant-unstepped 261214-161121-90584d, keepalive-witness-bound
  261214-161123-962d8b, busy-no-keepalive 261214-161126-37289b, busy-no-credit
  261214-161129-997ada, completing-done 261214-161132-8c5206, superseded-progress-done
  261214-161134-678d7a, commit-done 261214-161137-8baa64, entries-done 261214-161140-0098ef,
  partial-done 261214-161142-408d69, base-refusal-late 261214-161146-1c04df, refusal-late
  261214-161150-bb8e6a, compacted-keepalive-held 261214-161154-27ae2f, append-replaces-covering
  261214-161158-923106, append-replaces-any-term 261214-161202-231abb, answer-cover-off
  261214-161206-89efd1, answer-cover-any 261214-161210-60a5f4, busy-no-deadline
  261214-161214-c6321d, flight-no-keepalive 261214-161217-2e4a2b, worker-no-lease-step
  261214-161221-046867, lease-step-busy-only 261214-161226-bfd312, held-passed
  261214-161230-438b4b, done-held 261214-161234-5ee2d6, lease-hold-off 261214-161238-41939f,
  hold-busy-only 261214-161241-26bd8f, held-while-waiting 261214-161245-2c36ef,
  application-waits-maintenance 261214-161249-ff1234, held-uncovered 261214-161253-254eda,
  held-any 261214-161256-f7ce18, driver-serves-leases 261214-161300-1f53ac.
  Read so far: F5 at a0a9561 0a4ac9 passed 30 of 30 budgets runs (macOS arm64); mutant
  anchor-at-arrival 7639c2 failed (killed). The rest queued behind the suite fbfa07 (running).
  The 1ce81f2 mutant jobs still queued (lease-hold-off 421cb4 and six more) are the previous
  round's, kept as named fails-without jobs.

| Criterion | Evidence |
|---|---|
| A1 | pending round 2 |
| A2 | pending round 2 |
| A3 | pending round 2 |
| A4 | [artifact] consensus `docs/mechanisms/read-lease.md` "The lease step" (bbdafb4, held slot bf80672); append-pacing.md pointer |
| A5 | pending round 2 |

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
22. (Withdrawn in round 5: the reviewer's R9 kills it with turns ticking below the receipt;
   `--lease-install` now does.) held-unstamped is equivalent under the host contract (Receive::at never runs ahead of the
   Tick clock), so it is retired: a held frame's `at` moves the clock only if its lease step did not
   (core.h: an install in progress), and the Core leaves an install only at InstallActivated, which
   the Worker steps after a Tick at the turn's time, at or after every receipt it was handed. By
   value: `--lease-install` holds appends through an install and the guard runs from the held
   one's receipt; its job at the mutant passes.
23. B2's class (a held frame waits out a long wait and its link's next non-done frame is refused),
   by state: own batch, commit, maintenance, checkpoint preparing, checkpoint captured, install;
   one `--lease-slot`/`--lease-install` row each. What still waits behind a held append: a frame
   of another term or kind from its sender (a TimeoutNow, an InstallRequest, a vote): none has a
   lease part answered at once, and a TimeoutNow ends the term's leases. With pipeline > 1 a later
   flight replacing a held one fails its log check and the leader rewinds (a refusal, then a
   resend): throughput while the Worker waits, never safety; Detent runs pipeline 1.
24. N4 (Peers::admit ends its pass at a Busy frame) is in peers.h, outside the file set: read-lease.md
   now says so; after B1 and B2 a leader's frames to a follower are Busy only behind another kind.
25. Round 5 (B5): the newest non-done frame of a sender replaces its held one whatever the kinds
   (D219's same-term rule goes). Dropping a never-stepped frame is a message lost on the wire; the
   doc's cost table names each sender's recovery (a dropped TimeoutNow aborts the transfer, the
   leader steps down). Read frames and pre-votes are stepped whole at their lease step (no storage),
   so they never displace and are never displaced. Busy only while not ready or output waits.
26. B4: `Core::lease_tick` (named so, not `heartbeat`, beside `lease_heartbeat`) is a Tick's clock and
   a busy-shaped keepalive step: no drive, no CheckQuorum, no commit; the capture persists first.
27. A leader admitting a read at a lease step sends no probe while it persists (`!busy()` guard in
   admit_read): replicate sends up to last_index(), which includes the persisting batch.

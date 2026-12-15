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


(Sessions 1-7 and rulings 1-21: .campaign/detent/journal-history/consensus-append-answer-overlap.md on main.)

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

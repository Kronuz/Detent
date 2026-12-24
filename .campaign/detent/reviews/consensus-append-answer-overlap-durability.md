# consensus-append-answer-overlap review: durability

Commit: consensus:c27a248 (c27a248c61d9ef458548756f2405e8f4aa1bfc21, main merged into 2a396f7, tree 1accabc0 as 2a396f7's)
Verdict: CHANGES
Date: 2026-12-15

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Round 5: the closure review of the lease-step table (decision msg-1254, journal rulings 25-26) and of
round 4's B3, B4 and B5. This file replaces the round-4 review (consensus:a0a9561, CHANGES), as the
lead asked. I ran as the lead's subagent, not as a session titled
`detent · reviewer consensus-append-answer-overlap durability`.

## Closure

### 1. The table

The table is read-lease.md "The lease step" (lines 141-288 at c27a248) and the journal's V5 rows
L1-L18, S1-S10, T1-T5 and O1. The follower table (lines 207-221) and the leader table (lines
230-241) name all 13 `Message` kinds (types.h:208). Rules 1-4 (lines 155-163) and rows S1-S10 name
the slot's transitions by kind, sender and held state: S4d and S4e cover success and failure in
either order, S8 a crash, S9 and S10 an install. The persist-state table and T1-T5 name the Worker's
storage states. Each row has one owner: the Core's `lease_step` for a frame's lease part, the
Worker's `hold`, `submit_held` and `turn` for the slot. The invariant is the decision's.

One row is wrong, and it is B6 (blocking). S7 says a held frame steps whole at "a turn that can
step a frame" (rule 4, read-lease.md:162). The code checks the slot last in `turn()`
(worker.h:701). Before that, a turn with no operation out and checkpoint preparation or a source read
runnable issues the next maintenance operation (worker.h:691-700), and the slot then waits for that
operation as well. R19 and R22 show this branch is the only one that ever takes a turn whose Worker
could step the slot. Over a checkpoint's dozen operations, the slot is never stepped.

With that fixed, a slot still waits as long as the Worker waits (`waits()`, worker.h:1332-1335). The
Worker waits through back-to-back persists, maintenance owed, and the captured persistence from the
cutover through publication. This is main's own rule for refusing a frame, and T1-T3 table it. But the
invariant's "nothing is held past one storage operation" overstates it: the bound is the Worker's
first turn that does not wait, which under steady writes is several operations.

### 2. Rows, tests and sites

The suite passes at c27a248: 210 of 210 (261215-003351-9ee04d). Every row the journal tables has a
by-value test, and each mutant it names fails that test at 2a396f7 (261214-203942-38d744 through
261214-204043-639561, 19 jobs). The A1 fails-without jobs fail as required: 261214-203729-39edcd
and 261214-203732-e0a05c with core.h and worker.h at main (10,000 and 269 passes lapsed);
261214-203736-cb7bf6, 261214-203740-3cd25d and 261214-203742-236e0b with round 4's code (the
leader's lease ages 548 ms, past three heartbeats, and a grant leaves a follower's lease 33,620 ms
expired; 4,213 and 7,715 passes lapsed).

My R11 crash model at c27a248 uses the any-kind slot rule over 200 seeds of 20 s each, with crashes,
1-5 s storage stalls and reordering. Every seed converges and applies a final write everywhere, with
0 failures and 0 refusals, at pipeline 1 (261215-004341-958d6f) and 4 (261215-004342-16f88e). Its
oracle has teeth: the ack-stepped mutant fails it 55 times (261215-004343-91173e).

S7 alone has no test across a multi-operation checkpoint. The A1 checkpoint arm passes at c27a248
because it checks leases, grants and keepalive answers, not how long a slot stays occupied or
whether the commit advances.

### 3. The round-5 diff, then B3, B4 and B5

Every change in a0a9561..2a396f7 has its row and test:

1. `Core::replaces` is gone, and `hold` replaces whatever the kinds (worker.h:743-764): S4b-S4f.
2. Busy only when not ready or output waits (worker.h:926-927): S5.
3. The storage-free branch steps pre-votes and read frames of a term at or below the node's
   (core.h:367): L15b-L17.
4. `Core::lease_tick` runs while a cutover is owed (core.h:374-381, worker.h:608): T4.
5. `admit_read` sends no probe while busy (core.h:1270): L15b.

The diff does not touch the turn order behind B6. That order dates from consensus:117829a
("Hold every frame a leased Worker cannot step, one per sender"), so earlier rounds' reviews missed
it, mine included.

- B3 closed. R9 (261215-004332-72a5ed): an append arrives at 1,020 ms and is held through an
  install while the activation's turns tick at 1,000 ms. A pre-vote at 1,119 ms is refused; one at
  1,120 ms is granted.
- B4 closed. R10b (72a5ed), with the leader checkpointing. At 300-600 ms the lease is at least
  783 ms, 0 of 33,623 passes lapse and grants leave at least 710 ms. At 100-200 ms the lease is at
  least 799 ms, 0 of 17,917 passes lapse and grants leave at least 675 ms. The leader's lease never
  falls three heartbeats below its bound (0 LEADER lines), no grant leaves a follower unleased
  (0 GRANT lines), and no Worker refuses a frame.
- B5 closed for the link and the lease. For B5a, R15 (72a5ed) has each follower read every 20 ms:
  0 passes lapse in all four arms (300-600 and 100-200 ms, with and without checkpoints), and no
  Worker refuses a frame. For B5b, R16 (261215-004339-e0fc93) has the leader checkpointing: no node
  refuses a frame, and the leader replaces 36 frames in its slots. R11 with round 4's rule emulated
  refuses 1,878 frames, holding a link up to 4,988 ms (261215-010709-495da1); with c27a248's rule it
  refuses none.

## Evidence I relied on

- Suite 261215-003351-9ee04d at c27a248: 210 of 210 tests.
- A1 at 2a396f7, the same tree: 261214-203710-1278d8, 261214-203713-56be80, 261214-203716-16c47b,
  261214-203719-9777b7, 261214-203722-0a6883 and 261214-203725-55d4b5. A2 and A3:
  261214-203744-f99baf. The fails-without and mutant jobs are listed in section 2.

These establish the rows' tests and A1's lease bounds. They do not cover B6: no check bounds a
slot's age or the commit's progress.

## What I checked myself

The scripts are in `.scratch/detent/review-consensus-append-answer-overlap-durability-r5/`, and its
`jobs.txt` lists every job:

- `run_system.sh` runs R9, R10b and R15 (261215-004332-72a5ed).
- `run_trace.sh` runs the R12/R16 traces: 261215-004339-e0fc93, and with reads
  261215-004340-76a0ee.
- `run_core.sh` runs the R11 crash model: 958d6f, 16f88e and the mutant 91173e. With
  `R11_RULE=any` it counts drops by kind (261215-010707-ea21d5); `R11_RULE=d219` emulates round 4's
  rule (495da1).
- `run_held_age.sh` (R17) measures each slot's age when it steps: 261215-004644-07c0f8. It ran with
  `R19_FIX=held-first` as 261215-013548-fe8ca9 and with `R19_FIX=held-top` as
  261215-020043-219ad7.
- `run_commit_stall.sh` (R18) measures the leader's commit stalls and each follower's log stalls:
  261215-005725-b42f54. Core and worker at main (consensus:bcf5bfc) lose leadership and leases in
  the same arms (261215-010225-bc1805), so main gives no clean baseline. The same script, with its
  options, also ran:
  - R19 (`R19_FIX=held-first`): the slot is checked before preparation (261215-013530-f4a540), and
    with reads (261215-014046-204781).
  - R21: arrivals the Worker could step whole but its sender's slot is occupied
    (261215-015325-9d5b6e).
  - R22 (`R19_FIX=held-top`): the slot is checked first in every turn (261215-020041-bbb7ba).
- `run_held_why.sh` (R20) charges a slot's occupied time to the turn branch that keeps it:
  261215-014552-3655ab, and with `R19_FIX=held-first` 261215-014554-5c2b56.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| B6 | yes | defect | **A held frame waits out checkpoint preparation, so a slot stays occupied through a whole checkpoint. Row S7 is wrong, and the invariant's "nothing is held past one storage operation" overstates what the Worker keeps (section 1).** The finding is inside the class. Leases and grants hold, because each frame's lease part is stepped at arrival, but replication stalls: the leader's commit freezes through its own checkpoint, and each follower's log through its own. | R16 e0fc93 (300-600 ms, checkpoints): the leader holds node 1's answer from 6,710 ms and node 3's from 6,808 ms, and steps both at 19,128 ms, when its checkpoint (6,782-19,127 ms) ends. Its commit stays at 2 from 6,781 to 19,982 ms while both followers have matched 14, and each append resends from index 3. R17 07c0f8: slots reach 13,427 ms at the leader and 7,186 ms at followers (300-600), and 4,361 ms at the leader (100-200). R18 b42f54: the leader's commit stalls 13,094 ms during its checkpoint (300-600) and 4,326 ms (100-200). R19 (f4a540, fe8ca9) checks the slot before preparation and R22 (bbb7ba, 219ad7) checks it first in every turn; both give identical results. The stall falls to 8,195 and 3,042 ms, and slots to at most 5,855 ms. R20 (3655ab, 5c2b56) charges the rest to turns where the Worker waits: its own back-to-back persists, maintenance IO with the Core busy, and the captured phase. That phase (checkpoint phases 11-16) is 9.6 s of the leader's 34.1 s with a slot occupied. Without checkpoints, 12 of 21 leader slots still outlive one slowest operation (max 1,246 ms, R17). R21 9d5b6e: only 25 of 1,672 arrivals could have stepped whole but met their sender's slot. | 1. Check the slot before preparation and source maintenance (worker.h:701 above :691; R19). Fails-without: a `--lease-slot` row where a leased leader's checkpoint preparation takes two operations and a follower's completing answer is held during the first. The answer steps, and the commit advances, before the second operation is issued. 2. In S7, the Worker-owes table and the decision's invariant, state the bound the Worker keeps: a slot steps at the Worker's first turn that does not wait, so it waits out back-to-back operations and a checkpoint's captured persistence. Have the A1 checkpoint arm check the leader's commit stall during its checkpoint (R18's measure) against that bound. It is 13.1 s at c27a248 and 8.2 s after fix 1. A tighter bound needs a scheduling change: the slot steps at each completion, before the Core takes its staged batch. Not measured. |
| B3 | no | gap | Closed: a frame held through an install refuses a pre-vote until an election timeout after its own receipt. | R9 72a5ed; S10 and the held-unstamped mutant (9f21d6) | - |
| B4 | no | defect | Closed: a checkpointing leader keeps its keepalives through the cutover (`lease_tick`). | R10b 72a5ed; R16 e0fc93; A1 16c47b and 9777b7; fails-without cb7bf6 | - |
| B5 | no | defect | Closed for both cases: the leader's checkpoints (B5b) and follower reads (B5a). No Worker refuses a frame in any arm. | R15 72a5ed; R16 e0fc93; R11 958d6f and 16f88e against 495da1 | - |
| N1 | no | nit | Still stands: a lease step answers only an rpc's first answer (`record_answer`, core.h:1357, 1394), so a duplicate gets none. Liveness only. | reading | Optional. |
| N3 | no | nit | Still stands: a held frame's full step sends again a refusal its lease step already sent (core.h:1372). The leader ignores the duplicate. | reading | Optional. |
| N4 | no | nit | Still stands, but narrower: on Busy, Peers::admit returns without advancing (peers.h:252-253), so one refused frame stops every connection. Busy now comes only from a Worker that is not ready or whose output waits; no arm refused a frame. | reading; 72a5ed | Outside the file set (ruling 24). |
| N6 | no | nit | Still stands, for every kind now: an older frame, reordered or from a second connection, replaces a newer held one (worker.h:748). Its lease part was stepped, so this is a lost message. | reading | Optional: keep the higher rpc of one start. |
| N7 | no | nit | Still stands: a witness's keepalive that changes its truncation bound is not done (read-lease.md:223), so it takes a held flight's slot each heartbeat. Liveness only; Detent runs no witnesses. | reading | Optional. |
| N8 | no | nit | Owner's call. Under the any-kind rule, a later not-done append replaces a held TimeoutNow. The transfer aborts, and with a TimeoutNow out the leader steps down (read-lease.md:178). Under round 4's rule the TimeoutNow was refused instead, holding the link; it was not lost. Cost not measured. | reading | Options: keep it as tabled; or let a TimeoutNow keep its slot against a later append of its term. |
| N9 | no | nit | The drop table (read-lease.md:173-179) omits kinds the tables hold: SnapshotResponse, InstallRequestResponse, VoteRequest, and read frames of a later term. Their recoveries exist (the snapshot timeout, core.h:1896; the install retry; the election timeout; a read's expiry, core.h:1440-1443). Lines 220 and 240 also swap InstallRequest and InstallRequestResponse: a follower sends InstallRequest and the leader answers it (core.h:1577-1582). | reading | Add the four rows; swap the two names. |
| N10 | no | nit | The any-kind rule's cost in the crash model. At c27a248 the slots drop 2,805 AppendRequest, 1,523 PreVoteResponse, 601 VoteRequest, 98 AppendResponse and 82 VoteResponse frames, giving 1,552 terms and 1,655 writes acknowledged. Round 4's rule over the same 200 seeds gives 1,403 terms and 1,769 writes, but refuses 1,878 frames for up to 4,988 ms. One run each; not significance-tested. | R11 ea21d5 against 495da1 | None; the decision chose this. |
| N11 | no | gap | Outside the class; a new quest's. Follower reads mostly fail under steady writes. 4 of 7 are ready at 300-600 ms, 6 of 52 at 100-200 ms, and 0 of 233 and 0 of 179 with checkpoints. The rest end NotLeader, or Busy at the leader's read limit (core.h:1262). Read frames are done at the lease step, so no slot drops them. A read is confirmed only by probe acknowledgments (core.h:2066), which ride held answers (`credit_answer` leaves them undone, core.h:1748), and `ready_reads` returns while busy (core.h:2057). B6's fix 1 recovers only 2 of 138 (204781, bbb7ba), and round 4 had 0 of 9 ready. | A1 0a6883 and 55d4b5; R15 72a5ed; R19 204781; R22 bbb7ba; round 4's fe1820 | A quest of its own: follower ReadIndex availability under slow storage. |
| N12 | no | nit | The journal's Evidence section is stale ("A1 \| pending round 2"), and it lists no round-5 jobs. | journal | Update it. |
| N13 | no | nit | For the design lens: keepalives tick through two entry points, the busy branch of `Core::step(Tick)` and `Core::lease_tick` (core.h:374-381). Both call `lease_heartbeat`. The decision says "on `Core::lease_tick` whatever the Core's storage state". The behavior holds; the shape or the wording should match. | reading | One entry point, or reword the decision. |

N5 from round 4 is closed: line 220 now says a frame of a term not yet durable is "held, replacing
the held one", which is what the code does.

## Not run

- Sanitizers and the Linux matrix: CI's.
- Detent end to end. Detent sets no `lease_drift` (src/detent_authority/service_runtime.cc:952 sets
  `async_storage` only), so the slot is off there, and B6 does not reach Detent today.
- Witnesses, D15 follower batching with leases, membership changes with frames held, Peers::admit
  itself, and Pressure under a full log. No arm I ran refused a frame of any kind.
- B6's fixes as a whole: R19 and R22 are print-and-move probes, not the fix. Nor the tighter
  scheduling bound.
- The root cause of follower-read failures (N11).

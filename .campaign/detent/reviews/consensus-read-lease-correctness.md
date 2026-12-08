# consensus-read-lease review: correctness

Commit: consensus:618109c (618109c5b5223873e916ae487848d17bf6e1c2f8)
Verdict: CHANGES
Date: 2026-12-07

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Scope: the lead's four questions: (1) can a member serve a leased read after a later-term leader
could be elected; (2) do R1-R3 hold on every path, abort and reopen included; (3) do the tests
check values, and is each of the 19 A2 mutants killed for the right reason; (4) the wire cost and
codec bounds. The design review (consensus-read-lease-design.md: D1, D2, N1-N4) is not repeated
here. Its pointer "See C3" is settled by C3 below.

## Evidence I relied on

Every log below was read whole, with a grep for FAIL.

- A3 261207-220845-50dc77 and A2 261207-220846-061bba ran at consensus:fb48238, because the
  618109c jobs (17695b, 36ddb0) were cancelled when the fix round was submitted. They still count
  here: `git diff 618109c fb48238` is empty for core.h, worker.h, transport/ and
  simulation_test.cc. A3 passed every case. A2 passed with 0 FAIL lines: 200 x 10000 steps;
  leases 100 seeds x 10000 steps; 1,117,285 leased node-steps checked; 41 transfers, 849
  restarts, 5,960 reopens, 205 committed memberships and 4,890 LeaderGone. Liveness also passed.
- Suite 261207-220851-1dfa08 at fb48238 passed 203 of 203. Suite 261207-175002-2541ba at 618109c
  was interrupted (void).
- Mutants: 17 of 19 were killed, each by the check that names its rule:
  - anchor-at-arrival (f18b21) and duplicate-recorded (bee1d5): grants values, 1308 and 1298
    against 1114.
  - keepalive-commit-zero (949244): the simulation's write oracle, "misses write 4 acknowledged
    ... before its anchor".
  - timeout-now-unguarded (9a06c8): abort, "TimeoutNow leaves only once ... E - d after its newest
    granted anchor".
  - timeout-now-at-lease-end (8c59f1): transfer-wait, the term oracle.
  - trailing-counted (1f0611): "2 grants nothing below its term's first entry".
  - leader-outside-counted (467db7): membership.
  - abort-keeps-leading (87a709): abort, an abort after the TimeoutNow left steps the leader down.
  - gone-clears-guard (4c663c): drops, Gone and LeaderGone keep the guard.
  - token-alone (c6c753): identity.
  - lone-early (3a6a74): lone.
  - void-records-early (e0f127) and void-credits-early (d87b36): unconfirmed, anchor 2520 against
    commit 2530.
  - At the new head: start-guard-dropped (221036-275165), frame-at-stale-tick (221040-e8e80f),
    earlier-tick-dropped (221044-2a312f) and leaving-unguarded (221048-2eec9c), each in guards on
    its own check.
- Two mutants survived: undominated-dropped (C4) and deadline-after-frame (C5).
- Probe 261207-165410-67691e (consensus:4628fac), as the design review read it.

## What I checked myself

Scripts are in `.scratch/detent/review-consensus-read-lease-correctness/` in the home checkout.
Each one is a probe.sh that applies a patch.py to a fresh checkout, then builds and runs one case.
The probes run at 618109c:

| Job | Script | Result |
| --- | --- | --- |
| 261207-183439-58a207 | probe2.sh / patch2.py (read_lease_test review-lone-restart) | FAIL: node 2 restarts as the lone voter of {2} and is elected in term 2 at 1806, while node 1 still holds a term-1 lease until 2698. Node 1 then "answers at 2 without write 5" (C1). |
| 261207-221050-505815 | probe.sh / patch.py (worker_test --review-lease-held) | Unbatched: the pre-vote stamped 550 is refused. Batched: it is granted (C2). The same file's review-lone-restart variant, a restart after the removal commits, is ok: node 1 is Void by then. |
| 261207-221053-b0ad5f | probe_at0_r2.sh / patch_at0_r2.py (read_lease_test review-at-zero-same) | With lease_drift 0, a Tick at 1650 after an unstamped frame gives 2 heartbeats and a next deadline of 1750. After a frame stamped 1700 it gives 0 heartbeats and a next deadline of 1520 (C3). |
| 261207-181555-2058a3 | probe_at0.sh (the previous reviewer's) | FAIL, but the probe is ill-posed: the heartbeat was not due at Tick 1500 with or without a stamp. b0ad5f replaces it. |

What I read, against the questions:

- Q1, clock: `now_` only rises (Tick and Receive both take the max).
  - The leader's send time `s` and the follower's answer time `a` are clock readings taken no later
    than the real send. A late reading only moves an anchor earlier.
  - Grants and credits are matched by (start, rpc). Only the first answer to an rpc joins the
    ring, and a leader credits only flights still in flight.
  - The bound arithmetic holds: the follower's end is at most `real(s_q) + l_L / (1 - rho)`.
  - The defects are C1 and C2. The `driven_` deadline rule is untested (C5).
- Q2, rules R1-R3:
  - R1 and R2 hold: `leader_lease()` and `recording()` both require `reads_at_commit()`.
  - R3 holds: every grant raises `timeout_after_`, during Void the grant is 0, and `lead()`
    resets the wait.
  - A reopen as leader sets the wait from its Start, which assumes a Tick came first (N2 below).
  - The transfer is only cleared at core.h:755, 1734 and 1818, so an abort after a TimeoutNow
    always steps the leader down.
- Q3, tests: the cases check values (ends, indices, roles, refused or granted). Two mutants are
  not killed (C4, C5).
- Q4, wire:
  - Each append carries 32 B (`start`, `echo`, `remaining`, `index`) and each answer carries 8 B
    (`start`) (codec.h:103-107, 119).
  - The bound grows from 76 to 108.
  - codec_test round-trips the values and checks the largest frame's size. It builds with
    `-UNDEBUG`, so its asserts run.
  - Trailing bytes are refused (codec.h:284).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| C1 | yes | defect | A restarted lone voter elects itself without its start guard, so a later-term leader exists while an earlier leader is still leased. X5 makes the election due at once (`election_deadline_ = now_`, core.h:823). `drive()` then calls `campaign()` with `quorum() == 1` (core.h:1717), which never consults `heard_from_leader()`. Example: leader 1 of {1, 2} removes itself, so membership {2} is in force and 1's lease rests on 2's anchor alone. Node 2 restarts before 1 learns of the commit and leads term 2 at once, while 1 serves stale reads for up to `l_L`. The simulation never reaches this. | 261207-183439-58a207 | With a lease, a lone voter's X5 election waits for its guard: `election_deadline_ = now_ + election_min`, or the quorum-1 campaign requires `!heard_from_leader()`. Without leases nothing changes. Add review-lone-restart (patch2.py) as a read_lease case, plus a mutant that restores the immediate election. |
| C2 | yes | defect | The Worker's held appends lose `Receive::at`. `hold()` keeps only the AppendRequest (worker.h:745), and `submit_held()` builds `Receive merged{held_peer_, ..., {}}` with `at` 0 (worker.h:751). It steps before the turn's Tick (worker.h:693). So a held append steps at the Core's last clock, possibly before the leader sent it, and the vote guard ends early. The margin is d = 2 ms. This applies to any host that sets `follower_batch_*`. | 261207-221050-505815 | Keep the largest `at` of the held Receives and set it on `merged`. Add `--review-lease-held` (patch.py) as a worker_test case, plus a mutant that drops it. |
| C3 | yes | defect | With lease_drift 0, `Receive::at` still moves the clock (core.h:1360). Ticks earlier than it are then dropped (core.h:834), and `next_deadline()` filters deadlines at `now_`, so a frame's time hides them (core.h:396). `PeerOptions::clock` stamps whatever the lease_drift (peers.h:731). This breaks the Outcome's "with lease_drift 0 nothing changes", and it settles the design review's N4. | 261207-221053-b0ad5f | Pick one: (a) step at `max(now_, at)` only with a lease (`if (held_)`). This is the smallest change and keeps lease_drift 0 identical to main. (b) Apply the lease clock rule (earlier Ticks drive, `driven_`) whatever the lease_drift, and say so in the Outcome. I recommend (a). Add review-at-zero-same (patch_at0_r2.py) as a case. |
| C4 | yes | gap | The required L6 mutant undominated-dropped survives: staircase is ok at the mutant consensus:518a4ff. The case only adds grants with rising index and end, or ones that dominate everything after them. It never inserts a lower-index entry that ends before a higher one. | 261207-174944-e1d116 | In staircase, after (8, 1098), take a grant (5, 998) and check `lease_until(8) == 1098` and `lease_until(5) == 998`. Then rerun the mutant. |
| C5 | yes | gap | Mutant deadline-after-frame survives: abort is ok at the mutant consensus:3c090bf, and the case is unchanged at fb48238. Fix 4628fac ("keep deadlines a frame passed", the `driven_` rule in `next_deadline()`) therefore has no test that fails without it. | 261207-174858-ea4269 | Add a case where a frame's `at` passes a leader deadline the last drive did not reach, for example a transfer's `until`, and check `next_deadline()` returns it at once. Kill the mutant. |
| N1 | no | nit | The design review's N2 (Start before any Tick) reaches further than the start guard. With `now_` 0 at Start, a restarted voter's own election timer (`reset_election`) and a reopened leader's R3 wait (`timeout_after_ = 0 + E - d`, core.h:819) also run from 0. The simulation and the Driver tick first. | core.h:810-819 | Have C1's fix and N2's doc line cover it. Alternatively, with a lease, a Start before any admitted Tick stamps its guard, timer and wait at the first Tick. |
| N2 | no | nit | At 618109c the guards case read a dangling pointer: `find` on a temporary `Actions` (read_lease_test.cc:578). Its last check was undefined behavior. It is fixed at 2665013 (a deleted rvalue overload). | read_lease_test.cc:578 | Done at fb48238. Take guards evidence at that head. |
| N3 | no | nit | "At the leader answers are linearizable" (read-lease.md) holds only if writes are acknowledged after the leader applies them. The lease covers writes acknowledged before the anchor, and at a leader before the lookup if the leader acknowledged them. The simulation's oracle uses leader acknowledgements. | read-lease.md, simulation_test `acknowledge` | One clause in read-lease.md: a follower that acknowledges writes needs the leader's applied index. |
| N4 | no | nit | The quest's R2 mutant "an abort returning to Lapsed before `reads_at_commit()`" is covered by void-credits-early, which tests crediting during Void rather than the abort's return. It is killed, and `leader_lease()` re-checks `reads_at_commit()` after an abort. | read_lease_mutants.py | None needed. |

## Not run

- The fixes for C1-C5 do not exist yet. Each row names the test its fix must add, and the suite
  passing at the fixed commit confirms it.
- C2 is not tested through the Driver (the design review's D1 already refuses leases there) or
  Peers. Peers stamps at decode and was read, not run.
- The design review's D1 and D2 were not re-checked. Their fix jobs (220909, 220912) are the
  design review's to confirm.
- Session titling: I ran as a subagent of the lead, not as a session of my own.

---

# Round 2: the C1-C5 fixes

Commit: 3b0552b8d6562e46e5b0907394bf7163ede8d45b
Verdict: APPROVE
Date: 2026-12-08

Scope: the fix diff consensus:618109c..3b0552b, which is 44faa14 and 3b0552b for C1-C5, plus the
design review's D1, D2 and N2 fixes (74e9ef5, 2665013, fb48238), which that review accepted at
fb48238. `git diff fb48238 3b0552b` touches only core.h, worker.h, read-lease.md, CHANGELOG.md,
read_lease_test.cc, worker_test.cc and read_lease_mutants.py.

## Evidence I relied on

I read every log in full (`campaign job log -n 1000000`) and grepped each one for FAIL. Each job ran
at 3b0552b unless noted.

- A3 261208-005053-1e5712 (`read_lease_test all`): 13 cases ok, lone-restart and at-zero included.
  0 FAIL.
- Simulation 261208-005055-3b4ce7: 200 x 10000 ok. Leases ok: 100 seeds, 1,117,285 leased
  node-steps. Liveness ok. 0 failures.
- Worker 261208-005057-b37721 (`--lease-held`): 6 checks, 0 failures.
- Suite 261208-005126-dfc062: 203 of 203 passed. D1 261208-005140-51291c: 5 checks, 0 failures.
- My probes, rerun unchanged:
  - 9b560b (probe2.sh): node 2 stays a term-1 Follower after its restart at 1821, while 1 holds its
    lease to 2698. ok.
  - 6c85f4 (probe.sh): "pre-vote at 550 refused", both plain and batched. ok.
- Mutants. Each is one line on the parent 3b0552b (`git diff $c^ $c`), exits 1, and fails the check
  that names its rule:
  - lone-unguarded 3d1d1bc, 14fb06: "node 1 holds a lease of term 1 after term 2's election" (x12),
    and "first later election ... at 2698: 1805".
  - held-unstamped dd83148, bfc8b7: "batched: ... pre-vote stamped 550: granted". Only the batched
    mode fails, as it should.
  - stamped-without-lease ca0ab39, 51a486: "1750 and 1520" and "2 and 0". These are my b0ad5f
    numbers at 618109c, whose line this mutant restores.
  - undominated-dropped 072dc8b, 7dea5e: "and the later-ending entry above it stays".
  - deadline-after-frame 59081a1, 29c37b: "a deadline a frame's time passed is due at once: 4220".

## What I checked myself

- C1 (core.h:1719-1723). Without the role Leader, `heard_from_leader()` in lease mode
  (core.h:1429-1431) means `now_ < leader_contact_ + election_min`. The new deadline is therefore
  always in the future, so no Tick spins. A later leader frame moves the contact, and the next drive
  re-checks it.
  - The term-0 exception is sound. A follower takes the leader's term (`follower()`) before it
    answers an append, so a voter that answered a leader has term >= 1.
  - Closed.
- C2 (worker.h:744, 751, 753). `held_` is cleared only in `submit_held` (worker.h:753), which resets
  `held_at_`. No other Worker path rebuilds a Receive. A stale `held_at_` could only be an older
  reading, and `max` makes that harmless. Closed.
- C3. Every `lease_drift`-0 deviation is gated on `held_`:
  - `Receive::at` (core.h:1361).
  - The earlier-Tick rule (core.h:835).
  - The `driven_` filter (core.h:396).

  `receive.at` has no other use in core.h or worker.h. The Driver's stamp is gone. Closed.
- C4 and C5: closed by the cases and mutants above.
- Q2, ruling 20: this is a moved scenario, not a loosening.
  - The old `60 + l_L` expected exactly the immediate election with a prior term, which is C1
    itself.
  - The new check is still an equality (`1050 + l_L`), and a new check pins the boundary from below:
    still a term-1 Follower at 1049.
  - The fresh-voter subcase is unchanged (`60 + l_L`).
- Q3, ruling 21: at-zero is a valid probe of C3.
  - The case still runs with lease_drift 0.
  - Its unstamped arm pins absolute values (1750, 2), so the comparison is not vacuous.
  - At the mutant, which equals 618109c on that line, it reproduces C3's exact symptom.
- Q4: no mechanism outside C1-C5. The only new branch is C1's term-0 exception, and lone's first
  subcase covers it.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| C1 | no | resolved | The lone voter's election waits out its start guard. | 9b560b, 1e5712, 14fb06 | Done |
| C2 | no | resolved | Held appends step at their newest receipt. | 6c85f4, b37721, bfc8b7 | Done |
| C3 | no | resolved | `Receive::at` moves the clock only with a lease. | 1e5712 at-zero, 51a486 | Done |
| C4 | no | resolved | staircase inserts a lower, earlier-ending entry. | 1e5712, 7dea5e | Done |
| C5 | no | resolved | abort's frame-passed deadline is due at once. | 1e5712, 29c37b | Done |
| N5 | no | note | The lease simulation's counters equal the fb48238 run (1,117,285 node-steps, 41 transfers, 849 restarts, 5,960 reopens), so the simulation never takes C1's new branch. Only lone-restart, lone and the mutant cover it. | 3b4ce7 vs 220846-061bba | Optional: a lease seed shrinking to one voter, then restarting it. |
| N6 | no | note | A leased single-voter group with a prior term now leads `election_min` after each restart, not at once. This is documented in read-lease.md. Owner's call, kept as is. | core.h:1721 | None, or document the restart cost in the CHANGELOG. |

## Not run

- No new probes: the named jobs answer all four questions.
- Session titling: I ran as a subagent of the lead, not as a session of my own.

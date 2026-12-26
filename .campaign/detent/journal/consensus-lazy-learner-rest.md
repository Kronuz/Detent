# consensus-lazy-learner-rest: journal

State: waiting on jobs 261226-163039-924eeb 261226-163044-c19346 261226-163048-bf880a 261226-163053-1a0c97, CI run 52012276383
Quest: .campaign/detent/quests/consensus-lazy-learner-rest.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Cause (core.h `leader_at_rest`): `log_term(last_index()) != hard_.term` refuses rest to a lazy leader, which holds no entry of its term by design. Fix: accept it when `noop_deferred_` (commit == last is already required).
- Class (a lazy leader at rest is a new reachable state): every event that grows a resting leader's log must wake it, since `drive` returns at rest. Sites: Propose, ChangeMembership, Repair (wakes() in step), staged proposals (only via Propose), AppendNoOp (did not wake: `handle(AppendNoOp)` now wakes after placing). Tests per site: learner_behind (Propose), new_learner (ChangeMembership), noop_at_rest (AppendNoOp).
- Tests in test/lazy_noop_test.cc: Cluster (deadline-driven clock: wakes = ticks at next_deadline), learner_rest (A1), learner_behind + new_learner + noop_at_rest (A2), idle_wakes probe (A3).
- Commits: consensus:1a96d84 tests only (before), consensus:3feda9a leader_at_rest, consensus:dde8c7e AppendNoOp wake + lazy-noop.md + CHANGELOG. Plan was: C1 tests only (before; A1 fails-without), C2 leader_at_rest (noop_at_rest fails-without here), C3 AppendNoOp wake + docs + CHANGELOG.

## Next

1. Read A1 fw 924eeb, A2 fw c19346 + bf880a (mutants: core.h at db609b5 / 3feda9a on the head), A4 suite 1a0c97 (60 min) and CI run 52012276383 (linux-tsan); paste brief's table.

## Round 1 jobs examined

- Passed at consensus:dde8c7e: A1 261226-153609-248d29 (learner_rest), A2 261226-153623-81d31b (three cases + whole lazy_noop_test), A3 261226-153643-69ec8e (before, strict, at 1a96d84) and 261226-153650-4b71e7 (after, strict, head).
- Cancelled by the tool: fails-without at commits 1a96d84 / 3feda9a (eee420, ed7c80, e3c833): the head changed their test or core.h; replaced by mutant builds at the head.
- Timed out: gate suite 261226-153655-e121fc at 30 min (110/248 tests passed, none failed); replaced by 1a0c97 at 60 min.
- A3: before 600 leader wakes, 0 learner wakes, 1,200 frames per idle minute (leader awake); after 0, 0, 0 (both at rest).

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Findings for the lead

- F-pre (pre-existing at consensus main db609b5, not fixed: follower rest is quiescence.md's, outside this file set): a follower whose last frame commits a Configuration entry stays awake, since its rest compares `committed_membership()` (the durable commit, not yet advanced) with the membership in force, and no frame follows once the leader rests. Learners: awake with no timer (harmless; new_learner shows it). Voters: their election timer runs and they elect. Probe job 261226-153416-587fdc at db609b5: three voters at rest commit a limits change; leader rests, followers 2 and 3 awake, term MOVED within ten election timeouts. Probe 261226-153350-1109ae at 1a96d84 (main's core): a learner after its change's commit is awake with no deadline. Recommend a follow-up quest (e.g. rest against membership_at(the commit this frame carries), or re-check rest when the commit persists).

## Rulings I made

- Lazy rest is `noop_deferred_` in leader_at_rest, not `reads_at_commit()`: the same condition given commit == last, stated as what it is.
- AppendNoOp wakes inside its handler after placing (as forward() does), not in wakes(): an AppendNoOp answered Current or Busy must not wake a resting leader.
- A3 probe is a lazy_noop_test case (idle_wakes), deadline-driven on the Core clock, default Timing with quiesce: wakes are exact counts, not timings; run strict at consensus:1a96d84 (main's core) and the head as asked.
- new_learner checks the idle property (leader rests, nothing armed), not every replica resting, because of F-pre.

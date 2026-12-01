# driver-pipeline review: correctness

Commit: consensus:a91992c6c81851e1d12d1e9ff57fc32cec43f72f
Verdict: APPROVE
Date: 2026-11-30

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- A1 261130-131936-8b66fc (driver_pipeline_test lone/three/waits/depth_one, 511 checks, 0
  failures). Its mutant 261130-131948-0e2771 (takes() ignores the depth) exits 1.
- A2: all twelve simulation jobs at a91992c passed (2c1fe0, 447ad1, f05193, 59d81e at depth 1;
  7cc6b8, 380867, 360c78, c6fcae at depth 4; f815f3, 565fb1, 5727fd, b1a1a6 at depth 16; 10,000
  seeds at each depth). TSan 261130-131941-77a776 passed: the pipeline test, 100 simulation seeds
  at depth 4 and 100 at depth 16, and the three-node bench at depth 1 and 16, with
  halt_on_error.
- Must-fail: 261130-132006-928f0b (waits without the busy refusal: 4 failures) and
  261130-132011-9a9524 (staging at depth 1: depth_one fails "Core stages none, not 1").
- These jobs cover the depth bound, the busy-refusal fix, and the depth-1 barrier counts. I did
  not rerun them.

## What I checked myself

Scripts are under `.scratch/detent/review-driver-pipeline-correctness/` in the Detent home.

- **Q1, staged proposals across a leadership change, close and fence.** Probe
  261130-133058-24feb7 (`staged_lifecycle.sh probe_cases.inc`) uses three voters at depth 4. One
  batch persists with 3 proposals staged behind it. In each case below, every call completes once,
  and no command refused with NotLeader is in the log.
  - A higher-term VoteRequest waits in the inbox, then steps the leader down. 1 proposal is placed
    and 3 are refused NotLeader; none of the 3 is in the log.
  - Peers go silent (CheckQuorum): all 4 are placed by the Tick flush before the step-down.
  - `close()` with the IO held: the close completes and all 4 are placed.
  - EIO on the batch (lone voter): all 4 fail with `fenced`.
- **Q1/Q6, the simulation reaches staging at step-downs.** Coverage probes
  261130-133111-46e603 (depth 4) and 261130-133114-360e1c (depth 16), 2,500 seeds each
  (`sim_probe.sh coverage`). They add counters and one oracle: a proposal that completes with
  `rejected` never appears in the committed sequence.
  - Depth 4: 16,390 staged proposals refused NotLeader at 12,226 step-downs; 529 refused when a
    batch took them; 249,034 staged batches, 6,869 of them carrying a commit advance.
  - Depth 16: about the same (16,575 at 12,275 step-downs).
  - 470k rejected proposals in total; none committed. Both runs pass.
- **Q2, depth 1 matches main on every observable sequence.** Probe 261130-133101-28ca61
  (`depth1_trace.sh 300 1`, `--ref MAIN=deb12f7`) runs the Driver simulation with
  `SIM_DRIVER_PIPELINE=1 SIM_DRIVER_TRACE=1` over 300 seeds. The trace of every delivery, apply,
  fault and call outcome is byte-identical to main: 359,017 lines on each side. The summary
  counts are identical too.
  - Reading the code agrees. At depth 1, `takes()` is false whenever Core is busy and true
    whenever it is idle. `proposal_refusal(b, 0, 0)` is main's check order with the same
    expressions. Staged is empty after every step, and an idle leader has `hard_ == durable_`, so
    the batch carries no hard state that main's would not.
  - The Worker reserves the same Normal and Control permits, in the same order and sizes, as
    main's Propose plan.
- **Q6, the flight oracle after consensus:4e0d2e8.** The mutant raises Core's flight cap
  (`peer.flights.size() >= depth + 1`).
  - Depth 4: probe 261130-133104-f0e89d catches it ("5 appends ... in flight at pipeline 4", seed
    496 of 1,000). The oracle is live, but it fired on only one seed in 1,000.
  - Depth 16: probe 261130-133108-3381f0 misses it (job "failed" = oracle missed). The simulation
    never has more than 4-5 appends in flight, so it never reaches the cap (F2).
  - The chain walk counts exactly what Core counts. Core's flights are contiguous, are popped
    through `matched`, and are cleared by a reject or a timeout; after a timeout reset, a new
    flight never extends an old one, so `out` is cleared. I see no undercount path.
- **Q3, the commit index riding a batch** (by reading; the coverage probe shows 6.8k such
  batches pass the oracles).
  - `advance_commit` runs only when `!busy()`. While idle, every entry in `entries_` is durable
    and staged proposals are outside the log, so the leader's self-match (`last_index()`) is
    durable.
  - The candidate is fixed before `take_staged` appends, so the commit index is at most the old
    `last_index()`. The new entries go above it in the same atomic batch.
  - Followers learn of entries only after Persisted, through `drive`, and receive
    `durable_.commit_index`.
  - Nothing is exposed as committed before the leader's own persist.
- **Q4, permit accounting** (by reading). I traced every path; each is balanced:
  - The idle proposal: S into `persist_permit_`, C into the empty pack.
  - A proposal joining while busy: S grows and C is reserved once.
  - The ack flush (the pack's [hard] remains; C is dropped) and the Tick flush (C goes into the
    pack).
  - The lone-voter completion flush (C1 stays in the pack for the final commit persist; later
    continuations are dropped).
  - A take where every proposal is refused: the batch goes to the pack path, or is not persisted
    at all.
  - Core rejecting after the Worker reserved: `!staged()` resets both permits at the end of
    ingest.
  - Pressure on the continuation: the local S is released.
  - A throw: `fail` and `release_permits`. Retirement: `release_permits`.
  - The simulation and TSan runs reported no "preowned reservation" fence.
- **Q5, the busy-candidate fix (consensus:7e9b561)** does not change the client contract.
  - On main, any busy Core answers Busy at the Worker, and the Driver keeps the call.
  - At a91992c, a busy Core takes only a proposal that `proposal_refusal` would place. Any other
    proposal is Busy at the Worker and waits, then meets the same idle-time check as on main
    (NotLeader, TooLarge, Busy, LogFull).
  - The Driver's admit loop stops at the first Busy, so waiting calls keep their FIFO order.
  - The one new client-visible case is documented. A staged proposal refused when its batch takes
    it (a transfer started, or LogFull) gets `rejected{Busy/LogFull}` later than on main, with
    the same reasons as on main.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | no | gap | No suite test covers the new client-visible claim that a leader stepping down refuses its staged proposals with NotLeader and never logs them, nor close and fence while proposals are staged. The simulation oracles do not check that a refused proposal never commits (`check_final` skips calls that failed). My probes show the behavior holds. | probe 24feb7; probes 46e603, 360e1c; test/driver_simulation.cc check_final | Fold `probe_cases.inc` (step-down, quorum, close, fence) into driver_pipeline_test. Add the refused-never-commits check to `check_final`; `healed` commands repeat, so exclude them. |
| F2 | no | gap | The depth-16 simulation never reaches depth 16. Appends in flight peak at 4-5, and at most 6 proposals are placed together. A16's 10,000 seeds behave like depth 4 (the coverage counts are about equal), and a cap-plus-one flight mutant passes at depth 16. Depth 16 is shown only by A1 (lone/three fill to 16). | probes 3381f0, 360e1c | A workload knob that keeps more than 16 proposals outstanding per group at depth 16, or say in A2's write-up that 16 is checked by A1, not the simulation. |
| F3 | no | nit | DRIVER.md's table row "the batch's completion: nothing" and the journal's "a Persisted step ... does not flush" are wrong for a lone voter. Its completion advances the commit, and that persist carries the staged proposals (the `lone` case depends on this). | core.h handle(Persisted) and advance_commit; docs/DRIVER.md Pipelined proposals | Write the row as "a lone voter's commit advance carries them; otherwise nothing". |
| F4 | no | nit | A joining proposal reserves the grown staged permit before releasing the old one, so for a moment the group holds both. Near the store's bound this answers Pressure where the grown size alone would fit. Liveness holds: the call stays with the Driver, and a Tick flushes the batch. | worker.h submit_retained, proposal branch | Grow in place, or release before reserving with a rollback; optional. |
| F5 | no | nit | A3's VM job 261130-131944-257d1e aborts in every arm, before included, with "journal directory requires exclusive ownership". The cause is a bench-harness or VM data-directory problem (`~/pipeline-data` reused or held), not this change. A3 has no Linux numbers yet. | job 257d1e log | The contributor reruns with a fresh `DATA` per run in the VM. |

## Not run

- CI at a91992c (A4), which was still running when I wrote this.
- A3's numbers and docs/perf/driver-pipeline.md, which are not my lens.
- A crash model for staged proposals. They are never durable, so a crash only loses calls the
  Driver dies with.
- Depths above 16, and `Flow::pipeline` larger than `retained.batch_entries` plus the Worker's
  `output_count_` headroom. I did not probe whether a step's ProposalPlaced plus take-time
  Rejects can exceed `output_count_` there. Staged plus pending is bounded by the pipeline, so it
  cannot at depth 16 or below.
- I am a subagent, not a session of my own, so the session-title rule does not apply.

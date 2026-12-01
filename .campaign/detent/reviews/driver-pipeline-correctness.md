# driver-pipeline review: correctness

Commit: consensus:2245d5d2978e5726b078b9e2e8683c209d815f5f
Verdict: APPROVE
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

This is a delta review, a91992c..2245d5d. That range holds the F1, F2 and F5 fixes (tests and
bench, consensus:00ee0c5 and 6a4af67), the merge of main (consensus:f79d32f), and the staged
byte cap (consensus:2245d5d). The earlier review approved a91992c; its findings F1-F5 are
reused below. F1, F2 and F5 are fixed. F3 and F4 are nits that are still open.

## Evidence I relied on

All of these jobs ran at 2245d5d. I did not rerun any of them.

- A1 261130-214030-a9b6e4 passed (lone, three, waits, depth_one, staged, frame_cap).
- A2: all twelve simulation jobs passed (depth 1, 4 and 16, 10,000 seeds at each; one depth-16
  chunk, 261130-234542-1301f6, was still running when I wrote this). TSan 261130-214032-068503
  passed.
- Mutants, each failing as required:
  - 261130-214041-f1f2b1: takes() ignores the depth.
  - 261130-214041-32f771: waits without the busy refusal.
  - 261130-214042-8e0ab7: staging at depth 1.
  - 261130-214042-1e5e5a: step-down keeps the staged proposals.
  - 261130-214051-7d0115: frame_cap without the frame bound gives 4 failures, at both the
    64 KiB floor and 16 KiB ("not 3", "a full frame takes no more").
- The flight-cap mutant (cap + 1) is caught at depth 16 by 261130-214042-fec8d7 (seed 5: "17
  appends ... at pipeline 16") and at depth 4 by 261130-214043-f8d7e4 (seed 1). F2 is closed:
  the simulation now reaches depth 16.

## What I checked myself

Scripts are under `.scratch/detent/review-driver-pipeline-correctness/r2/` in the Detent home.

- **The cap, by reading (core.h takes(), the Worker gate in worker.h submit_retained, and the
  Driver's admit loop in driver.h).**
  - The cap only refuses a proposal entry into the staged batch. It never splits, drops or
    reorders anything already staged. `take_staged`, `drop_staged` and `fence` still take or
    refuse the whole list.
  - A proposal the cap refuses is Busy at the Worker. The Driver keeps it, and its admit loop
    stops at the first Busy, so later calls cannot pass it.
  - `staged_bytes_ <= cap` guards the subtraction, so a lone oversize proposal cannot underflow
    it and nothing joins that proposal.
  - When Core is idle with proposals staged, `next_deadline` asks for a Tick at once, and that
    Tick flushes them. A refused proposal therefore waits at most one Tick.
- **Q1 and Q2: order, oversize proposals, and the bound.** Probe 261130-214551-5190b4
  (`frame_probe.sh frame_cases.inc`, case `probe_order`) runs at depth 16 with
  `Flow::frame_bytes` set to 16 KiB. It proposes seven commands: 100 B, 12 KiB, 12 KiB, 20 KiB,
  100 B, 12 KiB and 100 B.
  - After every step, the staged batch exceeds the frame only when it holds one proposal.
  - The 20 KiB command stages alone, and nothing joins it.
  - At most 3 proposals are staged together.
  - All 7 are placed once each, at consecutive indices, in submission order.
  - The same probe with the bound removed fails 4 checks (6 proposals staged, 57,544 bytes), so
    the probe can fail.
- **Q3: the lifecycle with proposals the cap holds back.** The same job runs four more cases.
  One command (a) persists, one (b) is staged, and two (c, d) wait in the Driver because of the
  cap. Every call completes, and no proposal refused NotLeader is logged or committed.
  - Step-down: 1 placed, 3 refused NotLeader.
  - Lost quorum: 4 placed.
  - Close: 2 placed; the 2 calls waiting in the Driver fail with the close.
  - EIO on the batch (lone voter): 4 failed.
- **Coverage in the simulation.** Probes 261130-214555-01f4a1 (depth 16) and
  261130-214557-eb9a91 (depth 4) run 1,000 seeds each, with the quest's own oracles on. Both
  pass. On odd seeds `frame_bytes` is 1, so the cap binds there.
  - Depth 16: the cap refused takes() 223,588 times. 10,707 staged batches held 2 or more
    proposals, and 78,539 lone proposals were staged above the frame. Appends in flight reached
    16, and up to 110 proposals were placed together.
  - Depth 4: 80,815 refusals, 8,012 batches of 2 or more, 62,413 lone proposals above the frame.
- **Q4: depth 1 against main.** Probe 261130-214553-58e478 (`depth1_trace.sh 300 1`,
  `--ref MAIN=2357649`, current consensus main, whose include/ and simulation equal f79d32f's
  second parent) compares the depth-1 simulation trace on each side.
  - The traces are byte-identical: 359,017 lines each.
  - The job fails on one summary line: refused repairs read 3,848 on main and 0 on the branch.
    I traced this to a reporting difference, not a behavior change (F6). Every other count is
    equal.
  - Reading the code agrees that depth 1 is unchanged. At depth 1, a non-empty staged list
    already makes `proposals_in_flight() >= pipeline` true, so the cap's line is unreachable.
    `SIM_DRIVER_PIPELINE=1` builds the same `Flow{1, 4 MiB, 0}` with no follower batching and
    no burst.
- **Q5: frame_cap checks values.** It checks exact counts and sizes: `staged() == 2`,
  `staged_bytes() == cap`, and `!takes(1)`, at the 64 KiB floor and at 16 KiB. It also checks
  that every call is placed. It does not check placement order or the oversize-alone path; my
  probe covers both (F7).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F6 | no | defect | `check_final`'s new `catch (const rejected&)`, the F1 oracle, catches repairs refused with `rejected` before the `std::exception` catch that counted them. The simulation's "N refused" repairs summary now reads 0 at every depth (main: 3,848 over 300 depth-1 seeds). The traces are identical and no oracle reads the counter, so only the report is wrong. | job 58e478; test/driver_simulation.cc:912-916 | In the `rejected` catch, add `refused += c->kind == Call::repair;`. Check: rerun `depth1_trace.sh 300 1 --ref MAIN=<main>`; it prints "summaries identical". |
| F7 | no | gap | frame_cap does not cover a proposal larger than the frame, which must stage alone, or submission order across batches the cap splits. Both hold (probe 5190b4), but the suite does not pin them. | job 5190b4; test/driver_pipeline_test.cc frame_cap | Fold `frame_cases.inc`'s `order` case into frame_cap. |
| F8 | no | nit | DRIVER.md says "a batch then reaches each peer in one append". That is true only when the group's `rpc_bytes` and `rpc_entries` allow a whole frame. With `limits.rpc_bytes` below 64 KiB and no `frame_bytes`, a batch still leaves as several appends. | core.h takes() and replicate's `rpc_bytes` | Say "within one append frame", or cap at the smaller of the frame and `rpc_bytes`. |
| F3 | no | nit | Carried over from the earlier review, still open: DRIVER.md's row "the batch's completion: nothing" is wrong for a lone voter, whose commit advance carries the staged proposals. | docs/DRIVER.md | As in the earlier review. |
| F4 | no | nit | Carried over, still open: a joining proposal reserves the grown staged permit before releasing the old one. | worker.h submit_retained | Optional. |

## Not run

- CI at 2245d5d (A4). The A3 numbers are the lead's and not my lens.
- Frames above 64 KiB with `rpc_bytes` larger than the frame.
- A proposal larger than `retained.batch_bytes`; it is unchanged from a91992c.
- I am a subagent, not a session of my own, so the session-title rule does not apply.

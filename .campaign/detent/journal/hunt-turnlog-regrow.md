# hunt-turnlog-regrow: journal

State: ready for review
Quest: .campaign/detent/quests/hunt-turnlog-regrow.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Code journal:24e38a3 on quest/detent/hunt-turnlog-regrow (test journal:238e634 first, at main's code). Mutant ref mutant/hunt-turnlog-regrow/at-main = head with turn_log.h at main (trim at a half).
- Cause: `TurnLog::trim` fires at `groups * 2 <= groups_`, so a k -> 2k -> k cycle trims every pool on each leave and the next turns regrow them. Measured locally at main code (238e634, Release, libc++): 1 <-> 2 groups (one 128 KiB group): 7 allocations, 133,496 B per join cycle plus 2 per steady turn; 64 <-> 128: 259 allocations, 157,184 B plus 2 per steady turn. A run whose count never drops (k new groups replace the last k) costs 3 / 184 B and 192 / 11,776 B: the joining groups' own entries.
- Experiment 1 (confirm on main code): job 261227-025222-88d497. Experiment 2 (trim at a quarter, `groups * 4 > groups_`): locally 3 / 184 B and 192 / 11,776 B per join cycle, 0 on steady turns, equal to the held-count reference; all 8 trim cases pass. Target reached in 2 experiments.

## Next

1. Review of journal:24e38a3 (branch pushed).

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
| A1 | 261227-025445-db1c30 (oscillation_keeps_pools at head); fails-without 261227-025447-567323 at mutant/hunt-turnlog-regrow/at-main |
| A2 | 261227-025449-a32739 (lasting_drop_trims and the seven existing trim cases) |
| A3 | 261227-034137-ef80db (exclusive turn_bench A/B vs main 435e516, A/A arm mainB, order rotated); strict screen 261227-033103-c3b3d2 |
| A4 | [artifact] docs/mechanisms/turn-log-pools.md item 2-3: "Once the live groups are a quarter of what they were sized for"; "at most four times its live share"; CHANGELOG.md 2026-12-27 |
| A5 | 261227-025510-5e10fc (suite) |

Passed: A1 db1c30 (3 / 184 B and 192 / 11,776 B per join cycle, equal to the held-count reference; steady 0), fails-without 567323 failed at the mutant with 6 FAIL lines (7 / 133,496 B, 259 / 157,184 B, 2 per steady turn), A2 a32739 (lasting_drop 4k->k 6,688 / 108,912 B vs fresh 6,544 / 92,352; 2k->k 8,368 / 137,728 B within 4x), suite 5e10fc (255 of 255).

A3 exclusive ef80db (rotated, 6 runs per arm, medians): turns/s head 47.4, main 47.65, mainB 47.05 (A/A band 0.6; head -0.25, inside). write p50 head 93.0 us, main 72.0, mainB 93.5 (bimodal in every arm, A/A band 21.5; head inside).

Strict screen c3b3d2 (rotated, 6 runs per arm, medians): turns/s head 47.8, main 47.35, mainB 48.15 (A/A band 0.8; head inside it). write p50 head 50.2 us, main 47.3, mainB 45.3; every arm is bimodal (~40 vs ~90 us: head 2 of 6 high, main 1, mainB 1), so the median gap is the count of high-mode runs, not code: steady turn_bench never reaches trim's changed branch (64 groups throughout).

Other jobs: 261227-025502-4cecba (first A3, order main/head/mainB fixed: turns/s main 48.4-48.6, head 47.1-47.4, mainB 47.4-48.5; write p50 head 88-96 us, main 40-45, mainB 44-94: the A/A arm itself swings 2x, and head always ran second, so position is confounded; rerun rotated as c3b3d2). 261227-025222-88d497 (experiment 1: the new cases at main's code, test-only commit 238e634; expected to FAIL oscillation checks).

## Result

TurnLog::trim fires at a quarter of the groups the pools were sized for (`groups * 4 > groups_`), not a half (journal:24e38a3; test journal:238e634). A k <-> 2k cycle no longer trims: per join cycle 1 <-> 2 groups (128 KiB group) 7 allocations / 133,496 B -> 3 / 184 B, and 2 -> 0 on the steady turn after; 64 <-> 128 259 / 157,184 B -> 192 / 11,776 B, 2 -> 0 (A1 db1c30, mutant 567323). What remains is the joining groups' own map entries, equal to a run whose count never drops. Cost: between trims a pool holds up to 4x its live share (was 2x): a 512 -> 256 drop keeps 137,728 B vs 96,512 B before (a32739). Turn time unchanged within the A/A band (ef80db). Docs: docs/mechanisms/turn-log-pools.md items 2-4, CHANGELOG.md 2026-12-27. Left open: a k <-> 4k cycle still regrows once per cycle (stated in the doc).

## Rulings I made

- R1 Rule: trim at a quarter (stateless; one constant), not a turn-count hysteresis (a counter, a new state). The bound between trims becomes four times the live share (was two); docs/mechanisms/turn-log-pools.md item 3.
- R2 A1's "0 allocations per cycle" read as "no pool allocations": a join inherently allocates the joining groups' own map entries (main before the shrink: 4 / 256 B per group in the reviewer's probe). The test checks the oscillation's join cycle against the same join where the count never drops (k new groups replace the last k: 2k -> 3k -> 2k, no trim under either rule), by value and equality, so it holds on libc++ and libstdc++ alike; steady turns 0.
- R3 A2 under the quarter rule: a 2k -> k drop never trims; it stays within the documented 4x bound (checked), and a 4k -> k drop held 20 turns trims to within 2x a never-peaked log + 4 KiB (checked, k = 16, 256).
- R4 trim_is_best_effort's drive moves from 64 -> 32 groups to 64 -> 16 (the new trim point); its checks are unchanged: the trimming call allocates (4 times, both paths) and each fault in it is absorbed. Not a loosening: at 32 the call no longer trims, so the old drive would leave the check unreachable. pools_keep_their_share's checks are unchanged; its survivor counts (1024, 64, 1 of 4096) are trim points under both rules, its comment now says so.
- R5 CMakeLists.txt is outside the file set, so the new cases run inside existing ctest cases: steady_turns_allocate_nothing runs oscillation_keeps_pools; pools_keep_their_share runs lasting_drop_trims.

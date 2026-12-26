# authority-restart-wake-timeout: journal

State: ready for review (lead: main merged at db1e7b9c; A1/A2 rerun of 04cb3e at the merged head)
Quest: .campaign/detent/quests/authority-restart-wake-timeout.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- A1 cause (test, not product). The Dec 2 timeouts (2 of 3 ctest -j4 runs) predate authority-restart-wake r1-r5 (c664fd54, 60 s ctest timeout; r5 made the slot test skip syncs, 36 s -> 12 s); the test now fails by its checks, not by timing out. Today's three misses are all the lower check (`storage + 50 < syncs`): CI logs read whole (scratch .scratch/detent/authority-restart-wake-timeout/job158.log, job159.log).
  - macos-arm64 51250634186 attempt 1, round 3: stop own 0 ms, storage 155, syncs 208, all 208 before the stop (the journal write's lagged sync after the baseline): deficit 53 ms.
  - macos-x86_64 job 159551537743, round 0: storage 143 (a normal figure: 114-126 here), syncs 198 (here 92-109), blocks 544 ms (here 450-470): deficit 55 ms.
  - Mechanism: the runtime's StorageWait counts a sleeping owner only to each slice's due + 2 ms ("an owner that resumes later ran something else"), so a stretch the owner's thread did not run for any reason (descheduled by the host, not only the test's two recorded blocks) is left out of the figure, while the hook counts the whole sync. Deficit = unrecorded owner stall (the figure keeps only the part of a stall before due + 2 ms per slice). Both CI deficits are 53-55 ms, one stall each.
  - Not reproduced from the host: 24 + 32 + 32 runs (light, host load 50-100 on 16 CPUs, 4 ways) all passed, deficits (storage - syncs) round 3: -8 to -3, round 0: +10 to +24. The host's stalls stay under 5 ms. Reproduced by injection: a 150 ms owner handler posted at the start of round 3's lagged journal sync and not recorded as a block gives storage 105-146 ms for syncs 245-305 ms (deficit 140-159), exactly the CI shape, and the old check fails on it (mutant job).
- Fix (test only, 896e442e): `Probe` posts a no-op to the owner's thread every 2 ms and records each that ran 5 ms or more late (`stalls`, blocks included). `synced_ms(..., stalled)` leaves blocks and stalls out (merged, so a block inside a stall is not subtracted twice) for the lower check and for the stop's own time; the upper check, the cap and the wall check keep blocks only (a stall only lowers the figure, never raises it). The 50 ms tolerances are unchanged. Round 3's write now stalls the owner 150 ms unrecorded and asserts the figure ended >= 50 ms under the syncs (stall ran once), so the case runs every time; the round line prints the stalled ms.
- Mutant refs/mutants/authority-restart-wake-timeout-lower (53adf5f6): the lower check against the syncs without stalls: must fail every run (precondition and the old check coincide).
- Local at 896e442e: 32 of 32 passed (4 ways x 8, light, load 50+); round 3 stalled 140-159 ms every run, round 0 stalled 0.

## Round 2: correctness review (Detent:896e442e, CHANGES): F1, F2, N1

- Fix Detent:81f4a1ad (test only).
  - F1: `Probe` is a self-rearming 2 ms `steady_timer` on the owner's io recording [expiry, ran] when it runs >= 5 ms late (the runtime's sleeps are timed on the same loop, so a whole-process stop delays both). Round 3 injects a 150 ms whole-process stop (SIGSTOP/SIGCONT from a helper forked in main before any thread starts, so no multi-threaded fork under TSan) and asserts the probe recorded all but 10 ms of it.
  - F2: round 3's stalls get syncs of their own. Write A (100 ms delayed journal sync, seal's history sync 250 ms) has no stall; then write B (100 ms delayed sync + process stop) and write C (100 ms delayed sync + 150 ms posted handler). The lower check covers A's sync whole; the round asserts 3 delayed syncs.
  - N1: the lower check's message prints both figures ("S ms of storage for R ms of syncs in its stop less the owner's stalls (H ms with them)").
  - N2 not done (optional): ctest drops a passing test's stdout; nothing cheap keeps it.
- Class F1, invariant: every interval the owner's loop did not run for >= 5 ms is recorded as a stall, whatever kept it away. Sites (kinds of stall) and their value-checking test (round 3's per-kind check `recorded + 10 >= 150`):
  - whole process stopped (VM pause, SIGSTOP): write B's injection; fails at mutant probe (posted probe).
  - a handler holding the owner's thread: write C's injection.
  - owner blocks (round 0's two posted blocks): already in `blocks`, merged with stalls; round 0's block check `stop_ms + 50 < block_ms` and `blocks_run == 2`.
  - owner's thread alone descheduled by the host: same observation as the handler (the owner's loop late on its own thread); not injectable without privileges; covered by the mechanism, not a separate test.
- Class F2, invariant (D152): no injected stall overlaps storage a lower check relies on. Sites:
  - round 3's stop lower check: stalls moved off write A's sync; R3 mutant must fail 3 of 3.
  - round 0's stop lower check: no stall injected; its blocks are the stop's own time by design. R3 margin there -43..-48 (review), inside 50: pre-existing on main (round 0 unchanged by this branch), the lead's.
  - start lower check: no stall injected, the probe starts after the start; unchanged.
- Mutants (refs/mutants/authority-restart-wake-timeout-*, on Detent:81f4a1ad): probe Detent:56f0c704 (the posted probe, F1), r3 Detent:2c03ca81 (runtime sleeps counted to due - 5 ms, F2), lower Detent:0c8394ef (lower check against syncs with stalls, A2 as 2dc665).

## Next

1. Nothing: the lead lands (main moved 10 files outside the file set since the branch; merge is the lead's `--merge-main`).

## Findings confirmed (for `campaign accept authority-restart-wake-timeout correctness`)

- F1: plain at the head 261226-052456-04cb3e (52 of 52 with the process stop in round 3); fails-without 261226-052501-892a5a at mutant probe Detent:56f0c704, 3 of 3: "round 3's probe recorded 0 ms of a 150 ms owner stall by a process stop" plus the lower check (401-606 ms storage for 554-766 ms of syncs).
- F2: plain at the head 261226-052456-04cb3e; fails-without 261226-052505-f974bd at mutant r3 Detent:2c03ca81, 3 of 3: round 3 "published 40-46 ms of storage for 396-433 ms of syncs in its stop less the owner's stalls".
- N1: the messages above print both figures. N2: not done (optional).

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261226-052456-04cb3e; fails without: 261226-003825-2dc665, 261226-052458-1dc09f |
| A2 | 261226-052456-04cb3e; fails without: 261226-003825-2dc665, 261226-052458-1dc09f, 261226-052501-892a5a, 261226-052505-f974bd |
| A3 | `ci:macos-arm64` (the suite check, CI-only) and CI on the pushed branch quest/detent/authority-restart-wake-timeout: run 51940890884 at Detent:2caa83c8, every job green (FreeBSD and headers skipped by the plan) |

Probe 261226-052516-b05918 (reviewer's probe.sh at Detent:24fc9470): I 32 of 32 passed beside the authority suite; round 3 recorded 2 stalls every run (longest 150-202 ms), margin storage - reached -2 to -10 ms, owner's own syncs 0 ms; round 0 margin +13 to +23 (pre-existing over-exclusion by the blocks). R1, R2, R3 each fail 3 of 3.

## Result

Cause (A1): test, not product. The runtime counts a sleeping owner only to each 10 ms slice's due + 2 ms, so a stretch the owner did not run (host stall) is left out of the published storage figure while the sync hook counts the whole sync; CI's deficits were 53 and 55 ms, one stall each.

Fix (test only, tests/detent_authority/test_restart_wake.cc, Detent:896e442e and Detent:81f4a1ad): the lower check and the stop's own time leave out the owner's stalls, measured by a self-rearming 2 ms timer on the owner's loop (records [expiry, ran] when 5 ms or more late, so a whole-process stop is seen). Round 3 injects a 150 ms process stop (SIGSTOP from a helper forked before any thread) and a 150 ms posted handler, each on a write of its own, and checks the probe recorded each (all but 10 ms); its first write's 100 ms delayed journal sync is unstalled, so the lower check covers it whole. Tolerances unchanged; upper check, cap and wall check unchanged.

Numbers: x52 under ctest -j4 beside the authority suite, 52 of 52 (04cb3e). The probe accounts the stalls to -2..-10 ms of the runtime's figure (32 runs). Mutants: posted probe 3 of 3 fail (0 ms of the stop recorded), runtime undercount R3 3 of 3 fail (40-46 ms of storage for 396-433 ms), old lower check fails (396 vs 671 ms).

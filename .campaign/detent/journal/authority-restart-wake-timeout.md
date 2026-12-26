# authority-restart-wake-timeout: journal

State: waiting on jobs 261226-003825-2dc665 261226-003845-365631 (done, A1/A2 evidence), CI on the pushed branch (A3)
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

## Next

1. Jobs queued (46 ahead on the worker): 261226-003825-2dc665 (mutant, fails-without, A1+A2), 261226-003845-365631 (x52 strict beside the authority suite, A2). `campaign verify --for A3` queued nothing (A3 is CI: branch pushed, CI on the push). Then paste `campaign brief`'s table, Result, and one correctness review (or waiver: test-only change).

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261226-003845-365631 (the fix passes 52 of 52 beside the authority suite) and fails-without 261226-003825-2dc665 (the old lower check fails on the injected 150 ms unrecorded owner stall, which reproduces the CI shape storage 105-146 ms vs syncs 245-305 ms); CI logs job158.log/job159.log cited in Doing (macos-arm64 51250634186 round 3, deficit 53 ms; macos-x86_64 159551537743 round 0, deficit 55 ms) |
| A2 | 261226-003845-365631 (x52); 261226-003825-2dc665 (fails-without at refs/mutants/authority-restart-wake-timeout-lower) |
| A3 | `ci:macos-arm64` (the suite check, CI-only) and CI on the pushed branch quest/detent/authority-restart-wake-timeout |

## Result

<pending>

# hunt-restart-wake-linux: journal

State: working
Quest: .campaign/detent/quests/hunt-restart-wake-linux.md (the lead's; never edit it)

## A1: the checks, the counters they read, the failures and what each window misses (V5)

Runtime figures (src/detent_authority/service_runtime.cc): `start_storage_wait_ns` and `start_ns`, fixed
by `publish_health` at the start's last snapshot; `storage_wait_ns` (StorageWait::ns: the owner's own
syncs whole, and its sleeps while `syncs[journal]` or, once the stop awaits history, `syncs[history]`
is nonzero, in 10 ms slices to due + 2 ms); `io_original_drive_ns` and `io_history_drive_ns` (the
driver's drive, observed when a job's last primitive is reaped); `io_*_submitted/completed`.
Test quantities (tests/detent_authority/test_restart_wake.cc): `sync_spans`, pushed by the seam hook
when a sync *ends*; `blocks`, `stalls` (owner probe); `drive_ms` of a snapshot.

| # | Check (pass) | Fails when | Reads | Window | Failures seen | What the window misses |
|---|---|---|---|---|---|---|
| S1 | start lower (hooked) | storage + 50 < syncs | start_storage_wait_ns, start_ns; spans (journal any thread, history owner's) less blocks | [started, started + min(elapsed, start_ns)] | none | nothing it must see: no awaited sync precedes run_began (P1, 261231-230226-469306) |
| S2 | start upper (hooked) | storage > syncs + 50 | the same spans | [started, started + elapsed] | ceb30374 fallback round 1: 81 ms over 0 ms (CI 53196780377, job 164734511913); macOS round 0 before Detent:5890955a (E1/E2, window [started, started+start_ns]: late owner) | a sync still in progress at the start's snapshot: spans are recorded at the sync's end (round 1's job sync delayed 2 s is in flight) |
| S3 | start cap (all) | storage > owner's syncs + journal drive + 50 | owner-thread spans over the union; io_original_drive_ns at the start snapshot | [started, started + elapsed] | aa89c8eb default round 1: 72 for 0 (run 53043562391, job 164248615248); b7fedaa0 default round 1: 177 for 0 (run 53112282440, job 164468686381); ceb30374 fallback round 1: 81 for 0 | a journal job in flight at the snapshot: its drive is published only when its last primitive is reaped; its sync (io_uring: submission to reap) is counted while the owner sleeps |
| S4 | start wall (all) | storage > min(elapsed, start_ns) + 50 | start_storage_wait_ns, start_ns | the start | none | nothing |
| S5 | start bound (rounds 1-3) | elapsed - storage >= 1000 | the same | the start | none | nothing |
| S6-S8 | exercised: round 2's delayed start >= 1 s; round 1's job delay taken once; round 1's first journal sync the owner's (hooked) | counts | sync_lagged, job_lagged, first_syncer | the start | none | nothing |
| T1 | stop lower (hooked) | stop storage + 50 < syncs less stalls | storage_wait_ns difference from the idle snapshot; spans from baseline | [baseline, ended] | row 109 macOS 5e7f1d25 default round 3: 239 for 304 (run 51971303972), and row 70: predate the owner-stall fix (Detent:896e442e, 81f4a1ad), closed by authority-restart-wake-timeout | nothing at main: stalls are left out |
| T2 | stop upper (hooked) | stop storage > syncs + 50 | the same | [baseline, ended] | none | nothing: the stop drains, so no job is in flight at its snapshot |
| T3 | stop blocks | stop_ms + 50 < blocks | blocks | [started, ended] | none | nothing |
| T4 | stop cap (all) | stop storage > owner's syncs + journal and history drive + 50 | drive differences across the stop | [baseline, ended] | none | nothing: drained, every job reaped |
| T5 | stop wall | stop storage > ended - baseline + 50 | storage_wait_ns | [baseline, ended] | none | nothing |
| T6 | stop bound | stop_ms - blocks >= 200 | the same | the stop | none | nothing |
| T7 | exercised: round 0's stop wrote and ran 2 blocks; round 3's 3 delays, stalls recorded, history before >= 250 ms | counts | sync_lagged, blocks_run, injected, spans | round 3's writes | none | nothing |
| P1-P3 | pass: io_uring used when available; native syncs started == ended; slot limit | counts | io_native_submitted, probe_timer | the pass | none | nothing |

Every failure at main is round 1's start (S2, S3), with no owner sync, drive 0 and 72-177 ms counted:
the start ends while a journal job's sync is still in flight, having slept beside it. Class (the
invariant the fix must hold): *every ms a start's figure counts is a sync the start's snapshot can
account for: the owner's own, or a job's whose drive is published in that snapshot.* Sites: S2 (spans
at a sync's end), S3 (drive at a job's reap); the stop's T2/T4 cannot miss it (drained). Cause of the
sleep (what the start waited on while that job ran, and what woke it) to be shown on Linux: Next 2.

## Doing

- Session 1 (2027-01-01): read the test, StorageWait and the three failing CI logs whole
  (.scratch/hunt-restart-wake-linux/ci-*.log); the table above. ceb30374's log has both S2 and S3
  lines for fallback round 1, where the 2 s job delay is armed; the start ended 84 ms in.
- The test's round 1 is a detector for this very case (header: a start that slept on the in-flight
  job "would end with the job still in flight, its sleeps counted and the job's drive not yet
  published"), and AUTHORITY_READINESS.md says a start never "waits on a job it does not need". So
  S3 firing is the test catching the runtime: a start slept 72-177 ms and ended with a journal job in
  flight. Hypothesis to test: the sleep waited on something else (history, in=3) while the journal
  job ran, and StorageWait counted it because `syncs[journal]` > 0.
- Diagnostic commit Detent:0441ef9d (ci.yml `restart-wake-diag`, probe
  `.campaign/detent/probes/hunt-restart-wake-linux/linux-probe.patch`: one `probe sleep:` line per
  start sleep, with what was in flight before and after, and a `probe start end:` line): ci:53224653834.

## Next

1. Diagnostic CI commit: a `restart-wake-diag` job in ci.yml (linux TSan, this target only, the
   runtime probe `.campaign/detent/probes/hunt-restart-wake-timing/runtime-probe.patch` applied, soak
   N runs, plain and beside burners); other jobs off on the branch while it runs.
2. From the probe lines of a failing round 1: which loop slept, with history or the journal in flight,
   what ended the sleep; then the fix and its lifecycle note in docs/mechanisms/restart-wake.md.

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | this table |
| A2 | <no evidence yet> |
| A3 | <no evidence yet> |
| A4 | <no evidence yet> |

## Result

<pending>

## Rulings I made

- The diagnostic reuses the landed quest's runtime probe patch by path (read only); this quest's own
  probes, if any, go in .campaign/detent/probes/hunt-restart-wake-linux/.

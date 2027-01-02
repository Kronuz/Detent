# hunt-restart-wake-linux: journal

State: ready for review (CI run 53246609908 at d537b52a still running, runners slow; CI at 9164306d green, carried across the clean merge per brief)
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
| S1 | start lower (hooked) | storage + 50 < syncs | start_storage_wait_ns, start_ns; spans (journal any thread, history owner's) less blocks | [started, started + min(elapsed, start_ns)] | diag 53224653834 burners run: fallback round 0, 113 for 198 (1 of 60, beside 4 CPU burners) | the owner's late resumes in the start: the stall probe starts after the constructor, so S1 cannot leave them out (T1 does); a separate class, reported |
| S2 | start upper (hooked) | storage > syncs + 50 | the same spans | [started, started + elapsed] | ceb30374 fallback round 1: 81 ms over 0 ms (CI 53196780377, job 164734511913); diag 53224653834: fallback round 1 102-447 over 0-3 (10 runs), round 2 1160-1194 over 1100-1103 (3); macOS round 0 before Detent:5890955a (E1/E2: late owner, fixed there); provision's CI 53218736182 (Detent:739eba9a, no fix) linux-x86_64-gcc fallback round 2: 1174 over 1100 (msg from lead) | the owner's `syncfs` (recovery's device flush, Linux): the runtime times it, the hook replaced only fsync and fdatasync |
| S3 | start cap (all) | storage > owner's syncs + journal drive + 50 | owner-thread spans over the union; io_original_drive_ns at the start snapshot | [started, started + elapsed] | aa89c8eb default round 1: 72 for 0 (run 53043562391, job 164248615248); b7fedaa0 default round 1: 177 for 0 (run 53112282440, job 164468686381); ceb30374 fallback round 1: 81 for 0; diag 53224653834: the same 13 rounds as S2, and default round 1 124 for 5; CI 53218736182 gcc fallback round 2: 1174 for 1100 cap | the same: the owner's `syncfs` is not in the owner-thread spans |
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

Cause, shown on Linux (diag run 53224653834, probe lines): every failing start dispatched no journal
job and never slept (`jobs 0`, no `probe sleep` line), yet its figure held almost all of it (447.9 ms
of a 450.0 ms start). The owner was blocked in its own sync: journal recovery's device flush
(`journal.h` recover: `io_.flush_device()`, `syncfs` on Linux), timed by the slot timer as the owner's
sync and invisible to the hook, which replaced only `fsync` and `fdatasync`. `syncfs` flushes the whole
filesystem, so it is slow beside other writers (1 of 30 runs plain, 11 of 30 beside an fsync burner).
The in-flight-job hypothesis (session 1) is refuted. Class: *every sync call the runtime times is a
call the test's hook records.* Sites: the Linux seam's fsync, fdatasync, syncfs (missing) and the
sync_file_range writeback hint (not a sync: untimed); macOS fsync and fcntl (both hooked); FreeBSD
fsync (hooked) and aio_fsync (queued, counted by the timer probe). Fix: hook syncfs, and a check
that each timed call brackets one hooked call on its thread (fails by count; a mutant without the
syncfs hook must trip it).

Lead's sighting (CI 53218736182, Detent:739eba9a, linux-x86_64-gcc, fallback round 2: storage 1174 ms,
syncs 1100 to 1100 ms, cap 1100 ms; the same round's other lines: round 0 1 ms over 1, round 1 0 over 0).
By the mechanism it is the syncfs class, covered by the fix: round 2 delays the journal's first sync
1.1 s (hooked fsync, so 1100 ms of spans), and the start's remaining 74 ms is the recovery's `syncfs`
(unhooked at that code), beside a loaded runner (ctest runs tests in parallel; `syncfs` flushes the
whole filesystem). It is the same signature as the diag's pre-fix round 2 lines (1160-1194 over
1100-1103, 3 runs, 60-94 ms over: the S2 row), and both checks that fired (S2: 1174 > 1100 + 50; S3: 1174 >
1100 + 50) read the same spans. At the fix the diag ran round 2 60 times on Linux TSan, 0 failed, and the
coverage check fails by count when any timed call is unhooked, so a partly hooked syncfs or another
untimed call cannot pass as a duration flake. Not a separate window; nothing under Blocked on. The log
has no probe lines, so the 74 ms is attributed by the matching diag signature, not seen directly.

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

- Session 1, later: diag run 53224653834 at Detent:0441ef9d: 12 of 60 failed (plain 1/30, burners
  11/30), the FAIL lines above. Fix Detent:c41e6da5 (test: syncfs hooked, coverage check; doc
  section "Linux: the recovery's device flush"); diag mutant step Detent:1446f2e8.

- Session 1, end: macOS probe 270101-190948-677e60 at Detent:7afceb68 passed (build + test, the
  coverage check silent on macOS). ci:53227319157 (diag at the fix, Detent:7afceb68) queued since
  01:07Z and not started by 01:50Z: the repository had 0 runs in progress and 15 queued, so the runners
  are out (account minutes or an outage), not this branch. Handed off.

## Next

Head b56f9bfd+ (journal commits only after 9164306d, the code head). A1-A3 met; gcc sighting answered (covered).
1. Wait for CI run 53235713997: `gh run watch 53235713997 -R Kronuz/Detent -i 120`; only
   `ci / macos-arm64` was queued (others green: linux-tsan, asan-ubsan, gcc, clang, arm64-gcc, benchmarks,
   bindings-ubuntu). If it fails, read with `gh run view ... --log-failed`.
2. Green: `campaign brief` (main moved 2 files: the lead's `--merge-main` at land), paste its Evidence
   table below (A2 cites ci jobs 164823250547 pre-fix FAIL and 164831918461 at the fix; the brief wants
   the quest's own CI jobs, those diag runs are outside the head's workflow, so the lead rules A2's form),
   Result, State "ready for review".

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | .campaign/detent/journal/hunt-restart-wake-linux.md (the table above) |
| A2 | lead: read ci runs 53224653834 (pre-fix, 12 of 60 FAIL; job 164823250547) and 53227319157 (fix, 60 runs 0 failed; mutant step FAIL; job 164831918461) by hand |
| A3 | 270101-202627-76da26 (passed at 34d2e4464548; only 1 merge from main since, none touching its files) |
| A4 | CI green at 34d2e4464548 (carried to d537b52a55c6 across clean merges); run 53246609908 at d537b52a running (runners slow) at the last look, 22:47 |

## Result

Cause (shown on Linux, not argued): the failing starts dispatched no job and never slept; the owner was
blocked in journal recovery's `syncfs` (device flush), which the runtime times as the owner's sync and
the test's hook did not record (it replaced fsync and fdatasync only). `syncfs` flushes the whole
filesystem, so it is slow beside other writers: 12 of 60 failed pre-fix (1 of 30 plain, 11 of 30 beside
burners). Fix: no runtime change. tests/detent_authority/test_restart_wake.cc hooks Linux's `syncfs` and
checks that every sync call the runtime times brackets one hooked call on its thread (fails by count,
not duration: the syncfs-hook-removed mutant trips it); docs/mechanisms/restart-wake.md has the section
"Linux: the recovery's device flush". Class: every sync call the runtime times is a call the test's hook
records. The gcc sighting (CI 53218736182, round 2: 1174 over 1100 ms) is the same class, covered. Open,
separate and reported, not widened: S1 in a `burners` round 0 (113 for 198, 1 of 60): the owner's late
resumes in a start. No check was loosened (D152).

## Rulings I made

- The diagnostic reuses the landed quest's runtime probe patch by path (read only); this quest's own
  probes, if any, go in .campaign/detent/probes/hunt-restart-wake-linux/.

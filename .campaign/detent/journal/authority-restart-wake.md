# authority-restart-wake: journal

State: lead ruled option 1; fix at 29d62356 pushed; waiting on jobs 261201-091149-67b45e (A2 x20 at 709c3431, rerun of 090641-fa65ff, which a second session's duplicate submit cancelled), 261201-090645-6f62c3 (fails-without, main's runtime at c90ebbbc), 261201-090649-5e80af (a), 261201-090653-5b3fb5 (b), 261201-090657-ff0acb (c), 261201-090702-8f6db8, 261201-090705-1182d1 (extra in-flight sleeps), 261201-090716-f9f809 (F3 x10), 261201-091250-5df53c (the cap's fails-without); CI 46699392797.
Quest: .campaign/detent/quests/authority-restart-wake.md (the lead's; never edit it)

## Doing

Round 1 (review .campaign/detent/reviews/authority-restart-wake-correctness.md, CHANGES at 752f9397). Fix 153358a7:
- F1, class "a published figure holds owner time": start (whole-step windows) and stop (drive sums, which end when the owner reaps). The service publishes `storage_wait_ns`, the time the owner waits on storage: blocked in its own syncs (its PosixIOs and the stamp/parent syncs go through timed calls that forward to the default seam; counted only on the owner's thread) or asleep in Runtime::sleep while a job it waits on is in flight (journal always; history once the stop begins, `await_history`). `start_storage_wait_ns` fixes it at the start. No step is timed wholesale. 153358a7 first published the union of storage in flight; 261201-083349-c06172 (cancelled after 6 runs) showed starts 30-140 ms above their syncs (a job's interval ran until the owner reaped it, so owner work after completion counted), so 3857ba40 counts only the owner's own waits. The test's two-sided cross-check (figure within 50 ms of the union of the syncs it covers, start and stop) and the bounds catch owner sleeps outside and inside a storage wait: mutants S_START_SLEEP, S_START_SLEEP_IN_FLIGHT, S_STOP_SLEEP, S_STOP_SLEEP_IN_FLIGHT (.scratch/detent/authority-restart-wake-r1/).
- F4: yes, the sum could double-count: journal and history jobs run on separate queues and a stop's drain waits for both (280c275b's Linux round 0 stop had both). The owner's wait counts overlapping jobs once; the test's hook is the syncs' union too.
- F2: on Linux restart_wake runs a fallback pass (hook, delays, cross-check) and a default-backend pass (io_uring: bounds and the wall cap only).
- F3: starts of rounds 1-3 delay history's first 5 syncs (budget cleared when the constructor returns), so a start that waits for history is over 1 s; mutant S_START_WAITS_HISTORY x10.
- F5: doc paragraph rewritten (no "before replay").

Finding (lead): 261201-062358-3ff88f run 2, round 2 published 1546 ms of storage for 1675 ms of syncs. Diagnostic 261201-071443-715b07 (42cb5f6e, reverted in 749d23d2; 15 runs, 0 failed) logged each start sync with its thread, path and owner step: the syncs no figure covers are history's (.history seal and base files, on history's own queue worker), overlapping the journal's (history 119-188 ms summed in a round 1 start, 4-59 ms of it outside the journal's syncs); the owner sleeps on history alone 0-3 ms per start, and the start completes with the history job in flight (history drive 0 at the start's snapshot). So they belong beside the start, not to it. Fix 05c66182: the start's cross-check and its delay count only the journal's syncs (fd path outside the history directory); a stop's drain waits for both queues, so the service publishes `io_history_drive_ns` and the stop's figure adds it (class: storage the owner waits on that a figure omits; start = history excluded with the diag's evidence, stop = history included). No bound or tolerance changed.

CI at 280c275b failed every Linux job (gcc, clang, arm64, ASan, TSan) on restart_wake: io_uring syncs never reach the test's seam, so round 2's start had 1 delayed sync and round 0's stop waited on a history job (seam syncs 1501 ms, journal drive 6 ms). Fix in 05c66182: on Linux the test runs `storage_backend = "fallback"`, whose worker syncs through the seam (as macOS's queue does), and the stop counts history.

msg-1 answered: the lead's ruling (round 0 stop takes a delayed sync; one subtraction for starts and stops) is in the test (8d00e162), and the finding in 261201-051234-c1db66 held in every run: each writing stop (delayed syncs > 0) begins with retirement_turn io_job=1 and waits for it; every stop that begins with io_job=0 closes with no write (close_store closed=0 seq=0 base=0); checkpoint fields are 0 before every stop. So 1cd2a921 creates the condition by construction: round 0 arms the sync delay, sends one transaction on a thread, and begins the stop once its persist's first delayed sync starts; the stop waits on it, then closes the group. The assertion that round 0's stop took delayed syncs counts syncs after the persist's first. Rounds 1-3 stop once storage is idle. Diagnostics (getenv, DIAG prints, log_entries, per-sync logging, .scratch/diag.sh) removed.

msg-2 answered: option 1 is in 29d62356 (start cap: owner-thread syncs + journal drive; stop cap: owner-thread syncs + journal and history drive; + 50 ms; the lower check stays). (a), (b), (c) are the fails-without jobs 090649-5e80af, 090653-5b3fb5, 090657-ff0acb at mutants of 29d62356; (b) is S_SLEEP_PAST_JOB (Runtime::sleep with a journal job in flight sleeps 500 ms through wakes; the driver reaps meanwhile, so the drive is unchanged; the figure leaves the sleep out and the bounds fail it). 091250-5df53c (mutant 4fd61cf5, refs/mutants/authority-restart-wake-r2-cap) is the cap's own fails-without: the owner blocks 500 ms in a journal job's completion before settling its wait, once in the start and once in the stop, so the figure gains 500 ms the drive does not and only the cap can fail it. "Measured on the job threads": see Rulings (the drive is the driver's submit-to-reap, timed on the owner's scheduler). The decode ruling is recorded below.

Session note (2026-12-01 09:10): the lead double-launched this quest; the first session wrote 29d62356 (option 1, pushed) and 709c3431, then stopped for good. The second (this one) owns the quest and worktree from here: it reset its own comment-only duplicate commit with `--keep`, cancelled its duplicate x20 job 091023-e3979d, and reran the first's 090641-fa65ff (cancelled by that duplicate) as 091149-67b45e.

## Next

1. Read every job in State whole: 67b45e 20 of 20, each mutant N of N failed (fails-without passes).
2. CI 46699392797 at 29d62356 (gh run watch -i 120), fill Evidence, ready for review (verify reruns then).

## Blocked on

Nothing. The lead's ruling (option 1) is in 29d62356: each figure is capped at the owner thread's syncs plus the jobs' drive, to 50 ms, on both backends; the lower check against the syncs' union stays (hooked passes).

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261201-073356-0c4dbc (rerun of 261201-014807-050727 at 05d23920: passes; round 0 stop 1624 ms wall, 1635 ms storage, so 0 ms of the owner's own time) |
| A2 | 261201-072459-23b5cb (05c66182: 20 of 20 passed, every run executed; starts' own time 1-17 ms, stops at most 6 ms); fails without: 261201-072503-e4543b (mutant 9cb5750f = 05c66182 + main's service_runtime.cc: 20 of 20 failed, round 2 started in 1512-2033 ms and round 0 stopped in 1066-1777 ms, 0 ms published), earlier 261201-062401-9465ab, 261201-054150-bffebb, 261201-035308-3d1925. Failed: 261201-062358-3ff88f (round 2 published 1546 ms for 1675 ms of syncs: history's syncs, fixed by 05c66182); diagnostic 261201-071443-715b07 (15 of 15 passed; per-sync log). | Round 1: fails-without 261201-084324-afe73f (main's service_runtime.cc under the round 1 test, 9c5a1409: 20 of 20 failed, round 2 starts 1493-1524 ms with 0 published, round 0 stops 1079-1086 ms). Cancelled as superseded: 261201-083349-c06172 (153358a7, in-flight union: starts 30-140 ms over their syncs, owner work after a job completed counted), 261201-083411-057936, 261201-083415-d98a47, 261201-083418-385fcd, 261201-084322-43bd50, 261201-084326-5c1249, 261201-084328-916812. Diagnostic 261201-085720-a687b9 (Blocked on).
| A3 | pending: 261201-073418-b24d0f (campaign verify at c98f9e23; 261201-063749-5811ef passed 226 of 226 at d2d18270); CI 46678907416 at 05d23920. CI 46667983789 at 280c275b failed restart_wake on every Linux job (io_uring syncs bypass the seam: fixed by the fallback backend in 05c66182). |

Jobs examined: all above, failures included. No messages (msg-N) listed.

## Result

`Service::Runtime::run` publishes one more health snapshot after the stop's drain loop (src/detent_authority/service_runtime.cc: publish_health and its leader/serving lambdas moved out of the try; it runs once when the service started and did not fail). `test_restart_wake` reads the storage drive time before `begin_shutdown` and after `drain`, and subtracts the difference from the stop, as it does for the start. No bound changed (D152): the stop still must be under 200 ms.

Measured (A1 job, round 0): stop 82 ms wall, storage 89 ms, so the stop's own time is about 0 ms; the old probe (7fc958) had 196-308 ms of the 216-358 ms slow stops in this write. Soak: 100 of 100 at the fix. Open: A2's fails-without, which an idle host cannot show (Blocked on).

## Rulings I made

- Round 1, the cap's drive reference: the lead asked for the jobs' drive measured on the job threads. The completion library (834bbbd) times nothing on its workers (and io_uring has no job thread), so 29d62356 uses the driver's `io_original_drive_ns`/`io_history_drive_ns`, which the owner's scheduler observes. That cannot hide owner time: the figure counts only the owner blocked in a sync or asleep in Runtime::sleep with a job in flight, so a blocking owner sleep never enters it even when it grows the drive. The lead's mutants test this: (b) S_SLEEP_PAST_JOB keeps the drive unchanged, and the extra S_START_SLEEP_IN_FLIGHT grows it. A worker-timed drive needs a completion-library change, which I'd raise as its own quest. Accepted by the lead (message of 2026-12-01 ~09:15, after msg-2): the drive is the driver's `io_original_drive_ns`/`io_history_drive_ns`; (b) shows an owner sleep that ignores wakes while a job is in flight is still caught.
- Round 1: (a) is the reviewer's S_START_SLEEP with its anchor adapted (its old anchor `node.start();\n});` no longer exists); (c) is the reviewer's S_STOP_SLEEP from its own patch.py, unchanged.

- Round 1: recover()'s image decoding is no longer counted as storage: the figure is the owner's waits only (syncs it is blocked in, sleeps with a job in flight), and timing the decode alone needs node.cc (outside the file set). A decode is CPU; leaving it out makes the start's bound stricter, never looser. If the lead wants it back, it is a timer around ImageDecoder in Node::recover.
- Round 1: history's writes count only once a stop begins (`await_history`), as before; owner-thread syncs on history files (stamp) count in the start, and the test counts them by thread (`owner_thread` posts to the owner's io_context).

- The start publishes `start_io_drive_ns` and `start_ns` (health, fixed when the start completes): the storage jobs' drive time plus the wall of the owner's storage steps that sync on its thread (format check and stamp, node construction, history attach, recover or create, the pre-ready service steps, Start); and the start's length. Replay stays the owner's own time. The published figure was under the syncs' time while recover, node construction, and the pre-ready steps ran unwrapped (jobs above); the hook's window now ends at `start_ns` (a constructor returning late under load counts the first persist's syncs, which run after the start), and the cross-check caps the syncs at the window's wall (overlapping syncs sum above it), for the stop too. Files: only service_runtime.cc and the test; Lead accepted the recover() decode counting as start storage (msg: lead on rulings); the fields are documented in docs/AUTHORITY_READINESS.md (02bf4454), added to the file set by the lead.
- History's writes (own queue, D6): the start's cross-check and its delay leave their syncs out (the start completes with them in flight; owner waits on history alone 0-3 ms per start, job 715b07); the stop counts them (`io_history_drive_ns`, published beside `io_original_drive_ns`), since its drain waits for both queues. The history directory's fd paths identify them (F_GETPATH, /proc/self/fd).
- On Linux the test runs `storage_backend = "fallback"`: io_uring's syncs never reach the sync seam, so the hook and the delays would see none of the journal's.
- Round 2 delays the start's first 5 journal syncs by 250 ms (lag_budget) so a start with no subtraction is over 1000 ms; the test fails if fewer than 5 were delayed.

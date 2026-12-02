# authority-restart-wake: journal

State: blocked on lead: design check of the lifecycle table (docs/AUTHORITY_READINESS.md, storage wait), and the io_uring/FreeBSD ruling below. Probe 261201-160304-13be97 (prototype x24, light) queued for the check's numbers.
Quest: .campaign/detent/quests/authority-restart-wake.md (the lead's; never edit it)

## Doing

Round 5 (lead, after the merged tree failed 2 of 12 light runs: round 0's stop 64 ms over the hooked upper check). Table first (V5).

Diag 261201-154802-66c609 (HEAD 7d135a5a + .scratch/detent/authority-restart-wake-r5/diag.py: each Runtime::sleep slice's begin, due, resume and counted wait; the test splits each window against the hook's syncs; table.py): 16 runs under light load (load 10-26), 5 of 16 failed, all on the hooked upper check (round 0: starts +59 to +81 ms, stops +54 to +74 ms). Windows with job waits (rounds 1-3 starts are the owner's own syncs only, figure = hook within 1 ms, left out); all times ms:

| Run | Load | Window | Syncs (hook) | Published | Owner syncs | Slices | Late >2 ms | Outside syncs before due | Outside syncs in slack | In blocks | Overshoot sum / max | Seam-sync candidate (vs hook) | Failed |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | 25.91 | r0 start | 220 | 226 (+6) | 159.4 | 8 | 0 | 5.4 | 0.0 | 0.0 | 0.5 / 0.2 | 220.5 (+0.5) |  |
| 1 | 25.91 | r0 stop | 657 | 689 (+32) | 0.0 | 75 | 3 | 2.0 | 22.4 | 9.6 | 617.1 / 299.1 | 657.1 (+0.1) |  |
| 2 | 23.32 | r0 start | 171 | 176 (+5) | 107.9 | 8 | 0 | 4.5 | 0.0 | 0.0 | 0.6 / 0.2 | 171.9 (+0.9) |  |
| 2 | 23.32 | r0 stop | 666 | 680 (+14) | 0.0 | 88 | 3 | 2.4 | 26.2 | 10.4 | 624.4 / 299.8 | 664.9 (-1.1) |  |
| 3 | 21.61 | r0 start | 192 | 197 (+5) | 125.4 | 9 | 0 | 5.2 | 0.0 | 0.0 | 1.0 / 0.2 | 192.1 (+0.1) |  |
| 3 | 21.61 | r0 stop | 631 | 669 (+38) | 0.0 | 68 | 3 | 1.9 | 7.2 | 13.1 | 608.2 / 295.0 | 631.3 (+0.3) |  |
| 4 | 19.66 | r0 start | 192 | 198 (+6) | 130.7 | 8 | 0 | 6.0 | 0.0 | 0.0 | 0.4 / 0.1 | 192.5 (+0.5) |  |
| 4 | 19.66 | r0 stop | 643 | 671 (+28) | 0.0 | 70 | 3 | 1.9 | 19.1 | 4.7 | 613.6 / 302.9 | 642.9 (-0.1) |  |
| 5 | 18.18 | r0 start | 171 | 176 (+5) | 108.2 | 8 | 0 | 5.5 | 0.0 | 0.0 | 0.6 / 0.2 | 171.2 (+0.2) |  |
| 5 | 18.18 | r0 stop | 651 | 688 (+37) | 0.0 | 69 | 3 | 1.6 | 27.1 | 10.9 | 624.5 / 300.9 | 650.9 (-0.1) |  |
| 6 | 16.90 | r0 start | 169 | 175 (+6) | 107.4 | 8 | 0 | 5.9 | 0.0 | 0.0 | 0.9 / 0.3 | 169.7 (+0.7) |  |
| 6 | 16.90 | r0 stop | 1255 | 1329 (+74) | 0.0 | 153 | 3 | 56.1 | 4.6 | 13.2 | 627.7 / 293.0 | 1255.5 (+0.5) | fails upper |
| 6 | 16.90 | r1 start | 39 | 40 (+1) | 39.8 | 0 | 0 | 0.0 | 0.0 | 0.0 | 0.0 / 0.0 | 39.8 (+0.8) |  |
| 6 | 16.90 | r2 stop | 1707 | 1737 (+30) | 0.0 | 172 | 1 | 16.6 | 0.2 | 0.0 | 32.5 / 8.9 | 1700.5 (-6.5) |  |
| 7 | 14.57 | r0 start | 322 | 402 (+80) | 184.7 | 23 | 0 | 79.1 | 0.7 | 0.0 | 3.4 / 0.3 | 322.4 (+0.4) | fails upper |
| 7 | 14.57 | r0 stop | 1198 | 1270 (+72) | 0.0 | 138 | 3 | 58.1 | 33.9 | 12.2 | 629.5 / 297.3 | 1198.0 (+0.0) | fails upper |
| 7 | 14.57 | r1 stop | 1675 | 1714 (+39) | 0.0 | 169 | 0 | 11.5 | 0.2 | 0.0 | 23.3 / 0.3 | 1675.4 (+0.4) |  |
| 8 | 12.82 | r0 start | 310 | 391 (+81) | 186.1 | 22 | 0 | 79.8 | 1.3 | 0.0 | 3.1 / 0.3 | 310.6 (+0.6) | fails upper |
| 8 | 12.82 | r0 stop | 1237 | 1291 (+54) | 0.0 | 130 | 3 | 39.0 | 26.6 | 6.8 | 639.9 / 303.7 | 1236.9 (-0.1) | fails upper |
| 9 | 10.65 | r0 start | 358 | 417 (+59) | 204.2 | 22 | 0 | 57.6 | 0.9 | 0.0 | 3.4 / 0.4 | 358.6 (+0.6) | fails upper |
| 9 | 10.65 | r0 stop | 667 | 685 (+18) | 0.0 | 85 | 3 | 1.9 | 27.3 | 9.5 | 630.6 / 304.3 | 667.1 (+0.1) |  |
| 10 | 10.33 | r0 start | 187 | 193 (+6) | 126.2 | 8 | 0 | 5.9 | 0.0 | 0.0 | 0.8 / 0.3 | 187.1 (+0.1) |  |
| 10 | 10.33 | r0 stop | 676 | 689 (+13) | 0.0 | 98 | 3 | 1.8 | 31.7 | 7.6 | 635.7 / 305.0 | 675.7 (-0.3) |  |
| 11 | 10.58 | r0 start | 163 | 168 (+5) | 102.5 | 8 | 0 | 5.0 | 0.0 | 0.0 | 0.4 / 0.1 | 163.8 (+0.8) |  |
| 11 | 10.58 | r0 stop | 628 | 694 (+66) | 0.0 | 86 | 3 | 29.1 | 33.7 | 13.0 | 620.8 / 301.1 | 627.8 (-0.2) | fails upper |
| 12 | 10.66 | r0 start | 271 | 294 (+23) | 139.5 | 17 | 0 | 22.5 | 0.3 | 0.0 | 2.0 / 0.4 | 271.5 (+0.5) |  |
| 12 | 10.66 | r0 stop | 1175 | 1191 (+16) | 0.0 | 130 | 3 | 4.8 | 21.1 | 11.1 | 632.0 / 300.1 | 1175.5 (+0.5) |  |
| 13 | 12.58 | r0 start | 274 | 298 (+24) | 141.2 | 17 | 0 | 22.7 | 0.2 | 0.0 | 1.7 / 0.3 | 274.9 (+0.9) |  |
| 13 | 12.58 | r0 stop | 1182 | 1200 (+18) | 0.0 | 131 | 3 | 5.9 | 29.5 | 12.3 | 632.3 / 300.3 | 1182.0 (-0.0) |  |
| 14 | 12.70 | r0 start | 256 | 279 (+23) | 159.4 | 13 | 0 | 21.8 | 0.2 | 0.0 | 1.5 / 0.3 | 256.9 (+0.9) |  |
| 14 | 12.70 | r0 stop | 663 | 682 (+19) | 0.0 | 86 | 3 | 1.9 | 23.3 | 13.9 | 618.9 / 295.8 | 662.4 (-0.6) |  |
| 15 | 11.62 | r0 start | 180 | 186 (+6) | 118.9 | 8 | 0 | 5.7 | 0.0 | 0.0 | 0.8 / 0.3 | 180.9 (+0.9) |  |
| 15 | 11.62 | r0 stop | 1168 | 1183 (+15) | 0.0 | 121 | 3 | 3.7 | 23.7 | 10.5 | 627.9 / 297.5 | 1167.9 (-0.1) |  |
| 16 | 11.89 | r0 start | 171 | 175 (+4) | 110.6 | 8 | 0 | 3.7 | 0.0 | 0.0 | 0.9 / 0.3 | 171.9 (+0.9) |  |
| 16 | 11.89 | r0 stop | 661 | 672 (+11) | 0.0 | 85 | 4 | 2.2 | 25.6 | 5.7 | 629.8 / 299.2 | 659.2 (-1.8) |  |
| 16 | 11.89 | r2 start | 1129 | 1130 (+1) | 1130.0 | 0 | 0 | 0.0 | 0.0 | 0.0 | 0.0 / 0.0 | 1130.0 (+1.0) |  |

Read (whole log): the excess is in-flight time with no sync running while the owner sleeps on time ("outside syncs before due": up to 80 ms in a start, 58 ms in a stop; the failing windows are exactly the large ones). That is a job's other steps and the gaps between them: its writes and creates, the worker's wake after a submit, the 1 ms AIO completion polls and the owner's wake to reap, each stretched by the host's scheduling under load. Sleep overshoot is not the cause: lateness past due + 2 ms is already excluded (late > 2 ms only at the test's two blocks, max 305 ms), and the 2 ms allowance adds 0-34 ms of non-sync time per stop ("outside syncs in slack"), within syncs otherwise. Counting the owner's sleeps only while an awaited sync runs (the candidate column, computed from the same records) lands within 1.8 ms of the hook in every window, -6.5 ms once (round 2's stop of run 6: owner lateness during a sync, the lower side).

Design (lifecycle table committed in docs/AUTHORITY_READINESS.md): the figure counts the owner's own syncs whole, and its sleeps only while an awaited sync runs on a worker (the journal's always, history's once the stop awaits it), within each slice's due + 2 ms. Workers report their syncs through a per-runtime sync slot: the service's sync calls are one function set per slot (64 slots, a template table), so a sync on a queue's worker reaches its owner; the wait's state is under a mutex. `in_flight`, enter/leave and the history_counted bookkeeping go: the runtime slices a sleep while an awaited job is in flight (`active`, or history's when awaited). Prototype aeb995df (refs/mutants/authority-restart-wake-r5-proto, runtime only, test unchanged): 7 local light runs at load 12-15, 0 failed; round 0 stops figure - hook +6 to +27 ms, which is the slices' allowance inside the test's two blocks (in-blocks 5-14 ms) and the 2 ms slack; starts +1. The round-4 mutants apply to it except (b) S_SLEEP_PAST_JOB, whose anchor (`storage.in_flight` in the slice loop) becomes `awaiting()`: its rerun adapts the anchor, as round 4 did.

Round 4 (review R1 blocking at b385ef57; lead's ruling in the quest's Decisions). Counting at the fix: a sync on the owner thread counts whole; a sleep counts only while a job it waits on is in flight, in slices of 10 ms, each to its due time + 2 ms. Past that the owner was late: it ran something else (a handler, a blocking call, the OS's scheduling), which is its own time, so a reap delayed by it is never storage. A sleep with nothing in flight is one wait, unsliced (no idle wakeups).

Intervals the published figures can contain (`storage_wait_ns`; `start_storage_wait_ns` is its value at the start's last snapshot):

| Interval | Site | Counted at the fix | Check that bounds it |
|---|---|---|---|
| Owner in its own sync (journal files, format stamp, history attach: `timed_*` on the owner thread) | any owner step | whole call: the thread is in the syscall, nothing else runs on it | hooked: lower and upper vs the hook's sync union, 50 ms; cap (owner-thread syncs + drive) |
| Asleep, journal job in flight | ready loop (start) | per slice, to due + 2 ms | hooked start upper/lower; cap; start bound 1 s |
| Asleep, journal job in flight | replay loop (start) | same | same |
| Asleep, journal job in flight | serving loop (in the stop's window when a write is in flight as it begins: round 0) | same | hooked stop upper/lower; cap; in-test block A |
| Asleep, journal or history job in flight (history from `await_history`) | drain (stop) | same | hooked stop upper/lower; cap; stop bound 200 ms; in-test block B; drive_block probe |
| Asleep, history job only, in a start | ready, replay | not counted (history not awaited) | start's union selects journal syncs + the owner's history syncs |
| A handler on the owner thread during a counted sleep (posted work, an accept, a blocking call) | every sleep site | up to the slice's due + 2 ms (at most 12 ms per handler); excluded past it | blocks A and B: stop own time >= blocks - 50 ms, figure within 50 ms of the union minus the blocks; drive_block probe (2 s) |
| A landed job whose reap waits on owner work or the OS's scheduling, while asleep | every sleep site | same: lateness past due + 2 ms excluded | same (block B is exactly this: posted as the job's sync ends) |
| Wake by a raise other than the job's (stop request, a task) with a job in flight; resume delayed | every sleep site | up to the slice's due + 2 ms | as the handler row |
| The driver's own steps in a counted sleep (1 ms polls, reap, next submit) | every sleep site | counted: microseconds each, never late; the wait's own machinery | hooked upper, 50 ms |
| A job's non-sync primitives (Write, Create, Replace) while asleep | every sleep site | counted: storage no seam sees | cap (drive); hooked upper's 50 ms (b385ef57's x20 b1cc46: round 0 up to 134 ms start, 150 ms stop over the syncs under load; measured again at the fix) |
| A sleep's 250 ms timer ending with a job still in flight | every sleep site | counted, per slice | cap; hooked upper (the job's syncs) |
| Completion wake posted, resume delayed | every sleep site | not counted: `leave()` ran in the completion | - |
| Owner works or yields with a job in flight | every loop | not counted (not asleep) | own-time bounds |

Round 4 jobs (submitted): x5 at fafbb24a 125526-c16b86; fails-without: 125849-4b729d (the fix's test on b385ef57's runtime, mutant 63c74466 refs/mutants/authority-restart-wake-r4-b385), 125851-2ff854 (review r2 drive_block probe at b385ef57, checked by .scratch/detent/authority-restart-wake-r4/drive_block.sh), 125915-ac69a4 (a) S_START_SLEEP, 125917-ad3a95 (b) S_SLEEP_PAST_JOB (anchor adapted to the slice loop, r4/patch.py), 125919-e27032 (c) S_STOP_SLEEP, 125921-881595 (the fix's test on 29d62356's runtime, mutant 9f6cef75 refs/mutants/authority-restart-wake-r4-29d6: the 148392ab class); drive_block at the fix 125853-bd1812 (must pass).

Sweep (reap-delay class: owner time inside a counted sleep): the four sleep sites (ready 991, replay 1014, serving 2284, drain 2420 at b385ef57) all count through `Runtime::sleep`, so the slices cover each; the owner's syncs cannot hold a handler. The test reaches the serving site (block A) and the drain (block B) in round 0's stop; starts complete before the test holds the owner's io_context, so the ready and replay sites are covered by the shared code and the hooked upper check in every start.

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

Round 2 results (read whole): (a) 090649-5e80af S_START_SLEEP: 5 of 5 failed, rounds 1-3 started in 1506-1518 ms (bound). (b) 090653-5b3fb5 S_SLEEP_PAST_JOB: 5 of 5 failed, round 0 stops 2508-2512 ms, starts 1503-2046 ms, and the lower check (e.g. 0 ms published for 1594 ms of syncs in a stop). (c) 090657-ff0acb S_STOP_SLEEP: 5 of 5 failed, stops 215-246 ms. Figure minus cap over the 60 rounds of these jobs: starts at most 1 ms over, stops 0, with one exception: ff0acb run 5, round 1's start (start code identical to the head) published 676 ms for a 426 ms cap, 250 ms over, exactly the 250 ms storage_wait timer. A wait counted with a job in flight but outside every drive: the driver's spawn is posted, so a sleep between `storage.enter()` and the drive's start counts and drives nothing; 250 ms of it suggests a sleep that ran to its timer before the drive began (a missed wake), which the cap is meant to catch. Open: if 67b45e shows it, a diagnostic (counted wait before each drive's start) comes next.

Round 3 diagnostic 261201-093146-fb99ba (diag.py, 40 runs at 29d62356, 0 failed; raw log .scratch/detent/authority-restart-wake-r3/raw-094814.log):
- The posted driver start is not delayed: spawn to drive begin over 2611 journal jobs, median 0.02 ms, max 0.31 ms. No start ended with a journal job in flight (160 starts).
- The replay loop sleeps through its own work: 120 replay sleeps ran to the 250 ms timer with a journal job in flight, and 81 of them were followed by applied-index progress before that job completed (round 2: applied 2 -> 3 -> 4, one entry per 250 ms timer while the delayed job ran). Each such sleep is counted as storage wait (a job is in flight), so the figure hides the owner's idle time.
- The replay loop also sleeps after replay is done: 43 of 160 starts slept once more with applied == committed and no application work, 39 until a journal job completed (63-157 ms counted), 4 on a delayed history job to the 250 ms timer. The ready loop likewise slept after ready in 120 of 160 starts (on history).
- So ff0acb run 5: a journal job slower than 250 ms (load) was in flight when the replay slept; the timer ended the sleep, the loop finished, and the start completed with that job in flight. The figure counted the 250 ms, the snapshot's drive did not yet hold the job (syncs 493 > cap 426: the job's syncs are in the window, its drive is not): exactly 250 ms over the cap.

Diagnostics 2 and 3 (261201-100113-3363d6, 10 runs; 261201-100524-4d4f0d, 4 runs; raw2-100239.log, raw3-100640.log): every replay visit that slept without moving the applied index had spent budget (bytes left 107-1003 of 8192, under the 1024/128 floors: the visit stopped for budget, not for I/O), and the visit after the timer applied the next entry with the same job primitive still in flight (job=1@0). Of 733 replay visits, 30 spent nothing, all applying a NoOp with no I/O in flight.

Fix c4f33ea1 (class "a start step sleeps while it has work or after its step is done"): a visit sleeps only when it spent no budget, the worker has nothing runnable (`Worker::runnable`), nothing is left to reclaim, and its step is unfinished. Transitions: ready loop (ready reached in the visit; diag: 120 of 160 starts slept after ready), replay loop (budgeted work: 81 timer sleeps followed by progress; replay done: 43 of 160 starts). The stop's drain is not in the class: its exit needs the jobs it sleeps on, so a sleep there ends no later than the job plus the retirement CPU after it (checked, unchanged). Test: round 1 holds the first job sync of the round 2 s (first journal sync of the start is the owner's; asserted); at 29d62356 the replay sleeps on that job per entry and the start ends with it in flight, so the figure exceeds the cap. Round 2's delayed syncs are 600 ms (the start no longer waits on the post-start append, so the owner's own syncs must reach the bound); its check is now the start's wall >= 1000 ms.

Round 3 results (read whole): fails-without 261201-101216-a3936d (mutant 425d2718: c4f33ea1's test on 29d62356's runtime): 10 of 10 failed, each at round 1: "published 1270-1271 ms of storage in its start for 19-21 ms of the owner's syncs and the jobs' drive" (the replay slept on the held job five times to the timer and the start ended with it in flight). x20 261201-101219-4a8842 at c4f33ea1: 20 of 20 passed, all 20 run; figure minus cap at most 1 ms in every start, syncs minus figure at most 1 ms; starts' own time 1-16 ms; round 1's start now 21 ms of wall (was 214-683 ms at 29d62356: it no longer waits on the post-start append); round 2's 1229-1234 ms (two 600 ms owner syncs). 67b45e (x20 at 709c3431, superseded) had already run: 20 of 20 passed.

CI 46713467064 at a05ad57c (c4f33ea1's code) failed restart_wake on all five Linux jobs (gcc, clang, arm64, ASan, TSan), one message each: "fallback round 2's start took 601-606 ms with its delayed syncs: the test did not exercise the start's storage time". A Linux restart issues one owner sync before replay (macOS two), so five 600 ms delays reached only 600 ms of the start's own waits. Round 1's job delay held on Linux (first syncer the owner, one job sync held, no failure). Fix b385ef57: round 2 delays only the start's first journal sync (the owner's, as round 1 asserts), by 1.1 s. macOS jobs passed.

CI 46717354132 at b385ef57: every job passed (restart_wake on gcc, clang, arm64, TSan, macOS) except linux-asan-ubsan, where test_authority_frames_service failed: `frames status 409: {"error":"session_busy"}`, invariant at 91. It is the flake of the dropped quest frames-session-busy-flake (once on main's macOS CI, run 44559384726). Its sessions open after `/v2/open` succeeds, so the service has committed and served by then and the start's change should not reach it; jobs e1c46f (head) and 09f633 (merge base) run it 200 times each, and the failed job was rerun.

## Next

1. After the design check: commit the runtime (aeb995df's, as ruled on io_uring), and the docs if the ruling changes them. State "ready for review", then the jobs: light x24 plain test (A2), the round-4 fails-without reruns at the fix (4b729d and 881595 as mutants: the fix's test on b385ef57's and 29d62356's runtimes on the merged tree; (a) ac69a4, (b) ad3a95 with the adapted anchor, (c) e27032 at the fix; the drive_block probe at the fix, must pass, beside 2ff854 at b385ef57), a fails-without for this round (the fix's test on 7d135a5a's runtime, x24 light: fails under load, 5 of 16 in 66c609), 4 x 25 exclusive, verify with --build --force, push, CI.

## Blocked on

1. Design check of the storage wait's lifecycle table (docs/AUTHORITY_READINESS.md), per the contributor rule for a round that adds a mechanism (the sync slots and the workers' reports). The code is prototyped (aeb995df) and lands once the table passes.
2. Syncs no seam sees (io_uring's IORING_OP_FSYNC; FreeBSD's aio_fsync). The design counts only timed syncs, so on those backends a job's syncs become the owner's own time and `storage_wait_ns` is its own syncs only: user-visible on Linux's default backend. Options:
   1. Accept and document it (in the docs paragraph): the io_uring pass's start and stop bounds get stricter, never looser; one shape on every backend.
   2. Count a native Sync/SyncData primitive's submit-to-reap span while asleep, through a queue decorator the driver runs on: io_uring and FreeBSD job syncs count again, with one reap wake each of scheduling in them; two counting rules.
   3. A completion-library seam that reports native primitives' completion times: exact everywhere, a completion change, its own quest.
   Recommendation: 1 now, 3 as a follow-up if the figure must cover io_uring's job syncs.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261201-141351-4ebd9f, 261201-141355-a941fb, 261201-141359-4fcb85, 261201-141402-05db86 (4 x 25 exclusive at eca7e5b5), 261201-125526-c16b86 (x5 at fafbb24a), 261201-102002-b20d8b |
| A2 | 261201-141351-4ebd9f, 261201-141355-a941fb, 261201-141359-4fcb85, 261201-141402-05db86; fails without: 261201-125849-4b729d, 261201-125851-2ff854, 261201-125915-ac69a4, 261201-125917-ad3a95, 261201-125919-e27032, 261201-125921-881595 (round 4); 261201-090649-5e80af, 261201-090653-5b3fb5, 261201-090657-ff0acb, 261201-090705-1182d1, 261201-091250-5df53c, 261201-101216-a3936d, 261201-103946-85b2a6 (earlier); passes at the fix also 261201-125526-c16b86, 261201-125853-bd1812 |
| A3 | 261201-141410-005a71 (verify suite at eca7e5b5: 100% of 227 passed); CI 46745185742 at adefdc42 success |

Prose. 4 x 25 exclusive at eca7e5b5, read whole: each job's log has 25 Passed lines for test_authority_restart_wake (9.3 s each), exit 0: 100 of 100. Merge of origin/main (110 commits, clean, no conflicts) built and run locally under load 9.5 beside other light jobs: run 1 of 2 and 1 of 10 failed: "default round 0 published 1327 ms of storage over 1263 ms of syncs in its stop" (64 ms over the hooked upper check's 50 ms; stop's own time 458 ms with 466 ms of test blocks). No check changed (D152); the exclusive 100 of 100 ran at the same quest code, and the merged tree differs only by files outside the quest's set. Open: that upper check's margin under load; CI at the merged head is the next evidence.

Review r2 (Detent .campaign/detent/reviews/authority-restart-wake-correctness.md, b385ef57) by id: R1 (blocking, owner block delays a reap and the cap follows the drive): fixed by fafbb24a's slices; confirming jobs: fails without 2ff854 (probe at b385ef57, 0 of 5 count the 2000 ms block), 4b729d and 881595 (the fix's test on b385ef57's and 29d62356's runtimes, 5 of 5 failed); passes at the fix bd1812 (5 of 5 count the block as the stop's own time) and c16b86 (x5). R2 (ready-loop gap, no forcing test possible): recorded in Rulings, no change. R3 (history_lagged unasserted, 0 delayed in starts): nit, left as is; the test's comment claim stays unasserted. R4 (assert io_native_submitted): present at test line 464 (!hooked && io_native_available => submitted > 0). R5 (the 100-run soak timed out): the 4 x 25 exclusive jobs below.

Jobs examined: all above, failures included. No messages (msg-N) listed.

## Result

`Service::Runtime::run` publishes one more health snapshot after the stop's drain loop (src/detent_authority/service_runtime.cc: publish_health and its leader/serving lambdas moved out of the try; it runs once when the service started and did not fail). `test_restart_wake` reads the storage drive time before `begin_shutdown` and after `drain`, and subtracts the difference from the stop, as it does for the start. No bound changed (D152): the stop still must be under 200 ms.

Measured (A1 job, round 0): stop 82 ms wall, storage 89 ms, so the stop's own time is about 0 ms; the old probe (7fc958) had 196-308 ms of the 216-358 ms slow stops in this write. Soak: 100 of 100 at the fix. Open: A2's fails-without, which an idle host cannot show (Blocked on).

## Rulings I made

- Review r2 R2: the ready loop's post-ready sleep (history only, uncounted, max 28.9 ms in the review's probe) cannot hide owner time and has no forcing test; no change.
- Round 3, the lead's hypothesis (the posted driver start delayed past the owner's sleep) was measured and ruled out (spawn to drive begin at most 0.31 ms over 2611 jobs); the cause is the start loops sleeping through budgeted work and after their step is done. The fix and the forcing test target that ordering (a job held in flight while replay has work); the test fails at 29d62356 10 of 10.
- Round 3, class sweep: ready loop and replay loop fixed; the stop's drain loop checked and left as is (it sleeps only on jobs its exit condition waits for, so a sleep there ends no later than the job plus the retirement CPU after it). The ready loop's transition has no forcing test: its in-flight work at ready is a history job with no sync, which the seam cannot hold; diag fb99ba shows the sleeps (120 of 160 starts) and x20 b1cc46 shows round 1-3 starts of 2-57 ms.
- Round 3: a start now completes with the post-start append in flight; round 2's delay moved to the owner's first sync (1.1 s), the only one a restart waits on, on both platforms.

- Round 1, the cap's drive reference: the lead asked for the jobs' drive measured on the job threads. The completion library (834bbbd) times nothing on its workers (and io_uring has no job thread), so 29d62356 uses the driver's `io_original_drive_ns`/`io_history_drive_ns`, which the owner's scheduler observes. That cannot hide owner time: the figure counts only the owner blocked in a sync or asleep in Runtime::sleep with a job in flight, so a blocking owner sleep never enters it even when it grows the drive. The lead's mutants test this: (b) S_SLEEP_PAST_JOB keeps the drive unchanged, and the extra S_START_SLEEP_IN_FLIGHT grows it. A worker-timed drive needs a completion-library change, which I'd raise as its own quest. Accepted by the lead (message of 2026-12-01 ~09:15, after msg-2): the drive is the driver's `io_original_drive_ns`/`io_history_drive_ns`; (b) shows an owner sleep that ignores wakes while a job is in flight is still caught.
- Round 1: (a) is the reviewer's S_START_SLEEP with its anchor adapted (its old anchor `node.start();\n});` no longer exists); (c) is the reviewer's S_STOP_SLEEP from its own patch.py, unchanged.

- Round 1: recover()'s image decoding is no longer counted as storage: the figure is the owner's waits only (syncs it is blocked in, sleeps with a job in flight), and timing the decode alone needs node.cc (outside the file set). A decode is CPU; leaving it out makes the start's bound stricter, never looser. If the lead wants it back, it is a timer around ImageDecoder in Node::recover.
- Round 1: history's writes count only once a stop begins (`await_history`), as before; owner-thread syncs on history files (stamp) count in the start, and the test counts them by thread (`owner_thread` posts to the owner's io_context).

- The start publishes `start_io_drive_ns` and `start_ns` (health, fixed when the start completes): the storage jobs' drive time plus the wall of the owner's storage steps that sync on its thread (format check and stamp, node construction, history attach, recover or create, the pre-ready service steps, Start); and the start's length. Replay stays the owner's own time. The published figure was under the syncs' time while recover, node construction, and the pre-ready steps ran unwrapped (jobs above); the hook's window now ends at `start_ns` (a constructor returning late under load counts the first persist's syncs, which run after the start), and the cross-check caps the syncs at the window's wall (overlapping syncs sum above it), for the stop too. Files: only service_runtime.cc and the test; Lead accepted the recover() decode counting as start storage (msg: lead on rulings); the fields are documented in docs/AUTHORITY_READINESS.md (02bf4454), added to the file set by the lead.
- History's writes (own queue, D6): the start's cross-check and its delay leave their syncs out (the start completes with them in flight; owner waits on history alone 0-3 ms per start, job 715b07); the stop counts them (`io_history_drive_ns`, published beside `io_original_drive_ns`), since its drain waits for both queues. The history directory's fd paths identify them (F_GETPATH, /proc/self/fd).
- On Linux the test runs `storage_backend = "fallback"`: io_uring's syncs never reach the sync seam, so the hook and the delays would see none of the journal's.
- Round 2 delays the start's first 5 journal syncs by 250 ms (lag_budget) so a start with no subtraction is over 1000 ms; the test fails if fewer than 5 were delayed.

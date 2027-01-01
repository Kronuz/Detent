# hunt-restart-wake-timing: journal

State: working
Quest: .campaign/detent/quests/hunt-restart-wake-timing.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Target confirmed on main: the failure is Linux-only so far. Rows 70 and 109 (macOS, the stop's lower check, "published N ms of storage for M ms of syncs in its stop") ran at commits without the owner-stall fix (Detent:896e442e, Detent:81f4a1ad, authority-restart-wake-timeout): Detent:5e7f1d25 lacks both. The open failure is linux-tsan at Detent:aa89c8eb (run 53043562391, job 164248615248, log read whole): the default pass (io_uring, unhooked), round 1's start: `start 3 ms (75 ms, storage 72 ms, syncs 0 ms, cap 0 ms)`, jobs 33 native, 9 fallback. The cap is the owner's seam syncs plus the journal jobs' drive (`io_original_drive_ns`, observed when a job's last primitive is reaped). The same log has smaller starts over their cap: fallback rounds 1 and 3 (storage 1 ms, cap 0), default round 3 (storage 3 ms, cap 0).
- Hypothesis (one): the start's figure counts the owner's sleep while a journal job's sync runs (StorageWait: asleep and `syncs[journal]`), and the start can end with that job still in flight (the owner slept for something else: history, or the loop's exit did not need that job), so the start's snapshot holds the job's counted sleep and not its drive. Since Detent:0a2929f5 a native (io_uring) sync counts from its submission to the poll that reaps it, which is why only the default pass on Linux shows it at size.
- Experiment 1 (probe, macOS TSan, 24 burners): `.campaign/detent/probes/hunt-restart-wake-timing/runtime-probe.patch` prints at each start's end the figure split by kind (owner's own sync, asleep on a journal job's sync, asleep on history's), whether a storage job is still in flight and what it counted, the journal drive, and the start loops' sleeps by what was in flight; `soak.sh` runs the test N times beside burners and lists each run.
- E1 result, job 261231-170407-2260d6 at Detent:8d926054 (macOS TSan, 24 burners, 16 runs, strict behavioral): 1 of 16 failed, a failing round here, the same check family: run 12, default (hooked) round 0, `start 112 ms (223 ms, storage 111 ms, syncs 24 ms, cap 45 ms)`, "published 111 ms of storage over 24 ms of syncs in its start" and "... in its start for 45 ms of the owner's syncs and the jobs' drive". The runtime's figure is right: probe `storage 111652 us (owner 90993, journal-job 20659)`, the one job's drive 21383 us; the other 15 round 0s read syncs 80-119 ms for storage 106-134 ms. What differs is elapsed: 223 ms against 123-198 ms. The hook's window is [started, started + min(elapsed, start_ns)]: it assumes the runtime's start began when the constructor did. A constructor that takes ~90 ms before the runtime runs (thread start under burners) slides the window off the start's end, so the owner's last ~67 ms of syncs fall outside it. The hypothesis of a start ending with a counted job in flight is refuted on macOS: 1104 probe lines, `in-flight job counted 0 us` in all; 16 starts end with a job in flight (the first append after leading, 168-172 us old, counted nothing); no start ever slept in replay.
- The Linux failure is not this window: there storage 72 ms <= start_ns <= elapsed 75 ms, so the window misses at most 3 ms. Its 72 ms is not the owner's seam-visible syncs (syncs 0 ms over the window) and no journal job had completed (drive 0): it is a native (io_uring) queued sync, counted from submission to reap while the owner slept, of a job not done at the start's snapshot. No macOS job can show it (macOS syncs are calls).
- E2 (probe, same setup, 40 runs): `test-window-probe.patch` prints per round the start's slack (elapsed - start_ns) and the hook over the union of the start's placements [started, started + elapsed] (for the upper check and the cap) and over their overlap [started + slack, started + min(elapsed, start_ns)] (for the lower check), and which of those checks would fail; the test's checks are unchanged.

## Next

1. Read experiment 1's log: does a macOS start end with a counted storage job in flight? Then decide: runtime fix (the start's figure counts only jobs it awaited to their end, or the job's drive is published with it) or test fix (the cap counts the in-flight job's drive so far). Either is outside the file set (docs/mechanisms/restart-wake.md only): write it under Blocked on with the recommendation.
2. If macOS never shows it: Linux evidence needs CI (a diag run on this branch), also outside the file set.

## Blocked on

Nothing yet (see Next 1: the fix's paths are outside the file set).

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

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

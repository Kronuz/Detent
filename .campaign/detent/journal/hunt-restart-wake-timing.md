# hunt-restart-wake-timing: journal

State: waiting on jobs 261231-185828-3ff2c8 261231-185824-6281e7 261231-185909-df3519 261231-185913-d8c9ac 261231-185917-e719ef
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
- E2 result, job 261231-180659-d35e7a at Detent:d5b2d501 (the first try, 261231-180317-177223, failed at build: the window patch was not committed at d5b2d501, so the rerun applied it from the worktree by absolute path; it is committed at 6f7c985e): 2 of 40 failed the upper check, both round 0: slack 66 ms (elapsed 185, start_ns 119, storage 107, syncs 50, cap 70; union window syncs 107, cap 106) and 60 ms (elapsed 179, start_ns 119, storage 107, syncs 56, cap 76; union 106, cap 106). Passing rounds with slack 6-9 ms read syncs 98-103 ms for storage 106-107. The windowed checks (lower over the overlap of placements, upper and cap over their union) fail 0 of 160 rounds. Written up in docs/mechanisms/restart-wake.md.

- Round 2 (resume): merged main (Detent:d73dfdd7). The test fix at Detent:e43efacd: the start's lower check reads syncs over the overlap of every placement of the start, `[started + (elapsed - start_ns), started + min(elapsed, start_ns)]` (0 when empty), the upper and cap checks over their union, `[started, started + elapsed]`; the round line prints `syncs <overlap> to <union> ms`. No bound or constant changed (D152). docs/mechanisms/restart-wake.md describes the windows. A3 mutant Detent:e4982718 on branch mutant/hunt-restart-wake-timing/a3: StorageWait's `open_ns` counts every sleep (`if (!asleep) return 0;`), storage no sync or drive caused.
- msg-1 (lead: file set extended, make the fix, drop Linux): done. The fix is Detent:e43efacd, within the set; no Linux diag round, Blocked on 2 dropped, the Linux 72 ms stays in the doc as a separate hunt row.

## Next

1. Read the round's jobs (A1 fails-without at the pre-fix probe commit, A2 soak, A3 head and mutant, A4 suite), paste brief's Evidence table, push for CI.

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
| A1 | E1 261231-170407-2260d6 (1 of 16) and E2 261231-180659-d35e7a (2 of 40) measured the cause; tagged rerun of E2's probe at the pre-fix code, 261231-185828-3ff2c8 (--fails-without at Detent:ce0f9fff, pending) |
| A2 | 261231-185824-6281e7 (40x TSan beside 24 burners, strict behavioral, pending) |
| A3 | 261231-185909-df3519 (plain test at head, pending); 261231-185913-d8c9ac (--fails-without at mutant Detent:e4982718, pending) |
| A4 | suite 261231-185917-e719ef (pending); ci:ci on the pushed branch |

Examined: 261231-180317-177223 (E2's first try, failed at build, superseded).

## Result

No code changed yet. Cause found on macOS (test): restart_wake's start window assumes the runtime's start began with the constructor. Under TSan beside 24 burners the owner starts up to 66-90 ms late, so the window misses the start's last syncs: 1/16 and 2/40 runs fail round 0's upper check, while the runtime's figure matches its syncs. Linux's 72 ms is a second cause (a native sync of a job in flight at the start's snapshot), bounded but not measured. Docs: docs/mechanisms/restart-wake.md.

## Rulings I made

- Probe patches and the soak script live in .campaign/detent/probes/hunt-restart-wake-timing/ (campaign record, like other quests' probes), applied in a separate probe slot, never committed to code paths.
- Rows 70 and 109 (macOS, the stop's lower check) predate the owner-stall fix (Detent:896e442e and Detent:81f4a1ad are not ancestors of Detent:5e7f1d25). I count them as closed by authority-restart-wake-timeout, not as this quest's target.

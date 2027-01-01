# hunt-restart-wake-timing: journal

State: waiting on jobs 270101-000201-fcf018 270101-000205-0249e5 270101-000208-6f191b 270101-000211-3b6076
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

- Round 2 results. A2 261231-185824-6281e7 passed: 40 of 40 runs beside 24 burners. A3 head 261231-185909-df3519 passed; suite 261231-185917-e719ef passed. A1's rerun 261231-185828-3ff2c8 at Detent:ce0f9fff reproduced the pre-fix failure in each attempt (5, 2 and 4 of 40 runs, all round 0's upper check, some the cap; e.g. 154 ms of storage over 49 ms of syncs), while the window probe's new checks failed 0 of 480 rounds; the tool marked it failed only because neither soak.sh nor the test prints a `FAIL <what>` line. Same for the mutant job 261231-185913-d8c9ac, and that mutant (StorageWait counts every sleep) moved no start figure at all: starts never sleep outside an awaited sync, so only the stop's checks caught it (stop storage 1218 ms over 680 ms of syncs). It does not exercise the start's checks, so it is not A3's mutant.
- Round 2b: A3's mutant is now Detent:50efc776 (branch mutant/hunt-restart-wake-timing/a3-double): the owner's own sync counts twice (`sync(false)` adds its span again), storage no sync caused, inside the start. A1 and A3's fails-without reruns wrap the command to print `FAIL ...` on a nonzero exit: 261231-212531-98168f (A1), 261231-212535-ac754f (A3).

- Round 2b results. A3's mutant job 261231-212535-ac754f passed: the start's upper, cap and wall checks fail in every hooked round (e.g. round 0: 270 ms of storage over 145 ms of syncs in its start). A1's fails-without at Detent:ce0f9fff (261231-212531-98168f) was cancelled by the tool: a fails-without at old code stops counting once its test changes, and the fix changed it. A1 instead: 261231-213124-2bb964 at head, the soak with `old-window-probe.patch` (prints each start's slack and the replaced window `[started, started + start_ns]`'s syncs and the checks it would fail, beside the new windows); it passes only when the soak passes (the new checks) and at least one round fails the replaced window.

- A1 result, 261231-213124-2bb964 at Detent:ef8facab (head code, `old-window-probe.patch`, 40 runs TSan beside 24 burners): the soak passed 40 of 40 with the new windows, and 6 of 160 hooked rounds would fail the replaced window, all round 0, slack 64-99 ms: e.g. slack 99 ms (elapsed 226, start_ns 127), storage 113 ms, replaced window syncs 26 and cap 47 (UPPER and CAP), union 113 and cap 114, overlap 26.

- Fix round 1 (correctness review CHANGES at Detent:ae4397ac, F1-F3): merged main (Detent:f708c903). Detent:5890955a: the start's lower check reads `[started, started + start_wall]` again (it ends by the start's end; no awaited sync precedes `run_began`), the upper and cap checks keep the union `[started, started + elapsed]`; the round line prints `syncs <lower> to <union> ms`. docs/mechanisms/restart-wake.md's lower row and paragraph follow (F3). F2's mutant: Detent:e0f8567f (branch mutant/hunt-restart-wake-timing/deflate, the reviewer's `deflate-mutant.patch` on the fix: the owner's own syncs never count in StorageWait). The reviewer's P2 (261231-230227-9d263a, at ae4397ac) fired the lower check in all 4 hooked rounds (e.g. round 2: 0 ms of storage for 1170 ms of syncs). P1 (261231-230226-469306) still running at submit.

## Next

1. CI run 53066010119 (CI, at Detent:da8582fa, the last code commit; later commits are journal and probe only) to green; the lead's waive (Blocked on 1); review and land.

## Blocked on

1. The lead: brief holds A1 on 261231-185828-3ff2c8, a tagged run at the pre-fix code that reproduced the failure (11 of 120 runs) but printed no `FAIL` line, so the tool scored it failed; the tool cancelled its rerun once the test changed. 261231-213124-2bb964 proves A1 at head. Recommendation: `land --waive 261231-185828-3ff2c8 --reason "superseded by 261231-213124-2bb964; reproduced the failure, printed no FAIL line"`.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | E1 261231-170407-2260d6 (1 of 16) and E2 261231-180659-d35e7a (2 of 40) measured the cause; tagged at head: 261231-213124-2bb964 passed (6 of 160 rounds fail the replaced window at slack 64-99 ms; the new checks pass 40 of 40) |
| A2 | 261231-185824-6281e7 passed (40 of 40 runs, TSan beside 24 burners, strict behavioral) |
| A3 | 261231-185909-df3519 passed (plain test at head); fails without: 261231-212535-ac754f (mutant Detent:50efc776, the owner's sync counted twice) |
| A4 | suite 261231-185917-e719ef passed; ci:ci on the pushed branch (running) |

Examined: 261231-180317-177223 (E2's first try, failed at build, superseded); 261231-185828-3ff2c8 (A1 rerun, reproduced 11 of 120 runs but printed no FAIL line, superseded by 261231-212531-98168f); 261231-185913-d8c9ac (mutant Detent:e4982718, caught by the stop's checks only, superseded by 261231-212535-ac754f); 261231-212531-98168f (A1 fails-without at the pre-fix code, cancelled by the tool once the test changed).

## Result

The start's checks in tests/detent_authority/test_restart_wake.cc (Detent:e43efacd) read the hook's syncs over where the start can run: the lower check over the overlap of every placement of the start, `[started + (elapsed - start_ns), started + min(elapsed, start_ns)]`, the upper and cap checks over their union, `[started, started + elapsed]`. No bound or constant changed; the runtime is unchanged. Cause and numbers: docs/mechanisms/restart-wake.md. Linux's 72 ms (a native sync in flight at the start's snapshot) is a separate hunt row.

## Rulings I made

- A3's mutant is the owner's own sync counted twice (Detent:50efc776), not "every sleep counts" (Detent:e4982718): a start never sleeps outside an awaited sync in this test, so the latter leaves every start figure unchanged and exercises only the stop's checks.
- Probe patches and the soak script live in .campaign/detent/probes/hunt-restart-wake-timing/ (campaign record, like other quests' probes), applied in a separate probe slot, never committed to code paths.
- Rows 70 and 109 (macOS, the stop's lower check) predate the owner-stall fix (Detent:896e442e and Detent:81f4a1ad are not ancestors of Detent:5e7f1d25). I count them as closed by authority-restart-wake-timeout, not as this quest's target.

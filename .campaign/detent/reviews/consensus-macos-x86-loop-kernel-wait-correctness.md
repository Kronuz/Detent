# consensus-macos-x86-loop-kernel-wait review: correctness

Commit: consensus:c61b5a658180d3c0d9c991ee0b60850972ef1931 (c61b5a6)
Verdict: CHANGES
Date: 2026-11-30

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261130-115546-c8cd66, the contributor's A2 job at c61b5a6, failed in its build:
  `groups_test.cc:2663:16: error: redefinition of 'kernel' as different kind of symbol` and
  `2967:22: error: type 'KernelProbe' does not provide a call operator`.
- CI 46500575295 at c61b5a6 failed in the Build step on macos-x86_64, linux-x86_64-gcc and -clang,
  linux-arm64-gcc, linux-tsan, linux-asan-ubsan and freebsd-x86_64 (macos-arm64 was still queued
  when I wrote this). Nothing at 842211f or c61b5a6 has ever run.
- CI 46464958589, artifact probe-1 (A1's [manual] evidence), which I downloaded and read:
  `spindump-loop-lags-35265.txt` (24G830, kernel UUID F6A1B3D4-1EBB-3628-A1C5-89506C51DDEC) and
  `Testing/Temporary/LastTest.log`.
- `git diff main c61b5a6`: only `test/transport/groups_test.cc` differs.
  `.github/workflows/ci.yml` is byte-identical to main.

## What I checked myself

The scripts are in `.scratch/detent/review-consensus-macos-x86-loop-kernel-wait-correctness/` in
the Detent home:

1. `mutate.py` renames `LoopLags::kernel()` to `kernel_wait()`, the minimal F1 fix, so the probes
   run the fix's own logic.
2. It adds `REVIEW_MUTANT` stalls at round 2 of fetch-alongside. Each stall blocks one group loop,
   the leader's or a follower's, for 3.5 s.
3. `fake-u` sleeps and makes `LoopLags::state` report that loop as U. This is an exact
   uninterruptible kernel wait as the accounting sees it.
4. `build.sh` applies the mutation and builds. `run.sh killed|fake-u` runs the probes.

- 261130-121230-fb7223 (`run.sh killed`) PASSED. The control passed. All five user-space stalls
  are killed, each with "a loop's kernel wait 0":
  - Leader `sleep`: term lost; slowest 10,002 ms against a 2,091 ms bound.
  - Leader `lock`: term lost; slowest 3,717 ms against a 2,065 ms bound.
  - Leader `spin`: term lost; slowest 3,772 ms against a 2,090 ms bound.
  - `follower-sleep`: slowest 3,422 ms against a 2,100 ms bound.
  - `follower-lock`: slowest 3,468 ms against a 2,083 ms bound.

  Question 1 is answered: by itself, 842211f does not pass a stall in user space, a lock or a spin.
  A lost wake leaves the loop idle in kevent, which reads as W, the same class as `sleep`. N1
  covers the one combined case that does pass.
- 261130-121235-10d58c (`run.sh fake-u`) FAILED. `follower-fake-u` passed. The leader's
  `fake-u`, a 3.5 s wait that reads as U on the group loop, still fails the case. The kernel wait
  counted is 1,483 ms of 3,500, the bound is 3,584 ms, and the slowest commit is 10,618 ms. A
  stack dump froze the process for 7,389 ms, which is not counted. See F2.
- 261130-121224-5fa77b (`build-unmodified.sh`): I cancelled it before it ran, because c8cd66 and
  CI already show the build failure. My local `-fsyntax-only` compile of c61b5a6 under `quiet
  light` gave the same two errors.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | groups_test does not compile at 842211f or c61b5a6. `LoopLags` has the member `KernelProbe kernel;`, added by the PROBE 1ad446d, and 842211f added the method `std::uint64_t kernel() const` beside it. So the fix has never run. A2's job and A3's CI both fail at the build, and the journal's "bound of 5,816 ms" is computed by hand. | groups_test.cc:2583, :2663, :2967; job 261130-115546-c8cd66 (build exit 1); CI 46500575295 (Build failure on every platform that ran) | Rename one of them (the probe uses `kernel_wait()`). The test is the suite building, plus the A2 job passing at the fixed commit. |
| F2 | yes | defect | The allowance stops counting at the 1.5 s alarm, so it does not cover a wait as long as A1's. The alarm calls `print_stacks()` on the sampler thread (`sample` takes seconds), so the U run is not updated while the dump runs. When the dump returns, the probe has already run and the run resets. The counted wait is capped near the alarm time (1,483 of 3,500 ms in the probe). The dump's own freeze of the process is not counted either: it goes to `dump_stall`, 7,389 ms in the probe and 5,775 ms in A1's CI run. Without the dump, the cap alone fails any leader wait over about 3.4 s: the lock mutant's 3.5 s stall gave a slowest commit of 3,717 ms against 2,065 + 1,480 ms. A1's stall was 3,483 ms. It would have passed only because its alarm fired late, at 2,033 ms. The case therefore still fails when the A1 stall recurs, which misses the quest outcome ("the case passing on macos-x86_64"). | groups_test.cc:2617-2622 and :2625-2636 (the dump runs on the sampler thread); probe 261130-121235-10d58c (fake-u); CI 46464958589 LastTest.log ("a stack dump, not counted: 5775 ms") | The contributor chooses how. Options: keep sampling the loops' state while the dump runs (run the dump on its own thread); skip `sample` when the late loop is in U, since the spindump already takes its kernel stacks without freezing the process; or count dump time that overlaps a U run. The test: `run.sh fake-u` passes at the fix (leader and follower), `run.sh killed` still passes, and the leader fake-u fails with the cap put back (`--fails-without`). |
| N1 | no | gap | `kernel` is the maximum over every loop of every node, and it both widens the bound and excuses the leader's term loss. A W or R stall on the leader's group loop therefore passes if any other loop is in U for 1 s or more at the same time. On the runner, U waits come several loops at a time (node 2 loop 0 and node 3 loop 1 together in A1). The killed probe shows that no user-space stall passes on its own. | groups_test.cc:2663-2668, :2974, :2976 | Optional tightening: grant the term allowance only for a U wait on a loop that carries the group (the group loop and the leader-follower links), as `led` does for journal operations. |
| N2 | no | gap | Question 2 (A1 evidence). The artifact establishes the facts the fix relies on. Thread 0x14f5a has 56 unsuspended samples, about 0.74 s at the window's 13.2 ms steps, all in `__sendto < BIO_write < SSL_write < Connection::flush`. It used 0.040 s of CPU over 230 samples. LoopLags read it as U at 2,033 ms, and node 2 loop 0 as U at 331 ms. The kernel frames are raw offsets, and the names below `sosend` (`m_getpackets_internal`, `mbuf_sleep`, `msleep`) and the "pool had to grow" reason are inferences from the 24H32 kernel and xnu source; `kern wait +0` does not confirm them. The same run also shows "Note: Suspended for 118 samples" across the whole process: the test's own 1.5 s `sample` dump (`dump_stall` 5,775 ms), so not all of that run's term loss is the kernel wait's. | spindump-loop-lags-35265.txt:68, :845-880; LastTest.log | Accept A1 as [manual] with these limits stated. Exact names need the 24G830 KDK, which is the owner's call. |
| N3 | no | gap | The classifier is any uninterruptible wait (TH_UNINT): disk I/O, page-ins and kernel locks as well as mbuf sleeps. A product regression that does blocking file I/O on a loop would be excused on macOS. | groups_test.cc:306-322, :2617 | Accept it, since the U line prints the user stack on CI, or match the stack (`__sendto`/`__write`) before counting. |
| N4 | no | gap | Question 3, for the owner. The group shares its loop with a link that serves 8 MiB fetch replies; the test asserts that sharing. `Connection::flush` runs `SSL_write` and then `sendto` on that loop, and XNU's sosend allocates with M_WAIT whatever the socket's O_NONBLOCK, so a leader on macOS that serves bulk fetches while the 16 KB cluster pool grows can silence every group on that loop past the election timeout. On Linux the analogue is direct reclaim in `tcp_sendmsg` under memory pressure. Core's rule (core.h:716-720: a Tick drives only when `!busy()`) accepts a term loss while persistence is out, because a slow disk is the host's. Here the wait comes from the transport's own bulk traffic on the group's loop, so the product can lower it. | groups_test.cc:2821-2822 (assert that the group shares the link's loop); spindump stack above | The owner chooses. (a) Keep it and document it as host behavior, like a slow sync. (b) Cap the bytes per `SSL_write` or `sendto` on loops that carry groups. (c) Serve fetch replies from loops without groups. (d) Cap `SO_SNDBUF`. Not this quest's to fix. |
| N5 | no | nit | Question 4. The PROBE is reverted: `ci.yml` equals main, and the netstat and kernel-copy extras are gone. The diagnostic adds no syscall to the loops' path. The sampler adds one `thread_info` per pending probe 20 ms or older per 10 ms tick, plus one more per tick in `note()` once a probe is 250 ms or older. On CI, a U wait at 250 ms now starts `sudo spindump` (300 stackshots over 3 s) and briefly suspends the loop, earlier than main's 1.5 s. This happens once per run and only in the test. | groups_test.cc:2589-2606, :2617, :2623 | None needed. |
| N6 | no | nit | The journal says "No fails-without: … a U-state wait cannot be induced on demand". The accounting can be tested by forcing the state read, as `fake-u` does. Job fb7223 is evidence that the changed check still catches stalls in user space. | this review's probes | Tag fb7223 (killed) and the F2 test for A2. |

## Not run

- Linux and FreeBSD: there, `thread_cpu_us` leaves the run state at '?', so `kernel` stays 0 and
  the check is the same as on main (code reading, groups_test.cc:306-322). I ran nothing there.
- A real U wait (an mbuf sleep or disk I/O): I could not induce one on demand. `fake-u` checks
  the accounting, not the classifier.
- I did not symbolicate against the 24G830 KDK (none is installed here).
- The A2 slow-sync ruling (a follower's 6 s sync keeps the term in 8 of 8 shards) comes from the
  journal. I did not rerun it, and no job at this commit could run it (F1).
- Session title: I run as a subagent of the lead, not as a titled session of my own.

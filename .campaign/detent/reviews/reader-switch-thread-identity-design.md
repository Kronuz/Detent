# reader-switch-thread-identity review: design

Commit: 5e7f1d257cd6bcfc7cad7b0dfbad2d268f0484a4
Verdict: APPROVE
Date: 2026-12-26

Round 3. This round reviews the converge ruling's code (architecture review Detent:5c00f57b) as one
whole mechanism, and its verdict replaces round 2's CHANGES. The ruling: one 60 s no-progress window
that only the main thread re-arms, and no per-phase budget, multiplier or per-step publisher check.

The code is at 70dd3971. ab203536 and 5e7f1d25 touch only the journal, and so does the branch head
d79857f0 (`git diff --stat 5e7f1d25 d79857f0`: the journal only). Rounds 1 and 2 are in this file's
history (Detent:6c6b05c4, Detent:d3c635b3).

## Evidence I relied on

I read every log below whole, not just its exit code.

- **A6, a hang fails.** Stall mutant 8220ef5b is a parks join that never returns. Plain 53788d
  printed `FAIL reader switch: phase parks: no progress for 60 s` and `rc=1 after 60 s`. Under TSan
  at 16 readers, 6596c1 printed the same line with `rc=1 after 61 s`.
- **A6, a slow run passes.** fadb2c ran `switch` with 200,000 publishes. It was killed at 330 s
  (`rc=124 secs=330`) with no FAIL line.
- **A6, children killed.** 3b36a9 ran at switchstall 0479f172, where the main thread sleeps after
  `go` while the publisher runs. It printed the window's FAIL line, and the pipe closed after
  60.5 s. Nokill 353f74 (6469cdea) printed the line too, but its pipe was still open at 100.7 s, so
  it fails as it must.
- **A1 mutants.** Each reached the test's own FAIL line and none hit a build error:
  - primer e36dae: `FAIL reader switch invariant at line 311`, which is that mutant's
    `CHECK(threads_settle(primed))`;
  - open ebe8d5: line 311, the restored count check;
  - end 33b1f7: line 391, the first `threads_settle`. It got there after a full T3 line.
- **A1 fix.** 970c55: `ok: 30.67 s`. `T3 after close: threads started since []`.
- **A5 margins (eccfe0 at ab203536, host load 23-37).**
  - Alone: switch 129 s, the whole run 175 s.
  - 4 at once: switch 215-221 s, the whole run 360-361 s.
  - No FAIL line in any run. The slowest whole run, 361 s, is under 450 s.
- **A5 margins (8e336d at 5e7f1d25, host load 8-15).** The whole run took 84 s alone and 252-261 s
  4 at once.
- **The T3 lines.** Every T3 line in both margin jobs reads `published in` equal to its elapsed
  time, with no `-1`, so N5 is closed. 300 publishes took 72-182 s, so the switch phases are bound
  by publish throughput.
- **A3.** Suite e1dd53 passed 269/269. test_reader_switch took 149.37 s.
- **A7.** c55584: `sanitizer: DETENT_READER_SWITCH_READERS=16`, `plain: matches 0`.
- **CI run 51971303972 at ab203536.** test_reader_switch passed on linux-tsan (121.28 s),
  linux-asan-ubsan (121.30 s) and macos-x86_64 (67.11 s). The 121 s sanitizer legs match 16
  readers, 1000 publishes and 60 s. The run's one failure is test_authority_restart_wake on
  macos-x86_64. That is a main flake outside the file set (hunt row Detent:0a55a292).
- **soak16** (state.json) runs `READERS=16 PUBLISHES=1000 SECONDS=60` with D224's `-O2 -g`, at
  strict for 10 minutes. It keeps the full T3 load.

## What I checked myself

I read test_reader_switch.cc in full at 5e7f1d25, along with thread_count.hh, the CMakeLists entry,
reader.md's T3 row and the round 3 diff.

### Risk 1: can a stall evade the window?

The mechanism has one timer:
- `phase()` arms it at :108;
- `step()` re-arms it at :103;
- `alarm(0)` clears it at the end of the phase, :110.

`step()` has three callers, all on the main thread:
- `put()` (:113-116), at every main-thread publish (:407, :412, :435, :542, :551, :556, :600, :660,
  :783, :805, :809);
- the store-file wait (:295);
- the switching loop (:357-359), only on a pass that sees `ceiling` move, or on any pass once `done`
  is set.

No reader, monitor or child calls it. Forked children inherit the handler but no alarm, and the
cold child installs its own handler (:720).

What bounds each case:

- **The loop's re-arms.** The loop itself is bounded: it ends once `done` is set and `seconds` have
  passed, and `done` follows a finite publish count.
- **A thread that never returns.** The joins, `waitpid` and the post-loop identity waits run with no
  re-arm, so any of them fires the window 60 s after the last step.
- **A main thread blocked in a call.** The alarm is process-wide and fires whatever that thread is
  doing. 53788d (a join) and 3b36a9 (a sleep) show it.

Probes. The script is `.scratch/detent/review-reader-switch-thread-identity-design/window-evasion.py`.
It applies each mutation in a `--fresh` checkout at 5e7f1d25, reads the pipe to EOF as ctest does,
and confirms in each build log that the mutation applied.

| Job | Mutation | Result |
|---|---|---|
| 261226-144229-6157bc | The publisher sleeps 1 h after setting ceiling 10. The main loop keeps passing. | `FAIL ... phase switch: no progress for 60 s` at 64.7 s. Pipe closed at 64.7 s. |
| 261226-144231-3f5d88 | One reader sleeps 1 h after 1000 lookup pairs. The publisher keeps progressing and the main thread keeps re-arming. | FAIL line at 110.5 s, after the read window ended and the join began. Pipe closed. |
| 261226-144233-37fbe5 | Control: pubstall plus a re-arm on every loop pass (`if (true)`). | No FAIL line by 150.6 s, and the pipe was still open. So the gate at :357 is what catches a stalled publisher, and 6157bc kills a mutation of it. |
| 261226-144235-2f2ea7 | pubstall under TSan with 4 spinning readers. | FAIL line at 70.6 s. Pipe closed at 70.9 s. TSan's deferred signals do not hide the window while readers spin. |

A stuck reader cannot evade the window. A stuck reader is caught at the join, at most 60 s after
the read window. The read window is bounded by the publish count.

### Risk 2: are the budgets gone, and does a slow run pass?

A grep at 5e7f1d25 finds no per-phase seconds, no `switch_budget`, no 4x multiplier and no
`progress_at` check. The go gate's 120 s and the store-file 60 s are also deleted.

What remains are step deadlines on constant work. Each is listed in the journal's sweep table:
- the 30 s waits: `wait_parked`, the reader's last publish, `await_started_gone`,
  `ListedThenGone::leave`, the fork poll and `cold_wait`;
- the cold child's `alarm(30)`;
- capacity's `took < 2s`, which is the property under test.

None of them scales with publish throughput, which was D3's class. On a host at load 23-37, the same
phases that failed in round 2 (9867a3: switch, forks and capacity, alone and 4 at once) all passed
in eccfe0 (forks 19-20 s, capacity 21 s, 4 at once). fadb2c progressed to 330 s.

### Risk 3: on a FAIL, are the children killed and the exit bounded?

`die()` (:62-68) SIGKILLs every tracked child and `_Exit`s. The handler makes only
async-signal-safe calls. Measured:
- the pipe closed at 60.5 s (3b36a9), 64.7 s (6157bc), 110.5 s (3f5d88) and 70.9 s under TSan
  (2f2ea7);
- nokill 353f74 keeps the pipe open, so the kill is load-bearing.

### Risk 4: do the fails-without jobs reach the test's own FAIL line?

Yes. All five ran the built binary and printed the test's own FAIL line: stall 53788d and 6596c1;
mutants e36dae, ebe8d5 and 33b1f7. The line numbers match each mutant's mutated check.

### Risk 5: A5's default, and soak16's load

The reader default is `env(..., 2)` (:263).

| Run | Slowest default total | Limit |
|---|---|---|
| Alone (eccfe0) | 175 s | 450 s |
| 4 at once (eccfe0) | 361 s | 450 s |
| In the suite (e1dd53) | 149 s | 450 s |

soak16 keeps 16 readers, 1000 publishes and 60 s.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| D3 | no | defect | this branch | Closed. The window bounds a stall and no longer bounds a phase. Slow but progressing runs pass on a loaded host, alone and 4 at once, and a 200,000-publish switch reaches 330 s with no FAIL line. | fadb2c; eccfe0; 8e336d; e1dd53 | | load sized for a lone run inside a shared suite | round 1 |
| D1 | no | gap | this branch | Still closed under the new mechanism. A hang ends with a FAIL line within about 60 s of the last step in every case tried: a main-thread join, a main-thread sleep, a publisher stall, a reader stall, and under TSan. | 53788d; 6596c1; 3b36a9; 6157bc; 3f5d88; 2f2ea7 | | a test that can outlive its budget | |
| N7 | no | nit | this branch | soak16 is a strict 10-minute check, and wall time is no longer bounded by the test. At eccfe0's alone rate (300 publishes in 70-73 s), 1000 publishes in each of the two switch phases come to about 480 s, plus a fresh configure and build. On a loaded disk it can hit its deadline with exit 124 and no FAIL line. | state.json soak16; eccfe0 T3 lines | The lead could raise soak16 to 20-30 minutes, or record its first run's time | | |
| N8 | no | gap | this branch | The quest's evidence has no test for the loop's gate (:357), which re-arms only on a ceiling move or once `done` is set. The stall mutants stall the main thread, not the publisher. My pair settles it: 6157bc fails at the gate, and control 37fbe5 hides the stall without it. | 6157bc; 37fbe5 | The journal could cite 6157bc (with 37fbe5 as its control) as A6's test of the gate | | |
| N9 | no | nit | this branch | A6's text reads "re-armed ... on each switching-loop pass, `done` set or not". Taken literally, that is the ungated re-arm, which 37fbe5 shows hides a publisher stall. The code is right and the text is loose. | quest A6; 37fbe5 | The lead's wording: "on each pass that sees `ceiling` move, and on every pass once `done` is set" | | |
| N10 | no | nit | this branch | The switching tail after the loop (:372-396) runs three 30 s step deadlines with no re-arm: the reader's last publish and two `await_started_gone` calls. If the macOS thread-list lag ran close to those deadlines, the window's generic line would fire before an identity wait could name its ids. The measured tails are small: margins pass at load 37. | test_reader_switch.cc:327, :383, :391 | Optional: a `step()` after the reader joins | | |

## Not run

- soak16 itself. It is deferred until after landing (N7).
- The window under ASan. TSan was the sanitizer at risk because it defers signals, and it passed in
  2f2ea7 and 6596c1. CI's ASan leg passed the 16-reader run in 121 s.
- macos-arm64 and macos-15 CI legs. They were cancelled or got no runner in 51971303972. A4 is
  judged at the landed commit after the merge-main.
- This review ran as a subagent of the lead, not as a session titled
  `detent · reviewer reader-switch-thread-identity design`.

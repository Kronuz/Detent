# reader-switch-thread-identity review: architecture

Commit: Detent:3233713a16e7469dc23cb8d73a7147e3ae3e3287 (code at Detent:a4734976)
Verdict: Rule the lead's stall watchdog: one 60 s no-progress window that the main thread re-arms at each publish and on each switching-loop pass. Delete the per-phase budgets, the 4x stress multiplier, `switch_budget` and the per-step publisher-progress check. Total time is bounded only by ctest's TIMEOUT, and that is shown by a measured whole-run margin, not enforced by a budget.
Date: 2026-12-26

I read the quest file, both design rounds (Detent:6c6b05c4, Detent:d3c635b3), the journal at
Detent:3233713a, `campaign status`, and test_reader_switch.cc, its CMakeLists.txt entry and
reader.md's T3 row at Detent:a4734976. I also read the round 2 probe logs 9867a3, 6f205c and
7ac857. I submitted no probes of my own: the existing jobs settle the design question, and the
fix's proof needs the fix.

## 1. The blocking rows

| Round | Introduced by the previous fix | Same class, new site | New | Proof gap | Already on main |
|---|---|---|---|---|---|
| pre-review (suite 2bd3f2 at f4b78d40) | 0 | 0 | 1: a 900 s ctest timeout. 16 readers starved the fsync-bound publisher | 0 | 0 |
| design 1 (64fdc30b) | 1: D2, 2 readers took the 16-reader sanitizer run away | 1: D1, per-step deadlines left the phase total and the joins unbounded | 0 | 0 | 0 |
| pre-review 2 (suite 9d42a9 at 710ed086) | 1: `FAIL phase switch past 105 s`. Fixed at 53bde45a by cutting 1000 publishes to 300 | 0 | 0 | 0 | 0 |
| design 2 (3233713a) | 1: D3, the fixed phase budgets from round 1 fail under shared load in 4 of 6 phases | 0 | 0 | 0 | 0 |

Three of the four rows have one cause. A wall-clock number was picked to fit a sample of the
host, and the next sample under load broke it: 900 s at 16 readers, 105 s at 1000 publishes, and
then 105/20/20/40/10 s at 300 publishes. D2 is closed and is not part of the loop.

## 2. The invariant the current shape cannot hold

A fixed number of seconds cannot bound a phase whose time is (publishes x one fsync-bound
publish). On this shared host a publish swings at least 4x with the I/O load of other holds.

- `phase()` (test_reader_switch.cc:102-111) arms `alarm(seconds)` once and never re-arms it, so
  the budget bounds the phase's total wall time.
- The budgets (:832 `max(105, SECONDS+45)`; :838-844 20, 20, 40, 10) are 1.1-2x a quiet run.
  Each phase's time follows its publish count: switch about 300 publishes, forks about 35,
  capacity 42 (the `change` growth is `truncate`, :782-783, so capacity is publish-bound and not
  write-bound).
- The same binary gave forks 3-5 s and capacity 5-9 s in 6f205c, and forks over 20 s and capacity
  over 10 s alone in 9867a3, minutes apart. Those failures put the slow rate at 0.57 s per publish
  or more (forks: 35 publishes in more than 20 s). That is only a lower bound, because each run
  died at its budget.

Every fix so far has changed the number: cut the load, or give more seconds. None of them changes
the fact that the number scales with the host and the bound does not. A fifth number would pass
one sample and fail the next one under load.

What the loop never needed is a wall-time bound at all. The two harms the quest names are
different things:

1. CPU share. The 930% CPU came from 16 spinning readers. The reader count fixes it (A5's 2
   readers), and a run blocked on fsync burns no CPU while it waits.
2. A hang. A wait or join that never returns. The hang is what needs a FAIL line, and a hang is a
   step that makes no progress, not a phase that takes long.

## 3. The design that ends it

### Deletion first: drop the watchdog and rely on ctest's TIMEOUT

The children already exit on their own once the parent dies. The publisher checks `getppid()` in
its go gate and on every publish (:273, :278). fork_child's child exits on EOF. The cold child
has alarm(30). stdout is unbuffered (:828), so a ctest kill keeps the last phase's line.
Deleting `phase()`, the watchdog and the budgets therefore ends D3 with no new code.

It costs this:

1. The joins of released threads have no bound but 900 s: parks :418, :437, :439, :459; forks
   :565, :578-579, :600, :611-612; the cold joins :749-752.
2. A product deadlock after a release, which is what T3's and T6's parks exist to catch, would
   burn a light slot for 900 s and end in `***Timeout` with no FAIL line.
3. It reopens the hang half of round 1's D1 and deletes A6 outright.

The deletion is a real option. It is not the smallest design that ends the class, because it
gives up a hang guard that costs almost nothing to keep.

### The design: keep the watchdog and bound the stall, not the phase

This adopts the lead's candidate with these changes.

1. **One window, re-armed on progress.** `phase(name, body)` arms `alarm(window)` with a fixed
   window of 60 s. A `step()` function calls `alarm(window)` again.

   The main thread calls `step()` at two kinds of site:
   - after each publish it makes: the `publish` lambdas and the direct `publish_json` calls in
     parks, forks, cold and capacity;
   - on each pass of the switching loop (:350) that sees `ceiling` move, and on every pass once
     `done` is set.

   The post-`done` read window is bounded by `seconds` alone, and the sanitizer legs set
   `SECONDS=60`. If those passes do not re-arm, a fast publisher followed by 60 s of reads trips
   the window. This is the one trap in the design.

   Re-arm from the main thread only. A re-arm in `get()` or in the reader threads would let
   spinning readers mask a main-thread join that hangs.

   The handler's message becomes `FAIL reader switch: phase <name>: no progress for 60 s`. The
   handler stays async-signal-safe, and `die()` still kills the tracked children.

2. **Delete what the window subsumes:**
   - the per-phase seconds (:832-844), including `switch_budget`;
   - the 4x multiplier for more than 2 readers (:103). One TSan or ASan publish at 16 readers
     takes about 0.1 s (CI 51935092179: 1000 publishes in about 120 s), far inside 60 s;
   - the publisher-progress CHECK (:346-357), which is the same bound written a second way.

   Keep the identity waits' own deadlines. A1 requires their messages to name the ids.

3. **Total time is bounded by ctest only:** TIMEOUT 900 for the plain entry and 1500 for the
   sanitizer entry. The default load is sized so that the slowest measured whole run is at most
   half its TIMEOUT. If it is not, lower the `DETENT_READER_SWITCH_PUBLISHES` default, which is a
   load knob (D152 allows it), and update reader.md's T3 row. The current lower bound of 0.57 s
   per publish x about 690 publishes is about 395 s, under 450 s. That bound is a floor and not a
   measurement, so the proof below has to measure it.

4. **N5 rides along.** Record `published` after the loop when it is unset. The sizing proof reads
   that number.

### What the next design reviewer must not reopen

Round 1's D1 asked for a slow but progressing publisher to fail before 300 s, and probe
d1e570/c2a594 encoded that. This design reverses that half on purpose: slow progress is a
healthy run on a loaded host, not a failure. c2a594 is retired as A6 evidence. The ruling should
say so, so the next round does not re-raise it.

### Tests that prove it

1. **Fails-without, deterministic.** Invert `phase-budget.sh` (switch with
   `DETENT_READER_SWITCH_PUBLISHES=200000` under `timeout 330`). The probe passes if no FAIL line
   appears before the outer timeout. c2a594 already shows the old behavior, `phase switch past
   105 s`, at Detent:a4734976. The fix must run to 330 s with no FAIL line.
2. **The hang still fails.** Run the stall mutant 7405f1ad (a join that never returns, at the head
   of parks) rebased on the fix. It must print `FAIL reader switch: phase parks: no progress` by
   about 60 s, both plain and under TSan (the 4219f2 script).
3. **Sizing on the shared host.** Run `phase-margin.sh` at the fix, alone and 4 at once, under a
   light hold, at a busy moment and at a quiet one. Extend it with a whole default run, alone and
   4 at once, because ctest bounds the run and not the phase. Every run must pass. The slowest
   whole run must be at most 450 s, and its `published in N s` lines give the measured rate.
4. **No regression.** The A1 mutants, A2, A3 and A7 jobs rerun at the fix, as they already do.

## 4. What lands now and what splits

Everything lands in this quest at the branch head. The change is about 20 lines in
test_reader_switch.cc and a sentence in reader.md's T3 row and in the CMakeLists.txt comment
("phase budgets summing to 300 s" becomes "a 60 s no-progress window per phase").

The lead rewrites two criteria in the ruling:
- A5 keeps the 2 readers and drops "every phase together finishes inside 300 s". In its place:
  the default run's slowest measured total, alone and 4 at once, is at most half of TIMEOUT.
- A6 becomes the window: every phase fails with a FAIL line after 60 s without a step. Its proofs
  are tests 1 and 2 above.

Nothing splits. soak16 is unchanged, and the window covers it at 16 readers with no multiplier.
A4 is judged after the merge-main. The red CI at Detent:3233713a was in macos-x86_64's authority
tests, outside this quest's file set.

## 5. Process causes

| Cause | Change that stops it |
|---|---|
| The converge ruling put a wall-time number ("every phase together finishes inside 300 s", A5 and A6) into the acceptance criteria before any loaded run had measured it. Round 1's Risk 4 said "no run has shown it". | A criterion bounds what the shared host meters (CPU share, through a thread count) and hangs (no progress). Wall time is a measured margin to the harness's timeout, never a budget the test enforces. |
| Sizing came from quiet samples: strict probe 876bda, the lone run 7ac857, one suite pass 146865. Each was counted as A5 met. | A timing-sensitive test's sizing proof runs in the shape the suite runs in: alone and 4 at once under light holds on the shared host (`phase-margin.sh`), at a busy moment and a quiet one. |
| A reviewer's proposed mechanism became the criterion, numbers included (round 1 D1's "budgets that sum to at most 300 s" became A6). | A ruling states the invariant (a hang ends with a FAIL line; a slow run does not fail). The contributor picks the mechanism, and the reviewer checks it against the invariant. |
| Eight heads queued evidence in 24 h, with 46 job-hours waiting (the status warning). Each round's numbers waited hours to be refuted. | The contributor iterates the sizing in its worktree under `quiet light` and submits one round when State is ready for review. |

Notes: this review ran as a subagent of the lead, not as a session titled
`detent · reviewer reader-switch-thread-identity architecture`.

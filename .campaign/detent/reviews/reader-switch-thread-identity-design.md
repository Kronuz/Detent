# reader-switch-thread-identity review: design

Commit: 64fdc30b744c69af2ce03637ee554a1365e27512
Verdict: CHANGES
Date: 2026-12-26

The ruling under review (converge, 2026-12-26): the class is "a test that can outlive its budget:
an unbounded wait, or a load sized for a lone run inside a shared suite"; the design is a deadline
ending in a FAIL line on every wait (30 s identity waits, a 120 s T3 start gate, 60 s publisher
progress), 2 readers by default, every phase inside 300 s, and the 16-reader stress as soak16.
Diffs since 64fdc30b (40864c07, 026265cd) touch only the journal.

## Evidence I relied on

- 261226-021701-2bd3f2 (suite at f4b78d40, 16 readers): test_reader_switch `***Timeout 900.21 sec`.
  Its log holds a single stderr line, `T3 after close: threads started since [] (before 1) ...`
  (log lines 608-609). The test's stdout lines (`T3: ...`, `ok`) are buffered and were lost with
  the kill.
- 261226-032606-876bda (phases.sh at c16e0cd7, strict, 16 readers): `PHASE switch rc=0 secs=95`.
  One T3 run alone, at 16 readers, takes 95 s.
- 261226-035402-8a4cce (A2 grep at 40864c07): done, exit 0.
- Still queued, not relied on: A1 fix and mutants (2c52b6, 257e28, 41e62c, 491fa2), A5 856a95,
  suite b53a43, CI at 026265cd.

## What I checked myself

- I read test_reader_switch.cc and thread_count.hh in full at 64fdc30b, plus the test's ctest
  registration, ci.yml, reader.md's T3 row and the soak16 check in state.json.
- Probe 261226-035949-d1e570, script
  `.scratch/detent/review-reader-switch-thread-identity-design/phase-budget.sh`. It runs `switch`
  with `DETENT_READER_SWITCH_PUBLISHES=200000` under `timeout 330`. Every publish is quick, so
  only a whole-phase deadline can end the run. The script exits 1 (`PROBE-FAIL phase budget`) if
  the phase outlives 300 s with no FAIL line, and 0 if a FAIL line ends it first. Expected result
  at 64fdc30b: exit 1. It is the fails-without check for D1's fix: it should exit 0 at the fix.
  It was queued when I wrote this review.

### Risk 1: every wait in the file

| Site | Wait | Bound at 64fdc30b |
|---|---|---|
| :82 hook park | spins until released | The test releases it, and any CHECK exits the process. Bounded by the main thread. |
| :88 wait_parked | park reached | 30 s, then a FAIL line |
| :228 publisher go gate (child) | `go` | 120 s, then `_Exit(3)`. The parent polls `waitpid(WNOHANG)` every 10 ms (:309) and does not hang, but it reports this as `publisher exited early: status 768` with exit 2, which is not a FAIL line (N1). |
| :242 store files | `selected`, `change` | 60 s, then a FAIL line |
| thread_count.hh ListedThenGone ctor | its threads start | Ends once they start. No external dependency. |
| ListedThenGone::leave | ids leave the list | 30 s, then a FAIL line |
| :276 reader's last publish | value reaches `publishes` | 30 s, then a FAIL line |
| :303 publish loop | `done` | 60 s per step without progress, then a FAIL line. The whole loop has no bound: up to `publishes` × 60 s (D1). |
| :317-319 reader and monitor joins | thread exit | Bounded by :276 and by lookups returning |
| :320 waitpid publisher | child exit | Runs after `done`, so it is bounded |
| :327, :335 await_started_gone | started ids gone | 30 s, then a FAIL line |
| :367, :386, :388, :408 parks joins | released thread exits | No deadline. Bounded only by product code returning (D1). |
| :455, :462 fork_child and ask poll | child reply | 30 s, then a FAIL line |
| :476 finish waitpid | child exit on EOF | Bounded: the child sits in read and exits on EOF, and a stalled child already failed in ask's poll |
| :512, :525-526, :547, :558-559 forks joins | released thread exits | No deadline (D1) |
| :584 cold_wait | ready flag | 5 s, then a FAIL line |
| :600 cold parent `alarm(60)` | whole mode | The parent installs no handler, so SIGALRM kills it with no FAIL line (N3). The child's alarm(30) at :663-664 prints its step. |
| :697-700 cold joins and waitpid | done, child exit | Bounded by cold_wait, the child's alarm and the parent's alarm |
| capacity | none | `took < 2s` check |

### Risk 2: the phase after the line in 2bd3f2

stderr is unbuffered and the line appears once. So `switching(root, false)` finished, and the
900 s ran out inside `switching(root, true)`, the switch_lagging_list phase. That phase's waits
are the T3 rows above.

64fdc30b bounds each step of that phase: a stalled publish fails at 60 s, and the go gate gives
up at 120 s. It does not bound the phase as a whole. A publisher that keeps making progress but
runs slowly, which is the 16-reader starvation the journal names (796 s), passes every step check
and still runs into ctest's 900 s. That run ends with no FAIL line and loses stdout (D1).

### Risk 3: 2 readers

The per-lookup checks are unchanged, so no check is loosened in the text. The contention the
suite exercises is lower.

reader.md:229 specifies T3 as "16 threads … TSan, and ASan with UBSan, clean". Today only CI's
sanitizer and Linux jobs run that configuration, through the suite's default. At 64fdc30b those
jobs run 2 readers.

soak16 is one macOS RelWithDebInfo run after landing. It does not set the `-O2 -g` flags D224
requires, so `NDEBUG` is defined, and it uses no sanitizer. The 16-thread sanitizer run therefore
happens nowhere. That is the gap D2 records.

### Risk 4: the 300 s budget

The T3 loop runs until `seconds` (60 s) even after `done` (:303), so the two switch phases cost at
least 120 s. Alone and strict at 16 readers, one switch phase took 95 s (876bda). The 281-698 s
in-suite times were publish starvation beside 16 spinners.

At 2 readers, 300 s looks reachable, but no run has shown it. Suite b53a43 is the measurement.
Note that A5's own job, 856a95, runs the binary alone, not inside `ctest -j4` (N4).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| D1 | yes | gap | this branch | The ruling's "every phase together finishes inside 300 s" is measured once, not enforced. The publish loop is bounded per step (:304-308) and not in total: up to 1000 × 60 s. The joins of released threads in parks and forks (:367, :386, :388, :408, :512, :526, :547, :559) have no deadline, and the cold parent's alarm (:600) dies without a FAIL line. A slow but progressing publisher, or a product hang after a release, still runs to ctest's 900 s timeout with no FAIL line. That is the class the ruling names. | test_reader_switch.cc:233-237, :303-314; probe 261226-035949-d1e570 | One mechanism instead of more per-site deadlines: a per-phase watchdog (`alarm` with an async-signal-safe handler that writes `FAIL reader switch: <phase> past N s` and `_Exit`s), with budgets that sum to at most 300 s. It replaces cold_forks' bare `alarm(60)`. Optionally align ctest's TIMEOUT 900 (CMakeLists.txt:17) with the budget. The test that proves it is probe d1e570, which must exit 0 at the fix. | a test that can outlive its budget | |
| D2 | yes | gap | this branch | After the default drops to 2 readers, the 16-reader T3 that reader.md:229 specifies under TSan and ASan with UBSan runs nowhere. CI's sanitizer and Linux jobs now run 2 readers. soak16 is one macOS run with no sanitizer and `NDEBUG` (no D224 flags), deferred until after landing. This narrows what the suite proves (D152). | test_reader_switch.cc:215; docs/design/reader.md:229; ci.yml:16-27; state.json soak16 cmd | The owner's or lead's call, with these options: (a) keep 16 readers on CI, whose runners are not a shared light hold, for example a CTest `ENVIRONMENT DETENT_READER_SWITCH_READERS=16` set when `$ENV{CI}` is defined; (b) run soak16 under the TSan and ASan presets as well, with D224's flags; (c) in any case, have reader.md T3's proof column name where the 16-thread run lives. Recommended: (a) and (c). | load sized for one place proven in another | |
| N1 | no | nit | this branch | When the go gate gives up (`_Exit(3)`), the parent reports `publisher exited early: status 768` and exits 2 with no `FAIL` prefix, so campaign's FAIL-line rule does not count it. | :310 | Prefix the line with `FAIL ` | | |
| N2 | no | nit | main | The phase lines (`T3: …` :323, cold :718, capacity :738, `ok` :790) go to buffered stdout. A timeout loses them, as in 2bd3f2, so the log cannot name the phase. | 2bd3f2 log:608-609 | Write them to stderr, or flush each one | | |
| N3 | no | nit | main | The cold_forks parent arms `alarm(60)` with the default SIGALRM disposition, so it dies by signal with no FAIL line. | :600 | Fold it into D1's watchdog | | |
| N4 | no | nit | this branch | A5 asks for the wall time inside a `ctest -j4` suite, but its job 856a95 runs the binary alone. | 856a95 spec | Cite suite b53a43's test time for A5 | | |

## Not run

- soak16 itself: whether its configure, build and 16-reader run fit its 10-minute strict hold.
  Alone, one switch phase at 16 readers took 95 s (876bda).
- Any timing at 2 readers inside a suite. That is b53a43's job, still queued.
- Sanitizer builds. Those are CI's.
- This review was run as a subagent of the lead, not as a session titled
  `detent · reviewer reader-switch-thread-identity design`.

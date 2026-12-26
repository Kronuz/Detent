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

## Round 2 (Commit: 3233713a16e7469dc23cb8d73a7147e3ae3e3287)

Commit: 3233713a16e7469dc23cb8d73a7147e3ae3e3287
Verdict: CHANGES
Date: 2026-12-26

The code head is a4734976. Commit 3233713a only touches the journal (`git diff --stat a4734976
3233713a`). The branch's code diff touches only tests/detent_reader/{test_reader_switch.cc,
CMakeLists.txt} and docs/design/reader.md.

### Evidence I relied on

- D1 (the per-phase bound): 261226-043108-c2a594, phase-budget.sh at a4734976. It printed
  `FAIL reader switch: phase switch past 105 s` and the probe passed. The stall mutant
  261226-043113-41ba9d (7405f1ad) printed `FAIL reader switch: phase parks past 20 s`. Child kill:
  261226-043810-da4c56 printed `children: pipe closed=True after 105.0 s (budget 105 s)`, and the
  lead's report has the nokill mutant keeping the pipe open for 130.5 s.
- D2 (16 readers under sanitizers): 5472ea (`sanitizer: DETENT_READER_SWITCH_READERS=16`, `plain:
  matches 0`, `A7 ok`). CI run 51935092179 at 3233713a passed linux-asan-ubsan (test_reader_switch
  120.88 s) and linux-tsan (121.37 s). The plain legs ran 61 s. The doubled time matches SECONDS=60,
  so the sanitizer legs did run the 16-reader, 1000-generation load.
- A3 suite 261226-043126-146865 (269/269) and A5 alone 261226-043123-7ac857. That run printed two T3
  lines, `300 generations in 67.9294 s` and `60.8115 s`, and `ok: 146.803 s`.
- 261226-043115-a6477c failed in its script (`os.killpg ... PermissionError`), before the test ran.
  da4c56 supersedes it, so the lead can waive it.
- CI at 3233713a is red, but not on this branch. macos-x86_64 failed test_authority_restart_wake and
  test_authority_history_ranges, both outside the file set, and macos-arm64 was cancelled.
  test_reader_switch passed on every leg; macos-x86_64 took 70.57 s. restart_wake is a known main
  flake (hunt.md:70, quest authority-restart-wake-timeout). A4 is judged at the landed commit after
  the merge-main.

### What I checked myself

I read test_reader_switch.cc in full at a4734976 and checked every wait, join and child process
against the class.

- Every site runs inside `phase()` (:102-111, :832-844). The parent's waits are each bounded by
  their phase's alarm. These are the joins in parks and forks (:418, :437, :439, :459, :565, :578-579,
  :600, :611-612) and the cold joins and waitpid (:749-752). The publisher's early exit (:358-361)
  now prints a FAIL line, and cold_forks' bare alarm is gone. The only code outside a phase is setup
  and the `ok` line, and neither waits.
- Every forked child also ends on its own once the parent dies, tracked or not. The publisher
  checks `getppid()` in its go gate and on each publish (:273, :278). fork_child's child sees EOF on
  `down` (:485). The cold child has alarm(30) (:715-716). The grandchild (:730) and check_parent
  (:760) exit at once. A watchdog that fires between `fork()` and `track()` therefore leaks no
  long-lived child. Alarms are not inherited across fork, so a child never fires the parent's
  watchdog.
- The watchdog handler does only async-signal-safe work: `write`, `kill` and `_Exit` over a
  volatile array.
- Probe 261226-075724-4219f2, script `tsan-watchdog.sh`. It runs the stall mutant 7405f1ad, built
  with `-fsanitize=thread`, as `READERS=16 parks`. It printed `FAIL reader switch: phase parks past
  80 s` at 81 s. So the watchdog fires under TSan, at the 4x budget.
- Probe 261226-075722-9867a3, script `phase-margin.sh`. It runs each phase alone, one after another,
  then each phase 4 at once, all at a4734976 under a light hold. The light hold shared the host with
  4 or 5 other light holds (suites and builds, load around 20 on 16 CPUs). Results:
  - Alone, switch and switch_lagging_list failed at 105 s, forks at 20 s and capacity at 10 s.
    parks took 5 s and cold 4 s, and both passed.
  - 4 at once, every switch, forks and capacity run failed at its budget. Every parks and cold run
    passed.
- Control 261226-091337-6f205c, script `cwd-control.sh`, minutes later on the same build. It runs
  parks, forks and capacity from the checkout and from $JOB_OUT, interleaved, two rounds. All
  passed: forks took 3-5 s and capacity 5-9 s, against a 10 s budget. The store's location is not
  the cause. The same phase on the same binary swings at least 4x with the host's state.

### Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| D1 | no | gap | this branch | Closed. Every phase runs under a watchdog that prints a FAIL line, kills the tracked children and exits. It fires at its budget, plain and under TSan. | c2a594, 41ba9d, da4c56, 4219f2 | | a test that can outlive its budget | |
| D2 | no | gap | this branch | Closed. The sanitizer entry sets 16 readers, 1000 generations and 60 s, and CI's ASan and TSan legs ran it at 121 s. reader.md's T3 row names both counts. | 5472ea; CI 51935092179 | | load sized for one place proven in another | |
| D3 | yes | defect | this branch | The phase budgets are sized to a quiet host. On this host's normal shared load, the default run fails with FAIL lines in 4 of 6 phases, even alone. The phases that fail are the ones that publish many generations: switch (300 publishes), forks (about 35) and capacity (about 43). The ones that publish few (parks about 12, cold 3) pass. The cause is that each phase's time is set by publish throughput, which is bound by fsync and swings 4x or more with the host's I/O load: forks took 3-5 s in one run and over 20 s in another; capacity took 5-9 s against its 10 s budget. Each budget is a fixed number of seconds, 1.1-2x a quiet run. At the slow rate (parks: 12 publishes in 5 s), the default run's roughly 690 publishes need about 290 s of publishing alone. So the ruling's three numbers, 300 generations, budgets summing to 300 s and one light share, are not consistent on this host. The watchdog turns the old timeout into a flake: a FAIL line instead of a silent 900 s run. The gate suite runs under exactly this load, and suite 146865 passing is one quiet sample. | 9867a3 (summary.txt: `PHASE forks alone-forks rc=1 secs=20`, `PHASE capacity alone-capacity rc=1 secs=10`, `PHASE switch alone-switch rc=1 secs=105`); control 6f205c (forks 3-5 s, capacity 5-9 s); test_reader_switch.cc:832-844, :257, :533-539, :803 | Size the budgets by the work, not by a quiet run's seconds. Recommended: (a) cut the suite's publish count, so the switch default and forks/capacity loops are a few dozen generations rather than 300 and 40, keeping the 1000 for the sanitizer legs and soak16 through the existing variables; and (b) give each phase a budget of a fixed part plus a per-publish allowance taken from the slow rate measured here (about 0.5 s per publish), with the default sum still at most 300 s. Alternatively, keep the per-phase watchdog as the hang guard only (a total well under ctest's timeout) and bound publish progress per step, as before. That is the lead's call under the ruling. The test that proves the fix is probe `phase-margin.sh` passing at the fix (alone and 4 at once, under a light hold on the shared host), alongside c2a594 and 41ba9d still printing their FAIL lines. | load sized for a lone run inside a shared suite | round 1 (047de0f4/53bde45a's fixed phase budgets) |
| N5 | no | nit | this branch | The T3 line prints `published in -1 s` whenever the publisher finishes after the `seconds` window, which is the case that matters for sizing. The loop condition (:350) sees `done` and exits before the body (:351) records `published`. 7ac857 printed -1 on both T3 lines. | 7ac857 log; :350-352 | Record `published` after the loop when it is still unset | | |
| N6 | no | nit | this branch | The journal's Next names 261226-043121-9ba5bd for D2. That job failed on the probe's regex; 5472ea is the passing job to confirm with. | journal Next 0 | Confirm D2 with 5472ea, and waive a6477c (a script error) | | |

D3's Class is the second half of the converge ruling's class. It is a blocking finding in a class
an earlier round on this lens had, so it reopens the converge item: an architecture review
precedes the next ruling (references/review.md, step 4).

### Not run

- phase-margin.sh at a fix: the next round's required probe, preferably at a busy moment and at a
  quiet one.
- The watchdog under ASan. TSan was the sanitizer at risk, since it defers signals, and it passed in
  4219f2. ASan does not defer signals.
- soak16 itself.
- This review was run as a subagent of the lead, not as a session titled
  `detent · reviewer reader-switch-thread-identity design`.

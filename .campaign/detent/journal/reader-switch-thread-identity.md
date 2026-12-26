# reader-switch-thread-identity: journal

State: waiting on jobs 261226-040658-f28bcd 261226-040703-bb318b 261226-040709-64e6b4 (A1 mutants primer/open/end), 261226-040714-9e388b (A1 fix), 261226-040625-7ef26c (A2), 261226-040628-6e43d0 (A6 probe phase-budget.sh), 261226-040632-0102e0 (A6 stall mutant), 261226-040636-9a89e0 (A6 plain parks), 261226-040640-461d67 (A7), 261226-040645-7658a6 (A5), 261226-040650-9d42a9 (A3 suite)
Quest: .campaign/detent/quests/reader-switch-thread-identity.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Fix e3de4df9: test_reader_switch waits on thread_ids (primer, post-open, mid/end settle); new hook variant switch_lagging_list (primer_lag + run_lag ListedThenGone). Mutants (count restored per site, local branches): mutant/detent/reader-switch-thread-identity-{primer,open,end}. e3de4df9 did not compile (mixed-type auto declarators, line 247); 233457-b508ba and suite 146726 failed on the build, not evidence. Fixed at 54a30fc4; mutants rebuilt with the same split. Failing check now prints `FAIL ...` (campaign counts a fails-without only with a FAIL line); mutants cherry-picked onto it; jobs 59c81a/907b9d did not count, resubmitted.

- A5 fix 64fdc30b: DETENT_READER_SWITCH_READERS defaults to 2 (was 16); wait on a stalled publisher (no new generation 60 s) ends with FAIL; the publisher child gives up waiting for go after 120 s; "ok" line prints total seconds and readers. Cause of the 900 s timeout: the 1000 publishes run only as fast as the publisher gets CPU beside 16 spinning readers (796 s seen once), twice now (switch + switch_lagging_list), plus the other phases. Mutant branches mutant/detent/reader-switch-thread-identity-{primer,open,end} rebuilt on 64fdc30b (same three mutations). Cancelled the superseded 914124 d26b63 adc50b 75539a. The timing probes (876bda...d956e3) stay queued as diagnostics at c16e0cd7/f4b78d40, not evidence.

- Design review CHANGES (D1, D2, N1; N2/N3 folded in), fix 047de0f4. Class (A6): a test that can outlive its budget. Mechanism: `phase(name, seconds, body)` in test_reader_switch.cc arms alarm() with a handler that writes `FAIL reader switch: phase NAME past N s` and `_Exit(1)`s; budgets switch 105 (seconds+45), switch_lagging_list 105, parks 20, forks 20, cold 40, capacity 10 = 300 s; a stress run (READERS > 2) gets 4x each. It replaces cold_forks' bare alarm(60) (N3); the publisher's early exit prints `FAIL reader switch: publisher exited early` (N1); stdout is unbuffered (N2). Sites, all under their phase's watchdog, each still with its own step deadline where it had one: switch/lagging: store-file wait 60 s, publisher go gate 120 s, reader last-publish 30 s, publisher progress 60 s, await_started_gone 30 s, ListedThenGone::leave 30 s, reader/monitor joins, waitpid; parks: joins (orig :367 :386 :388 :408), wait_parked 30 s; forks: joins (:512 :526 :547 :559), fork_child/ask 30 s; cold: cold_wait 5 s, joins, child alarm(30); capacity: `took < 2 s`. Each phase's test is the mutant stall (`mutant/detent/reader-switch-thread-identity-stall`: a never-returning join at the head of parks, runs `parks`, must print `FAIL reader switch: phase parks past 20 s`) and the review's probe phase-budget.sh (switch with 200000 publishes) for the switch phases; the other phases share the one `phase` function, so one value-checking mutant covers the mechanism.
- A7 (D2): tests/detent_reader/CMakeLists.txt sets ENVIRONMENT DETENT_READER_SWITCH_READERS=16 and TIMEOUT 1500 when CMAKE_CXX_FLAGS (+ build-type flags) match `fsanitize=`, else TIMEOUT 900 and no variable. reader.md T3 row names the 2-reader suite default and the sanitizer legs/soak16. Check script ~/.scratch/detent/reader-switch-thread-identity/a7.sh (two configures, `ctest --show-only=json-v1`). Mutants primer/open/end re-cherry-picked on 047de0f4. Soak16 at 16 readers gets 4x budgets (switch 420 s).

- Review findings: D1 -> A6 probe job 261226-040628-6e43d0 (the reviewer's d1e570 at 64fdc30b was cancelled before it ran; resubmitted at the fix); D2 -> A7 job 261226-040640-461d67. Stale round-1 jobs cancelled (257e28 41e62c 491fa2 2c52b6 856a95 b53a43); 8a4cce replaced by 7ef26c. N4: A5's time inside ctest comes from suite 9d42a9's test_reader_switch line; 7658a6 shows the default run's readers and seconds.

## Next

1. When jobs end: read each fails-without log (a FAIL reader switch invariant line, not a build error), the A5 run (readers 2, total s < 300) and the suite log (test_reader_switch time); fill Evidence from `campaign brief`.

- Suite 2bd3f2 (f4b78d40): test_reader_switch hit ctest's 900 s; only one T3 line printed (the lagging variant never finished or the old tail). The default run now does switch twice (60 s each) plus the old 281-698 s. Timing probes per phase at main vs head queued; if the lagging variant is the cost or hangs, shorten/fix it. No wait after T3 is unbounded: await_started_gone and leave() end at 30 s with a FAIL line.

## Blocked on

<What, and who decides. "Nothing" when nothing.>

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

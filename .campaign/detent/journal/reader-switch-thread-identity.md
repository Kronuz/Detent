# reader-switch-thread-identity: journal

State: ready for review (round 3 evidence in: every criterion but A4 met; design-lens re-review of the ruling's code is the lead's)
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

- Suite 9d42a9 (710ed086) failed: `FAIL reader switch: phase switch past 105 s`, ctest 418.98 s. Two causes, fixed at 53bde45a. (1) The watchdog's _Exit left the forked publisher alive; it held the stdout pipe ctest reads until its 120 s go gate/its publishes ended. Now `track`/`untrack` record each forked child (publisher, fork_child, cold child) and every failing exit goes through `die(code)`, which SIGKILLs the tracked children when run in the main process (CHECK, the watchdog, publisher-exited-early); the publisher also exits when `getppid()` changes (go gate and each publish). (2) Sizing: 1000 generations took 95 s (probe 876bda, 16 readers, strict) to 115 s and 324 s (older suite runs) with the publisher paced by CPU and fsyncs, so the 60 s of reading was never the bound; 1000 publishes does not fit 105 s under a loaded -j4 suite. Defaults are now 300 generations / 30 s / 2 readers (a load knob); budget = max(105, SECONDS+45); the "ok"/T3 lines print `published in N s`. CMake ENVIRONMENT for the sanitizer legs sets READERS=16, PUBLISHES=1000, SECONDS=60 (A7 check updated to require the three, and no DETENT_READER_SWITCH_ variable on the plain entry). soak16 must add `DETENT_READER_SWITCH_PUBLISHES=1000 DETENT_READER_SWITCH_SECONDS=60` to its command line: lead, please add them to the deferred check. reader.md T3 row updated. Mutants rebased on the new code: primer 6390886b, open 473c23d5, end 4a907b1b, stall 7405f1ad; new nokill (kill and getppid removed) for the child-kill test; script children.py (reads the pipe to EOF like ctest; switch with PUBLISHES=200000; passes only if the phase FAIL line appears and the pipe closes within budget+8 s).

- Round 3 (architecture review Detent:5c00f57b, ruling Detent:1a6fbd23; D3 of the design re-review 2). `phase(name, body)` arms one 60 s window (`alarm`); `step()` re-arms it from the main thread only: in `put(writer, rev)` (every main-thread publish: parks, forks, ten(), cold, capacity, both capacity writers), when the switch store's files appear (the child's first publish), and on each switching-loop pass that sees `ceiling` move or that runs once `done` is set (the SECONDS read window). The handler prints `FAIL reader switch: phase <name>: no progress for 60 s` and `die(1)`s (kills the tracked children). Deleted: the per-phase seconds, the 4x multiplier, `switch_budget`, the publisher-progress CHECK. N5: `published` is set to the loop's elapsed time when `done` came after the last pass. CMakeLists.txt comment and reader.md T3 row: "a 60 s no-progress window per phase"; TIMEOUT alone bounds the run.
- Class sweep, "a fixed number of seconds for work whose time follows publish throughput" (every fixed wall-clock bound left in test_reader_switch.cc):

| Site | Bound | Now |
|---|---|---|
| `phase()` budgets (switch/lagging max(105, SECONDS+45), parks 20, forks 20, cold 40, capacity 10) | phase wall time | deleted: the 60 s no-progress window |
| `phase()` 4x for READERS > 2 | multiplier | deleted |
| `switch_budget` | 105 s | deleted |
| switching loop `CHECK(now - progress_at < 60s)` | publish stall | deleted: a `ceiling` move re-arms the window |
| store-file wait (`selected`, `change`) 60 s | the child's first publish | deleted: the window; `step()` when they appear |
| publisher go gate 120 s (child) | parent setup | deleted: the parent's window kills the child (`die`), `getppid()` covers a dead parent |
| reader last-publish wait 30 s (reader threads) | one refresh after publishing stops | stays: constant work, a step deadline with its line |
| `await_started_gone`, `ListedThenGone::leave` 30 s | identity waits | stay (A1: they name the ids) |
| `wait_parked` 30 s | a thread reaching its hook | stays: constant work |
| `fork_child`/`ask` poll 30 s | the child's refresh of a publish already made | stays: constant work |
| `cold_wait` 5 s | a thread reaching a hook | 30 s, the value of every other step deadline (a 5 s bound was sized to a quiet host) |
| cold child `alarm(30)` | the child's constant steps | stays: its own process; the parent's waitpid is under the window |
| capacity `took < 2s` | open and first read of a 1 GiB `change` | stays: the property under test (lazy mapping); 368-424 us locally, about 5000x margin |
| read window `seconds`; sleeps 100/250/50/10/5 ms | durations and delays | not bounds |

- Code 70dd3971. Mutants rebuilt on it: primer 89e2096b, open c0b12077, end 302d2418, stall 8220ef5b (7405f1ad's join), switchstall 0479f172 (main thread sleeps after `go`, publisher alive; children.py), nokill 6469cdea (switchstall + die() without the kill + publisher without getppid()). Scripts in ~/.scratch/detent/reader-switch-thread-identity/: stall.sh, budget-inverted.sh (phase-budget.sh inverted), margin.sh (phase-margin.sh plus the whole default run alone and 4 at once; fails on a FAIL line or a whole run > 450 s), children.py (now expects the window's line within 60+15 s), a7.sh.
- Local switchstall check: `FAIL reader switch: phase switch: no progress for 60 s`, pipe closed after 60.5 s.
- Local (light, single runs, worktree build): default run passes, `ok: 72.4 s, 2 readers`, T3 `published in 28.8 s` and `28.4 s` (300 generations); stall mutation (7405f1ad's join) at parks: `FAIL reader switch: phase parks: no progress for 60 s`, rc 1 after 61 s.

- Round 3 results (all read whole): A1 fix 970c55 passes (`ok: 30.7 s`, T3 published in 27.1 s); mutants primer e36dae and open ebe8d5 `FAIL ... line 311`, end 33b1f7 `line 391`. A6: stall plain 53788d and TSan at 16 readers 6596c1 print `FAIL reader switch: phase parks: no progress for 60 s`, rc 1 after 60 s and 61 s; budget inverted fadb2c ran to the 330 s kill (rc 124) with no FAIL line; children 3b36a9 pipe closed after 60.5 s, nokill 353f74 pipe still open at 100.7 s (fails as it must). A7 c55584 ok. A2 5bdb10 ok.

- Margins (A5): eccfe0 at a busy moment (load 23-37): phases alone switch 129 s, switch_lagging_list 130 s, the rest 2-6 s; 4 at once switch 215-221 s; whole default run alone 175 s, 4 at once 360-361 s; pass. 8e336d at a quieter one (load 8-15): switch 58/69 s alone, 124-125 s x4; whole run alone 84 s, 4 at once 253-261 s; pass. No FAIL line in any run. Margin 2's first try 747e33 did not run (slot moved, exit 125); my `job rerun` of it also reran eccfe0 (4dcf8b) and chained 3e3c67 after it: both cancelled, resubmitted as 8e336d. Suite e1dd53: 269/269, test_reader_switch 149.4 s.
- CI at ab203536 (run 51971303972): only macos-x86_64 failed, test_authority_restart_wake (outside the file set); the run at 3233713a failed the same leg in test_authority_history_ranges and test_authority_restart_wake. Lead's, judged after merge-main (architecture review section 4).

## Next

0. Lead: design-lens review of round 3 (code 70dd3971); confirms D2 = 261226-073953-5472ea at a4734976 (N6) and 261226-095410-c55584 at this head; D3 = 261226-095401-fadb2c (budget inverted) with margins 261226-095413-eccfe0 and 261226-140338-8e336d. soak16 needs DETENT_READER_SWITCH_PUBLISHES=1000 DETENT_READER_SWITCH_SECONDS=60.
1. A4 after the lead's merge-main; the macos-x86_64 authority failures predate this round.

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
| A1 | 261226-095340-970c55; fails without: 261226-095343-e36dae, 261226-095346-ebe8d5, 261226-095349-33b1f7 (and round 2's 261226-043058-4a967b, 261226-043100-d2c694, 261226-043103-411671) |
| A2 | 261226-095352-5bdb10 |
| A3 | 261226-095421-e1dd53 |
| A4 | <CI at 5e7f1d257cd6: failed: CI (failure)>: macos-x86_64 test_authority_restart_wake, outside the file set; after merge-main |
| A5 | 261226-095421-e1dd53, 261226-095413-eccfe0, 261226-140338-8e336d; soak16 deferred (lead) |
| A6 | 261226-095401-fadb2c, 261226-095404-3b36a9; fails without: 261226-095355-53788d, 261226-095358-6596c1, 261226-095408-353f74 (and 261226-043113-41ba9d) |
| A7 | 261226-095410-c55584 |

Examined: 261226-095430-747e33 (did not run: slot moved), 261226-140323-4dcf8b and 261226-140323-3e3c67 (cancelled, duplicates of my rerun); round 2's 261226-043115-a6477c (children.py killpg bug, superseded by 3b36a9/353f74), 261226-043121-9ba5bd (a7.sh plain-configure bug; 5472ea is its passing rerun), 261226-075722-9867a3 (the review's probe at round 2: the budgets it refuted are gone). c2a594 retired by the ruling.

## Result

test_reader_switch waits on thread identities (A1, round 1) and its watchdog bounds stalls, not phases (round 3, code 70dd3971): one 60 s window per phase, re-armed by the main thread at each publish (`put`), at the switch store's first publish and on each switching-loop pass that sees `ceiling` move or runs after `done`; a stall prints `FAIL reader switch: phase <name>: no progress for 60 s` and kills the forked children. Deleted: per-phase budgets, the 4x multiplier, switch_budget, the publisher-progress check, the store-file 60 s and go-gate 120 s. Numbers: the stall mutant fails at 60 s plain and 61 s under TSan at 16 readers; a progressing 200,000-publish switch runs to the 330 s kill with no FAIL line; the watchdog closes ctest's pipe 60.5 s into a stall (nokill: still open at 100.7 s). Margin to the 900 s TIMEOUT: slowest whole default run 361 s, 4 at once at load 23-37 (175 s alone); 261 s 4 at once at load 8-15 (84 s alone); T3's 300 publishes take 27 s locally, 58-72 s alone and 140-182 s 4 at once on the shared host (0.09-0.6 s per publish). Docs: docs/design/reader.md T3 row, tests/detent_reader/CMakeLists.txt comment. Open: A4 (macos-x86_64 authority tests), soak16.

## Rulings I made

- Round 3: the window re-arms also when the switch store's files appear (the child's first publish): progress by the ruling's own measure, and without it the setup before the first `ceiling` move ran on the phase-start arm.
- The go gate's 120 s and the store-file wait's 60 s are deleted, not kept beside the window: the parent's window kills the child, getppid() covers a dead parent; one stall bound per main-thread wait.
- cold_wait 5 s -> 30 s, the value of every other step deadline; reader last-publish, wait_parked, fork poll, cold child alarm and capacity's `took < 2s` stay (constant work, or the property under test). Table in Doing.
- children.py keeps a check that the window kills the publisher (A6 "kills the tracked children"), at a switchstall mutant, with nokill as its fails-without.

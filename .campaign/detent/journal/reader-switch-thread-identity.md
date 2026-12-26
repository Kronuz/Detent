# reader-switch-thread-identity: journal

State: waiting on jobs 261226-004333-914124 261226-004338-d26b63 261226-004342-adc50b 261226-004346-75539a 261226-002903-a21988 + timing probes (main: 876bda switch, feb850 parks, f531e2 forks, 9744d5 cold, 37c3cd capacity; head: a265dc switch, 760958 switch_lagging_list, aaae3a parks, f705ab forks, 213a83 cold, d956e3 capacity, all 261226-0326xx); suite 261226-021701-2bd3f2 timed out (900 s) in test_reader_switch
Quest: .campaign/detent/quests/reader-switch-thread-identity.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Fix e3de4df9: test_reader_switch waits on thread_ids (primer, post-open, mid/end settle); new hook variant switch_lagging_list (primer_lag + run_lag ListedThenGone). Mutants (count restored per site, local branches): mutant/detent/reader-switch-thread-identity-{primer,open,end}. e3de4df9 did not compile (mixed-type auto declarators, line 247); 233457-b508ba and suite 146726 failed on the build, not evidence. Fixed at 54a30fc4; mutants rebuilt with the same split. Failing check now prints `FAIL ...` (campaign counts a fails-without only with a FAIL line); mutants cherry-picked onto it; jobs 59c81a/907b9d did not count, resubmitted.

## Next

1. When jobs end: read each fails-without log (mutant built, assertion failed, not the build; 59c81a/907b9d/7f5ad0 = primer/open/end mutants, 396fad = fix A1, a21988 = A2, 03dcca = suite), fill Evidence.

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

# agent-store-crash-tail: journal

State: waiting on jobs 261226-041120-914a12 261226-041124-eec807 261226-041131-8c7517 261226-041134-918e89 261226-041136-44ffdb 261226-041139-1df178 261226-041142-e3eac8 261226-041145-ebe582 261226-041148-064112 261226-041151-c3b53b
Quest: .campaign/detent/quests/agent-store-crash-tail.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Cause (A1, local profile; idle 28-31 s total, same test spent 765 s in catch-up under load): no sleeps, no
  fsyncs (sync calls are replaced by the model); the test is syscall-bound on the real directory and scales with
  contention. Phases idle (s): first 6.4, first rebuilt 6.2, catch-up 9.2, repair 6.7; loaded (job 261226-004349-923a44): 197.5, 87.1, 480.9.
  Sampled share at base (14.5k samples): Recording::reconcile 47% (a full directory scan with lstat + open/read/close of every file
  at every event, twice per fsync event), restore 18%, after_power_cut 12%, fingerprint (sha256 of every file per case) 4%.
- Fix: reconcile reads through held descriptors (fstat + pread), names inodes from readdir, one scan per sync event;
  restore uses open/write/close and mkdir 0700 (no chmod/ofstream); fingerprint keys by bytes, no sha. Same events and cases.
  Idle one run: 31 s -> 15 s (CPU 15 s). Counts identical at the fix: 57572 cases, 948 distinct, 131 republished, 53 repairs.
- Commits 36355dbd, 8d197b24. A3 suite 261226-025831-607621 passed (269/269).
- Round 2: the first A2 jobs (261226-025842-0ddf9d main, 261226-025845-590fc9 fix) ran to exit 0 but quiet invalidated both (CPU speed limit 66%, exit 124): superseded, their numbers are a hint. Redesigned: tests/support/crash_tail_ab.sh runs five concurrent copies beside a real `ctest -j8` of the suite (minus this test and reader_switch), one round per job, 4 jobs per side (labels a-d, 20 runs per side), strict --behavioral (a correctness run with its own p100 <= 300 s assertion at the fix; main is only recorded, a copy not done in 400 s is logged). Main's test files are swapped in by `git show e33da1f0:...` for the base build. A dry run at the fix (light, beside other agents' suites): p100 186 s, counts identical (57572 cases, 948 distinct, 131 republished, 53 repairs, 0 violations). A1: `profile` mode, one idle run with a stack sample, at both sides.
- Jobs (all strict behavioral, tagged A1,A2 except profile = A1, at c3b80261): profile fix 261226-041120-914a12, base 261226-041124-eec807; A2 fix a-d 261226-041131-8c7517 -041136-44ffdb -041142-e3eac8 -041148-064112; A2 main a-d 261226-041134-918e89 -041139-1df178 -041145-ebe582 -041151-c3b53b.

## Next

1. When the A1/A2 jobs finish: fill the cause table (phase waits idle vs under suite load, sample shares), paste brief's Evidence table, write Result and docs note.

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

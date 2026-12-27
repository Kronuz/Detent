# hunt-ctest-mutant-builddir: journal

State: ready for review
Quest: .campaign/detent/quests/hunt-ctest-mutant-builddir.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Base confirmed locally: two mutants back to back configure the same .scratch/build-ctest-mutant (macOS verdicts stay right, ns mtimes; the FreeBSD F8 stale-build needs whole-second mtimes). The check is ~/.scratch/detent/hunt-ctest-mutant-builddir/ab.sh (shim cmake logs each -S/-B; asserts verdicts and two distinct build directories).
- Fix: ctest_mutant.sh builds in a fresh mktemp -d .scratch/build-ctest-mutant.XXXXXX, removed on exit; CTEST_MUTANT_BUILD still names a caller-owned directory (kept, as ctest_mutant_check.sh passes). Arguments and exit codes unchanged. Local run: ab.sh FAILS at base, PASSES with the fix, .scratch left empty.

## Next

1. Wait on the A1 fails-without, A1 and A2 jobs; paste their ids into Evidence.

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
| A1 | fails-without with the fix reverted to base 0f4ec028 (ab_mutant.sh): job 261227-004204-6a74c4 (log: both runs configure .scratch/build-ctest-mutant; a plain-base job, 261227-003303-a27056, was cancelled as superseded by the fix); passing at fix 015bdfe9: job 261227-003307-2121ef |
| A2 | job 261227-003311-6072d8 (fails-without: tests/detent_authority/test_founding_mutant_in_place.patch killed by test_founding) |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- A fresh directory per run, not one keyed by patch: keying by patch/target would still reuse a build when the same mutant is rerun after a source edit under equal mtimes. Cost: every run is a full build of its target (no incremental reuse); the quest asks for it.

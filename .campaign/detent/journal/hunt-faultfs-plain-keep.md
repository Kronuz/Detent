# hunt-faultfs-plain-keep: journal

State: ready for review
Quest: .campaign/detent/quests/hunt-faultfs-plain-keep.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Cause: types.h `inode::flushed()` and `lose_unsynced()` measure/revert lost pages against `durable`; in macOS plain mode a push stages bytes (`staged.back()`) the crash may keep, so keep both over-loses pages (every page differing from `durable`) and reverts them to bytes older than the pushed ones. file.h's keep path also sets dirty=false, so a crash ignores the staged bytes.
- Test: test/model_test.cc "macOS plain: a failed sync with keep loses only the pages that differ from the pushed bytes", committed alone at faultlab 850e5ba (fails-without commit). Fix: `inode::base()` (staged.back() else durable) used by both.
- Overlap check: xapiand hunt-faultlab-at-mark touches test/faultfs_test.cc only; mine is model_test.cc, types.h, file.h: no overlap.

## Next

1. Lead: review.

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
| A1 | fails-without (result: 24 of 24 whole-epoch rows fail at the mutant, `model_test.cc:561: v == a`) 261227-000436-4b99ea (mutant commit faultlab 2ecf8f3 = head with types.h/file.h reverted to 850e5ba, ref refs/mutants/plain-keep; earlier submissions at 850e5ba cancelled unrun as superseded; the test must fail; locally 24 of 24 whole-epoch rows fail with base() only, all pass with the dirty fix too: GREEN 0 failures at 22bcb28) |
| A1 (round 2) | fails-without 261227-002848-fa933e at mutant cfd9031 (0159c48's code, all modes); passing 261227-002850-d26ef0 at head 35004c5 |
| A2 | CHANGELOG.md "2026-12-26 / Fixed" in faultlab at 22bcb28 |
| A3 | suite 261227-002853-eb62e3 at 35004c5 (22bcb28's 261227-000105-9e4853 passed 18 of 18) |

## Result

<When the round's jobs pass (cause: keep measured pages against durable and set dirty=false, so plain-pushed bytes were over-lost and a crash that kept the point dropped them; fix: inode::base() + dirty while staged differs; docs: CHANGELOG): what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

## Review round 2 (correctness CHANGES, F1 F3)

- F1 (class: keep's baseline is the newest ordered bytes; sites: macOS plain push, ordering point on Linux full/plain and macOS full): test `a failed sync with keep after an ordering point keeps the ordered bytes reachable, in every mode` (3 modes x 24 seeds x 3 crash shapes, values per sector, `v == a` whole and after a later successful sync); CHANGELOG corrected (full mode changes). Mutant faultlab cfd9031 = head 35004c5 with types.h/file.h at 0159c48 (ref refs/mutants/plain-keep-2).
- F3: passing model_test job --for A1 at the head.
- F2: the lead's hunt row, not done.

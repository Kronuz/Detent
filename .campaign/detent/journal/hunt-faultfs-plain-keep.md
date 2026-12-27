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

1. Submit the fails-without (850e5ba), campaign verify --for A3, then wait on the jobs.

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
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

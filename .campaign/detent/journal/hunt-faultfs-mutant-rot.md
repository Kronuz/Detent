# hunt-faultfs-mutant-rot: journal

State: waiting on jobs 261227-084545-b14003 261227-084555-2d7bb6 261227-084602-19c209
Quest: .campaign/detent/quests/hunt-faultfs-mutant-rot.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Cause: core.h's capture line moved to core_snapshot.h:219 (Core::handle(LocalCheckpoint)) and became make_unique<FrozenCheckpoint>(FrozenCheckpoint(...)); search matched 0 times. Fixed search+replace (same text as driver_mutants.py:205). Script already fails loudly: main() sys.exit("mutation point of NAME found N times, not C") on a count mismatch (observed at 69ae47a, exit 1).
- Locally checked (no build): all 5 mutants apply at the fixed head. Expected killer: consensus_checkpoint_encoder (frozen_capabilities requires capture->size()==3).

## Next

1. Submit A1 (fails-without), A2, A3 jobs; wait.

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

- Left driver_mutants.py alone (not in the file set).

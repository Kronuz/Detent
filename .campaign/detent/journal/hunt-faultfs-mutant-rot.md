# hunt-faultfs-mutant-rot: journal

State: ready for review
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

1. Lead: land (CI run 52125087215 on the pushed branch; main needs merging).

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
| A1 | job 261227-091415-43fd1c (passes when killed; consensus:0c67c79); earlier fails-without run 261227-084545-b14003: the mutant applies to core_snapshot.h and consensus_checkpoint_encoder fails ("trusted capture retains full suffix without copying") |
| A2 | job 261227-084555-2d7bb6: all 5 mutants apply, exit 0 |
| A3 | suite job 261227-084602-19c209: 248/248 passed |

CI run: 52125087215 (branch pushed).

## Result

test/faultfs_mutants.py: checkpoint-drops-suffix now targets core_snapshot.h's Core::handle(LocalCheckpoint) capture line (the code moved from core.h and became make_unique<FrozenCheckpoint>), same meaning (suffix count 0). Killed by consensus_checkpoint_encoder. No other mutant had rotted. The script already exits non-zero ("mutation point of NAME found N times, not C") when a search text is missing, so no change was needed there. Open: driver_mutants.py has its own copy (applies; not in my file set).

## Rulings I made

- Left driver_mutants.py alone (not in the file set).

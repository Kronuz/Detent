# hunt-faultfs-dirty-rules: journal

State: waiting on jobs 261227-160301-7b5211 261227-160305-ba0e04 261227-160309-e7f09b 261227-160313-c209bd 261227-160316-19ebde
Quest: .campaign/detent/quests/hunt-faultfs-dirty-rules.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Fix at faultlab:b3a0c6c (branch pushed): both dirty rules become `dirty = !staged.empty()`
  (file.h keep, types.h `drop_unstaged`). Test: faultfs_test "a failed sync keeps every pushed epoch
  reachable, behind a newest one equal to the durable bytes". Docs: crash-model.md (failed plain
  sync paragraph), CHANGELOG 2026-12-27.
- Mutants (pushed under refs/mutants/hunt-faultfs-dirty-rules/): `both` 7b85d0a (both rules back),
  `keep-only` cf97c16 (file.h rule back), `drop-only` 8d537b4 (types.h rule back). Locally the test
  fails at both (262 failures) before submitting jobs.

## Next

1. Jobs: A1/A2 passing at head, A2 fails-without at `both`, `keep-only`, `drop-only`; A4 verify.
2. Paste brief's Evidence table; Result.

## Blocked on

Nothing.

## Outcome set derivation (which rule each image follows)

Model: crash-model.md "What `crash` draws". Scenario (macOS plain): `o` durable; write x,
sync_data (epoch 0 pushes x, orders); write o, sync_data (epoch 1 pushes o); failed sync.
- "A failed plain sync drops the unsynced bytes and reads back what the drive holds, the last push":
  a failed sync un-pushes nothing, so the file stays dirty exactly as without the fault, and the
  crash draws are the same: "Epochs: one coin per ordering point until the first lost one".
- Epoch 0 lost (whole=0): old=durable `o`, now=as_of(0)=`x`; "Sectors: a coin per sector, old
  or new": each sector x or o; policy epochs=none, sectors=fresh gives `x` whole (checked by value).
- Epoch 0 kept, 1 lost: base=`x`, now=`o`: each sector x or o.
- Both kept: base=`o`=now, so `o`. Never `b` (a write after the last push, lost by keep and dropped
  by drop).
A fault therefore allows the same images as no fault; the test also checks seed-by-seed equality
with the no-fault images.

## A3 sweep: readers of `staged.back()` (include/faultlab/faultfs)

- file.h:233 (keep dirty): FIXED, tested only the newest entry.
- types.h:212 (`drop_unstaged` dirty): FIXED, same.
- types.h:132 `base()`: SOUND. The newest bytes a crash cannot take back; staged epochs ascend, so
  the newest push is what a failed sync reads and what keep's lost pages revert to; older entries
  stay in `staged` for crash's `as_of`.
- types.h:209 `drop_unstaged` current: SOUND. Reads see the last push (documented).
- types.h:216-217 `stage`: SOUND. Merges into the entry of the same epoch; epochs only grow.
- types.h:224 `settle`: SOUND. A device flush makes the newest bytes durable and clears all entries.
- filesystem.h:343-344 `order_pushed`: SOUND. Looks at the entry at this epoch; pushes stage at
  `marks_.size()`, the highest epoch, so it is the back when present.
Also read, not `staged.back()`: file.h:221 (a persisting sync: staged cleared, dirty from
`unmapped`) is sound. Left as found, outside this class: after a keep fault a file with mapped
(`unmapped`) sectors and nothing staged is clean (pre-existing, see the review's Not run).

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261227-160301-7b5211 (faultfs_test at b3a0c6c) |
| A2 | fails-without at both 261227-160305-ba0e04, keep-only 261227-160309-e7f09b, drop-only 261227-160313-c209bd |
| A3 | journal sweep above |
| A4 | suite 261227-160316-19ebde |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

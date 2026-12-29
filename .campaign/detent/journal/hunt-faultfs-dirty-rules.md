# hunt-faultfs-dirty-rules: journal

State: ready to land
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

| Criterion | Evidence |
|---|---|
| A1 | jobs: 261227-160301-7b5211 (faultfs_test at faultlab:b3a0c6c, 35 cases ok, GREEN) |
| A2 | jobs: 261227-160301-7b5211; fails without: 261227-160305-ba0e04 (both rules reverted, 262 failures), 261227-160309-e7f09b (keep rule only, 131), 261227-160313-c209bd (drop rule only, 131) |
| A3 | [manual] lead checked the sweep (A3 sweep section) against include/faultlab/faultfs at b3a0c6c, 2026-12-29 |
| A4 | jobs: 261227-160316-19ebde (suite at b3a0c6c) |

## Result

Cause: after a failed sync both dirty rules read only the newest staged entry (file.h keep:
`staged.back() != durable`; types.h `drop_unstaged`: `current != durable`). With the newest push
equal to the durable bytes and an older one different (macOS plain: x, sync_data, o, sync_data,
failed sync), the file went clean and epoch 0's `x` became unreachable.

Fix (faultlab:b3a0c6c): both rules are `dirty = !staged.empty()`: a failed sync un-pushes
nothing, so the file stays dirty as without the fault. Test: faultfs_test "a failed sync keeps every
pushed epoch reachable, behind a newest one equal to the durable bytes": 4 crash policies x 64
seeds = 256 images per run, for keep and drop, with and without a write after the last push (1024
images). Checks: each image 8192 bytes of only x/o sectors (never b); epochs=none,sectors=fresh
gives `x` whole in all 64 seeds; all-epochs and none/old give `o`; some image mixes x and o; with no
write after the push, every image equals the no-fault image seed by seed. Mutants fail it: both
rules back 262 checks, keep rule only 131, drop rule only 131 (each half has its own
fails-without). The sweep above rules the other `staged.back()` readers sound.
Docs: docs/mechanisms/crash-model.md (a failed plain sync un-pushes nothing), CHANGELOG.md
(2026-12-27). Open: a keep fault on a file with only mapped (`unmapped`) sectors stays clean
(pre-existing, outside this class). Branch pushed; CI not run at head.

## Rulings I made

- The test lives in faultfs_test.cc (the quest's wording), not model_test.cc where the sibling keep tests are.
- Three mutants (both, keep-only, drop-only) so each half of the fix has its own fails-without.

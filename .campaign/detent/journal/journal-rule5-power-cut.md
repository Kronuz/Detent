# journal-rule5-power-cut: journal

State: waiting on jobs 261201-163918-0fbf46 261201-163922-204a90 261201-163925-07157d 261201-163943-c3e444
Quest: .campaign/detent/quests/journal-rule5-power-cut.md (the lead's; never edit it)

## Doing

Option (c) (msg-1): coverage. Code worktree journal at quest/detent/journal-rule5-power-cut,
journal:8adb6e1 and journal:bc4ea96 (not pushed yet; pushed once the jobs are queued).

- A1: `lost_bound_test first_open` now ends each of the first open's cuts 18 ways (16 crash seeds,
  keep-nothing-unsynced, keep-everything) and compares each reopen's status and bound to the uncut
  open's by value, in full mode. Six layouts, 92 cuts, 1,656 crash outcomes; the second reopen runs
  on every sixth seed and the two policy crashes. 20 s in Debug on an idle machine.
- A2: mutant `open-record-before-table` in `test/mutants.py` (settle moved after the open record
  in `TurnLog`'s constructor); mutants.py's run bound is now 180 s.
- A3: `docs/mechanisms/lost-bound.md` "The first open's cuts" holds the cut table and plain mode's
  262 of 3,312 (260 louder, 2 a shorter prefix); CHANGELOG line added.
- A4: suite, ASan and CI by `campaign verify` and the push.

## Next

1. Jobs: A1 Debug run, A2 fails-without, `campaign verify --for A4`; push.
2. Reviewer, then the lead lands.

## Blocked on

Nothing. One note for the lead: `lost_bound` has the suite's default `TIMEOUT 30` in
CMakeLists.txt (outside this quest's file set); `first_open` takes about 20 s in Debug unloaded, so a
loaded runner or ASan may need `TIMEOUT 120` there.

## Messages

- msg-1: answered: option (c) done as above.

## The first open's cut points (A2's table, at main)

Layout "gap, later turn" (two groups in two table slots, 17 mutations), each operation named by
trace job 261201-162053-51ba40. "Dropped turns" (one slot) has 12: remove, create, write, sync,
replace, sync_directory for the table, then the same six log operations.

| Cut after | Operation done | Durable (full mode) | Reopen reports (full mode) |
|---|---|---|---|
| 0 | nothing | the damaged log; the old table | the log still shows the damage (no open record): the same verdict, recomputed and stored |
| 1-6 | remove, create, write `groups-569.pending`; remove, create, write `groups-dbd.pending` | as above; pending files are removed at open | as above |
| 7-8 | sync each pending file | the pending bytes | as above |
| 9-10 | replace slot 569, then slot dbd | renames not yet durable: a crash keeps none, either or both | each slot holds the verdict or not; the log still shows the damage, and a stored bound supersedes only what the damage names at or below it: the same verdict |
| 11 | sync_directory: the table commit | the verdict, in the table | the table's verdict, the log's damage agreeing: the same |
| 12-15 | create, write, sync, sync_directory the new segment | the verdict; an empty new segment | the same |
| 16 | write the open record | the verdict; the open record or not | the damaged epoch may now be an earlier one, whose rule-5 damage no longer shows; the table holds the verdict: the same |
| 17 | sync the open record (the uncut open) | everything | the same |

Before the fix (journal 900a11a) the log's six operations came first and the table commit last:
cuts 6-16 had the open record and no verdict, 11 of 17 (261201-161621-95e7ca).

In plain mode (macOS) the table's fsync and directory fsync persist nothing at a power loss, and
the segment change's F_BARRIERFSYNC orders namespace changes, not the open record's later write:
the open record can survive without the table's renames (cut 16), option (b)'s window.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261201-163918-0fbf46 |
| A2 | 261201-163922-204a90 (fails-without) |
| A3 | `docs/mechanisms/lost-bound.md` at journal:8adb6e1; plain-mode numbers from 261201-162038-6faa76, cut trace from 261201-162053-51ba40 |
| A4 | 261201-163925-07157d (suite), 261201-163943-c3e444 (ASan+UBSan); CI after the push |

Probe sources: `/Users/kronuz/code/Kronuz/Detent/.scratch/detent/journal-rule5-power-cut/`.

## Result

Test, mutant and docs at journal:bc4ea96 (see Evidence).

## Rulings I made

- Full flush mode is the quest's crash model (Detent opens full; faultfs's default). Plain mode is
  documented, not fixed: its macOS power-loss promise is a prefix (sync-mode.md).
- The second reopen runs on seeds 0, 6, 12 and the two policy crashes only, to keep the test near
  20 s (every outcome still reopens once and is compared by value).
- The mutant is a single-replacement in `mutants.py` spanning the constructor's lines so the
  settle call moves after the open record's write; the A2 job inverts mutants.py's exit
  (`! python3 test/mutants.py ...`) so it is a fails-without.
- Multi-loop hosts need no separate cut: each driver's recovery settles before that driver's own
  open record, and a cut between drivers leaves the later logs untouched.

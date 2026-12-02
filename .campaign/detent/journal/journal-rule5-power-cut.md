# journal-rule5-power-cut: journal

State: blocked on lead: F2 is already fixed at main (journal-bound-first-open, journal:870382d); drop, or re-scope to plain mode
Quest: .campaign/detent/quests/journal-rule5-power-cut.md (the lead's; never edit it)

## Doing

Step 1 (reproduce at main) done: F2 does not reproduce at journal main 0163834 in full flush
mode. The quest duplicates journal-bound-first-open (landed at journal:a2d65da; the fix is
journal:870382d), which made the table commit precede the open record. No code until the lead
rules below.

## Next

1. Lead rules on "Blocked on": option a, b or c.
2. (b) only: the plain-mode design table-first (lifecycle table in docs/mechanisms, design check), then A1-A5.
3. (c) only: the 18-outcome crash loop into `first_open`, the cut table into lost-bound.md, a mutant for A1/A3.

## Blocked on

The lead. A1 ("the job also fails at main") cannot hold in full mode: main already orders the
verdict before the open record. Step 3's decision was made and landed by journal-bound-first-open:
the table commits before the record.

Facts (jobs at journal 0163834 unless named):

- The review's own probe (`open_cut_probe.cc`, unchanged): 0 of 17 cuts disagree with MODE=two
  (261201-161557-bb5115) and MODE=one (261201-161608-cc2cb2). At journal 900a11a, the commit
  before the fix 870382d: 11 of 17 disagree, `damaged 0` and both groups `stored`
  (261201-161621-95e7ca, failed by design), the review's number.
- A stronger sweep (`first_open_crash_probe.cc`: `lost_bound_test first_open`'s six layouts, each
  cut ended 18 ways (16 crash seeds, keep-nothing-unsynced, keep-everything), two reopens each):
  0 of 1,656 crash outcomes disagree in full mode (261201-161635-34fa46).
- The same sweep under macOS plain flush mode, Xapiand's default (journal sync-mode.md; Xapiand
  D177): 262 of 3,312 reopens disagree (261201-162038-6faa76). 260 are louder than the uncut open
  (`bounded` reopens `lost`: the table shard's plain fsync did not persist). 2 (one crash outcome,
  "gap, later turn, zeroed", cut 16, outcome 13) are silent: both groups `stored` with next 2,
  where the uncut open bounds both at 3. The open record survived and the table's renames did
  not, and zeroed sectors (lost writes) show only through a later turn of the newest epoch. This
  is inside plain mode's stated promise on a macOS power loss ("each group keeps a prefix of its
  log, or is reported lost").

Options:

- (a) Drop as done: `campaign set journal-rule5-power-cut status=dropped into=none reason="F2
  landed as journal-bound-first-open, journal:870382d"`; answer Xapiand's msg-555 with jobs
  161557, 161621 and 161635, and the plain-mode outcome as a fact. Cost: nothing changes.
- (b) Re-scope to plain mode: the verdict survives a macOS plain power loss. Either the open
  record carries the bounds and losses (it then survives exactly when the record that hides the
  damage does; turn-log bytes change, D43), or the table commit before the open record makes a
  full sync in plain mode too (one F_FULLFSYNC per open that finds damage). A1 then fails at main
  under plain mode. New criteria; the owner's plain-mode promise widens.
- (c) (a) plus coverage: land the 18-outcome crash loop in `first_open` and the cut table in
  lost-bound.md; A1's fails-without at a mutant (settle after the open record) instead of at main.

Recommendation: (a). Full mode, the crash model Detent opens, is fixed and swept. If Xapiand wants
rule-5 damage to survive a plain-mode power loss, (b) with the full sync before the open record
(no format change, paid only on an open that finds damage), as a new quest with its own criteria.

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
| A1 | none: a fails-without at main is impossible in full mode (Blocked on) |
| A2 | the table above, backed by 261201-161635-34fa46 and 261201-162053-51ba40 (not yet in the repository) |
| A3 | none |
| A4 | none |
| A5 | none |

Probe sources: `/Users/kronuz/code/Kronuz/Detent/.scratch/detent/journal-rule5-power-cut/`
(`run_probe.sh` and `open_cut_probe.cc` copied from the review's scratch; `first_open_crash_probe.cc`
and `trace_probe.cc` are `test/lost_bound_test.cc` at 0163834 with a wider crash loop, an optional
`PLAIN=1`, and a trace). Failed jobs named: 261201-161621-95e7ca (the reproduction before the fix),
261201-162038-6faa76 (plain mode).

## Result

Nothing landed. F2 is fixed at main in full mode; plain mode keeps one silent outcome in 1,656.

## Rulings I made

- Full flush mode is the quest's crash model (Detent opens full; faultfs's default). Plain mode is
  reported, not fixed: its macOS power-loss promise is a prefix (sync-mode.md).
- Multi-loop hosts need no separate cut: each driver's recovery settles before that driver's own
  open record (`TurnLog`'s constructor), and a cut between drivers leaves the later logs untouched.
- A re-partition with rule-5 damage reads the old logs without an open record and stores bounds
  and losses before its layout commit (`Host::repartition`): no window.

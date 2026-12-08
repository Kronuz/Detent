# journal-running-cut: journal

State: waiting on jobs 261208-125717-413726 261208-125725-0099ec 261208-131818-42e0e8 261208-131528-34b23d 261208-131540-95db1a
Quest: .campaign/detent/quests/journal-running-cut.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 under D198 (option A): member 2 in journal; member 1 is completion-plain-data-barrier's
and faultlab-plain-data-barrier's (this quest lands after them).

Done (journal branch, not pushed: see Rulings):
- journal:df3b706, ac9d2ce: `journal_turn_log_power_flushed` (T9's workload, plain, device
  flushed before turn 30 of 60, a cut after each later mutation; each group keeps what it held at
  the flush, no damage). Red until both members land (1,693 of 2,951 cuts at journal:ac9d2ce,
  261208-113114-a833dc).
- journal:331ca11, 8c9e116: A1 in docs/mechanisms/record-order.md, L1's row, "L1: a turn and the
  next, in plain mode" and "The class".
- journal:6aa7ec3: member 2. `TurnLog::reclaim` ends with `order_files_and_directory({})` in place
  of `sync_directory()` (one ordering point per reclaim; the same call in full mode and on Linux).
  `journal_turn_log_power_reclaim`: the flushed sweep with each turn's barrier ordered by the
  test's IO (`TurnIO`, as D198's sync_data does), so it isolates member 2 at the current pins.
  record-order.md: the fixes' L1 (D198) and L5 rows, the class's fixes, the Tests note;
  CHANGELOG.md. Mutant: journal:b92ce5e (`mutant/journal-running-cut/reclaim-sync`, the
  reclaim's trailing `sync_directory()` restored).
- journal:ca9d559 (round 2, after D198's landings): CMakeLists.txt pins completion 9289796 and
  faultlab 1704d84 (both mains; their own task/allocators/completion pins agree with journal's).
  sync_mode_test's `follows` (msg-1): a plain macOS turn barrier is exactly one F_BARRIERFSYNC
  (was: plain requires a bare fsync); a plain publication still requires an fsync and never
  F_FULLFSYNC. `table()` unchanged (it compares completion's sync_call with faultlab's call_for,
  both moved together). record-order.md "The class": one paragraph on why `preallocate`'s create
  needs no ordering point (review N1). CHANGELOG: the pin entry. turn_log.h untouched.
- journal:811d0ce (lead's message after the gate suite 261208-125727-9e83a1 failed, 186/187:
  journal_completion's 6 native-count FAILs, native=0 fallback=10). Cause, by completion's code:
  342e103 "Run every macOS primitive on the woken worker" (in the 9289796 pin) runs every macOS
  primitive on BsdCompletionQueue's worker, so `native_*` stays 0 there; journal still issues
  Read/Write primitives. completion_test now reads, on macOS only, the file primitives the queue
  accepted (per-kind counters: Read, Write, Sync, SyncData, FreeBSD's AIO set) as native and the
  rest as fallback, and checks that nothing ran natively; Linux and FreeBSD keep the queue's
  counts unchanged. Mutant journal:656a5b5 (`mutant/journal-running-cut/sync-artifact-read`): an
  artifact read done outside the queue.

Diagnosis (A1): reproduced at strata:a6e6973b with journal by --ref at the dump branch
(261208-112537-3eec46: k 0 coin seeds 3, 4, 5, the reviewer's 3 FAIL of 216). After strata's
journal flush, turns 15-18 sit in the drive's cache; the checkpoint record's ordering point
precedes turn 16, nothing orders 16, 17 and 18 among themselves (macOS plain `sync_data` is a bare
`fsync`). The cut keeps sector 4 as turn 18 wrote it and sector 3 as turn 15 did, so turn 16 is
incomplete before complete turns: rule 6 damage, block 1's manifest names group 5 through 17,
group 5 bounded at 17 and lost, though durable through 15.

The class, by experiment (mode-blind scratch commits, never landed):
1. A turn's write after the previous turn's barrier (L1): ordering after each barrier leaves 14 of
   3,911 cuts (261208-113117-dc8a90).
2. The first write into a recycled segment after `reclaim`'s rename (L5): its trailing
   `sync_directory` orders nothing in plain mode; a cut keeps the write, drops the rename, every
   group lost (dump 261208-113943-cefc2f). Ordering both: 0 of 4,076 (261208-114154-ad0399).

Scratch branches in the worktree (local, never pushed): `scratch/running-cut-dump` (599f5b7, the
JOURNAL_DUMP instrumentation), `scratch/running-cut-ordered` (7a61a21), `scratch/running-cut-ordered-dump`
(fae98f4). Probe scripts: the worktree's `.scratch/detent/journal-running-cut/` (`running_cut.sh N`
runs the reviewer's running-cut with journal from `$JOB_REF_JOURNAL`; `DUMP="K END SEED..."` adds
dumped single cases).

## Next

1. Read round 2's jobs (ids under Evidence) whole (grep FAIL); fill A2-A4 rows from `campaign brief`.
2. N2 (optional, review): a `reopen` mode in turn_log_power_test.cc; not taken this round (outside
   the review's accepted scope: pins, test table, docs).

## Blocked on

Nothing. msg/ruling: the lead ruled option A (D198 in PLAN.md): member 1 moves to completion's
`sync_call` and faultlab's `call_for` (quests completion-plain-data-barrier,
faultlab-plain-data-barrier); this quest adds member 2 in journal and pins both when they land.
Done as ruled: member 2 at journal:6aa7ec3, completion and faultlab untouched.

msg-1 (lead: sync_mode_test encodes plain macOS sync_data as fsync): done at journal:ca9d559.
`follows` now requires a plain turn barrier to equal {F_BARRIERFSYNC}, a literal check of D198's
value beside the existing `sync_call` equality; no other check changed strength (the publication
window keeps "has fsync, no F_FULLFSYNC"). `table()` needed no edit: it reads both libraries'
tables, which moved together.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | `docs/mechanisms/record-order.md` at journal:8c9e116: L1's row, "L1: a turn and the next, in plain mode" and "The class" (the fixes' rows follow the lead's ruling) |
| A2 | 261208-125714-d6c22a (strata:a6e6973b running cut 64 seeds, journal ca9d559 + completion 9289796 + faultlab 1704d84: 1,728 cases, 0 FAIL, 0 "lost this group"; journal 811d0ce differs only in test/completion_test.cc); fails without: 261208-125717-413726 (same command, journal 804b671 + completion 9ca83cc + faultlab 86f9ce0) |
| A3 | 261208-115129-5d51b7 (reclaim sweep at journal:6aa7ec3: 0 of 3,911 cuts lose a group, 0 failures), 261208-115137-d0280a (fails-without at the mutant journal:b92ce5e: 14 of 3,911 cuts, all at 512-byte blocks, seeds 3, 6, 7, lose every group; 28 FAIL lines); `flushed` at the pins: in the suite job 261208-131816-6df97f |
| A4 | 261208-131816-6df97f (gate suite at journal:811d0ce: 187 of 187 passed, 0 FAIL), pending: fails without: 261208-131818-42e0e8 (journal_completion at the mutant journal:656a5b5), 261208-125725-0099ec (strata:a6e6973b refound crash seeds 1-41 plain, journal ca9d559 + its pins) |

Other jobs examined (probes, no criterion): 261208-125727-9e83a1 (gate suite at journal:ca9d559: 186/187, journal_completion 6 FAIL, the macOS native counts; fixed at 811d0ce), 261208-131528-34b23d and 261208-131540-95db1a (journal_completion at ca9d559 with completion 2d5217a and 718aa37: attribution, queued), 261208-131524-448574 (cancelled by the tool: superseded by 34b23d; resubmitted as 95db1a), 261208-115151-742d93 (the suite at journal:6aa7ec3 without the flushed sweep: 186 of 186 passed, 0 FAIL), 261208-112356-c077eb (the dump's first build, a
compile error in the dump), 261208-112537-3eec46 (the reproduction with the dump),
261208-113114-a833dc (flushed test at the head, fails as expected), 261208-113117-dc8a90,
261208-113943-cefc2f, 261208-114154-ad0399 (the ordering experiments), 261208-113102-4723b6
(cancelled: it had superseded a833dc's first submission 261208-113058-1b7c89).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- A2's strata side is strata:a6e6973b (the reviewer's commit with strata's close and checkpoint
  flushes, quest strata-close-flush-both-devices): at strata:941e2e7a the probe also shows 19
  strata-side "index is older than the journal" FAILs that journal cannot remove.
- Not pushed in round 1: `journal_turn_log_power_flushed` failed until member 1 landed. Round 2
  pins it and pushes.
- A2's and A4's strata jobs pass completion and faultlab by --ref (FETCHCONTENT_SOURCE_DIR_*):
  strata declares completion and faultlab before journal, so its own pins (9ca83cc, 0d1d33d) win
  over journal's and a journal ref alone would test the old barrier. The pass jobs use journal
  ca9d559 with its pins; the fails-without uses journal 804b671 with its pins (completion 9ca83cc,
  faultlab 86f9ce0): each run is a journal commit with the stack it pins.

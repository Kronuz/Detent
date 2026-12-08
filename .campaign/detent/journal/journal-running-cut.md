# journal-running-cut: journal

State: blocked on lead: where a plain turn is ordered after the previous one (options A-D under Blocked on)
Quest: .campaign/detent/quests/journal-running-cut.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Stopped at the fix: its first half is outside journal's file set (see Blocked on).

Done so far (journal branch, not pushed: see Rulings):
- journal:df3b706, ac9d2ce: `journal_turn_log_power_flushed` (A3's test; T9's workload, plain,
  device flushed before turn 30 of 60, a cut after each later mutation; each group must keep what
  it held at the flush, no damage). Fails at the head: 1,693 of 2,951 cuts lose a group or report
  damage (261208-113114-a833dc).
- journal:331ca11, 8c9e116: A1 in docs/mechanisms/record-order.md, L1's row and the section "L1: a
  turn and the next, in plain mode" with "The class".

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

1. On the lead's ruling: under A, this quest pins the completion and faultlab change, adds member
   2's ordering point (`reclaim`: `order_files_and_directory({})` in place of its trailing
   `sync_directory()`), updates L1/L5 and The fixes, then the round: A2 (`running_cut.sh 64` at
   strata:a6e6973b, journal by --ref; fails-without at 804b671), A3 (flushed test; fails-without
   at a mutant removing member 2's point, and at the pre-pin faultlab for member 1), A4 (verify).

## Blocked on

Lead (a contract and another repository's code): where member 1's ordering point lives. The
journal cannot tell plain from full through `IO`, and the cheap place is completion's.

- A (recommended). completion: on macOS plain, `File::sync_data` (`SyncSite::data` in
  `sync_call`) issues `F_BARRIERFSYNC` in place of `fsync`: still one call per turn, and the barrier
  then orders each turn ahead of every later write, which recovery's rule 6 and manifest rule
  already assume. Full mode and Linux unchanged. faultlab: `call_for(data, plain, macos)` =
  `barrier_fsync`, a push that closes an epoch. This quest: the pins, member 2 (journal-side; same
  calls in full mode and on Linux, one barrier per reclaim on macOS plain), docs, tests. Cost to
  measure in completion's quest: `F_BARRIERFSYNC` against `fsync` per plain turn.
- B. journal alone, mode-blind: an ordering point before every turn's write (covers both
  members). Full mode pays a second `F_FULLFSYNC` per turn (about 20 ms each on this host,
  completion's commit-barriers.md), Linux a directory fsync per turn. Not recommended.
- C. journal with the mode: B only in plain mode, the mode from a new completion `IO` query or a
  journal option the consumer sets again: two calls per plain turn and a second place naming the
  mode.
- D. recovery reads a plain reorder as a torn tail: needs the mode at recovery, drops rule 6's
  lost-write detection, changes what plain mode promises. Not recommended.

No format change in any option.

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
| A2 | <no evidence yet> |
| A3 | <no evidence yet> |
| A4 | <no evidence yet> |

Other jobs examined (probes, no criterion): 261208-112356-c077eb (the dump's first build, a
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
- Not pushed: the branch adds `journal_turn_log_power_flushed`, which fails until member 1's fix
  lands, so a push now only starts a red CI run on the shared runners.

# split-consensus: journal

State: waiting on jobs 261226-174826-48cdb1 261226-174828-779f5d 261226-174830-d76b0f 261226-174832-94f1bb, CI
Quest: .campaign/detent/quests/split-consensus.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 1 (consensus worktree, base consensus:dde8c7e): step 1 of SPLITTING's class restructure on
  Core, Worker, Driver, HostTransport (outline.py maps in each commit message, scratch copies in
  Detent/.scratch/detent/split-consensus/*.map) and on test/simulation_test.cc's Simulation
  (1,012-line body, found by docs/dev/class_sizes.py; its definitions stay in the same TU). Mutant
  tables retargeted by a scratch tool (Detent/.scratch/detent/split-consensus/tools/
  mutant_retarget.py). docs/dev/splits.md: the verdicts and layout. Probe build 261226-173416-faf4d8 at consensus:4055424: exit 0 (its log, cut at 116 of 140 links, shows no error).

## Next

1. Read the round's jobs (A2 split_check, A5 class_sizes and fnsizes_diff, selfcontained, A4 verify
   and CI) and fill Evidence from `campaign brief`.

## Blocked on

Nothing yet (see the test-split ruling below for a scope question to the lead).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | `docs/dev/splits.md`: "Each flagged file's verdict" (see the Result) |
| A2 | 261226-174826-48cdb1 (split_check --members, base consensus:dde8c7e), 261226-174832-94f1bb (selfcontained) |
| A3 | <the lead reads the split> |
| A4 | CI at consensus:4055424 (pushed; suite gate is CI's macos-arm64, D57) |
| A5 | 261226-174826-48cdb1, 261226-174828-779f5d (class_sizes), 261226-174830-d76b0f (fnsizes diff) |

## Result

<pending>

## Rulings I made

- Pieces are named with the header's name as prefix (core_lease.h, transport/host_transport_rpc.h),
  as the repository already does (checkpoint_encoder.h, snapshot_channel.h). One-line definitions
  stay in the class (`keep-one-line: yes`). Every multi-line definition moves.
- A piece under ~100 lines joined its neighbor: Worker's checkpoint members (72) went into
  worker_checkpoint.h with the maintenance that stores them; worker_close.h (92) stays its own.
- Outside the file set (include/**, test/**, CMakeLists.txt), all a consequence of the moves:
  docs/dev/ (splits.md, fnsizes_diff.sh, class_sizes.py; splits.md the lead named) and
  tools/mutants.sh, whose Core mutants now apply to the one Core header holding each search
  (`mutants.sh --check`: all 17 apply). Without it the mutant suite stops applying.
- Mutant tables follow the bodies: 176 edits retargeted to their piece with the indentation the move
  removed; driver_mutants closed-table-only's recover edit takes the definition's new head;
  faultfs_mutants takes a list of edits (store-fence-unnamed's two matches now sit in two pieces).
  driver_mutants.py check: all 45 apply. Pre-existing at main (not mine, reported): 10 mutant edits
  already do not apply at consensus:dde8c7e (mutant_commit stuck-ignores-drain, stuck-never-fails,
  refuse-newest, no-hand-off, rpc-no-drain, data-unbounded, control-unbounded; admission_mutants
  redial-at-deadline, remove-keeps-links; faultfs checkpoint-drops-suffix).
- test/simulation_test.cc's Simulation lives in an anonymous namespace of one TU, so its definitions
  move right after the class in the same file, grouped under a comment line per mechanism, keeping
  `inline`. split_check warns on each of its 51 ("moved to a source file, no longer inline"): the
  definitions keep `inline` and the anonymous namespace, so linkage is unchanged; fnsizes covers
  inlining.
- SPLITTING's "a split waits until no open branch edits the file": checked 2026-12-26, no open
  consensus branch is ahead of main on any flagged file.
- Test files: verdicts in docs/dev/splits.md. Three are multi-mechanism suites marked "to split"
  (groups_test 3,874, worker_test 3,281, consensus_test 2,150); their split is not in round 1.
  Lead: land round 1 and take those three as a follow-up quest (recommended), or extend this quest
  with a round 2.

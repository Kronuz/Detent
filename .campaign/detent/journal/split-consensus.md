# split-consensus: journal

State: blocked on lead: A5's Release fnsizes diff is not empty (Clang's inlinehint on `inline` out-of-class members); CI 52027238643 running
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

1. On the lead's ruling on Blocked on (1): add the fnsizes explanation to docs/dev/splits.md (or
   take the ruled alternative), push, and rerun A5's fnsizes job only if code changes.
2. Read CI run 52027238643 (A4) to its end.

## Blocked on

1. A5 asks for a Release fnsizes diff "with no change"; job 261226-174830-d76b0f (Release, LTO,
   7 binaries, base consensus:dde8c7e vs consensus:4055424) shows changes. Cause, proved by probe
   261226-180155-6aec7b on the emitted IR: Clang gives a function whose declaration says `inline`
   the `inlinehint` attribute and an in-class definition none (lone_voter, reads_at_commit,
   begin_retirement, leader_node, token: no-inlinehint at the base, inlinehint at head). The
   out-of-class definitions must say `inline` (one definition rule in a header; SPLITTING step 1),
   so Clang's inliner raises their threshold and inlines more. GCC marks in-class definitions
   declared-inline, so it should see no difference. __text, base -> head: consensus_test
   921,344 -> 923,648 (+0.25%), rpc_host_test 779,157 -> 780,901 (+0.22%), groups_test
   1,821,456 -> 1,830,720 (+0.51%), driver_test 1,319,632 -> 1,329,232 (+0.73%), simulation_test
   1,203,168 -> 1,212,048 (+0.74%), driver_close_test 1,412,800 -> 1,426,512 (+0.97%),
   worker_test 1,869,568 -> 1,896,064 (+1.42%). Driver (a template, no `inline` added) changed only
   where it inlines Core and Worker callees. Options: (a) accept, the difference explained in
   docs/dev/splits.md (recommended: it is the hint `inline` means, the size cost is under 1.5% of
   test-binary text, and nothing in the shape can drop it); (b) accept after a timing A/B on
   bench/ (flow_bench, transport_idle) at both commits; (c) no portable way keeps the class shape
   and drops the hint (`constexpr` instead of `inline` changes code). Either way SPLITTING's
   "inline, as it was in the class" holds for the language, not for Clang's inliner: worth a line
   in cpp-libraries docs/SPLITTING.md (owner's doc, not mine).
2. Scope: three test suites are marked "to split" in docs/dev/splits.md (groups_test 3,874,
   worker_test 3,281, consensus_test 2,150) and are not split in round 1. Recommended: land round 1,
   split those in a follow-up quest; or extend this quest with a round 2.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | `docs/dev/splits.md`: "This page gives each flagged file its verdict and lists the pieces." (three test suites "To split by topic", Blocked on 2) |
| A2 | 261226-174826-48cdb1 (split_check --members, base consensus:dde8c7e: 0 errors, 51 warnings answered under Rulings), 261226-180158-2d1076 (selfcontained: 66 headers ok) |
| A3 | <the lead reads the split> |
| A4 | CI at consensus:4055424 (pushed; suite gate is CI's macos-arm64, D57) |
| A5 | 261226-174826-48cdb1 (split_check --members: 5 classes, 487 definitions moved), 261226-174828-779f5d (class_sizes: largest body 813, peers.h's Peers); fnsizes 261226-174830-d76b0f failed: Blocked on 1 |

Other jobs examined: 261226-174832-94f1bb (selfcontained, refused: build-sc never built; rerun with
--build), 261226-175950-404b08 (selfcontained failed: asio and OpenSSL not on the include path for
the 19 transport headers; rerun 2d1076 passes), 261226-175941-263c4e (probe, script bug; rerun
6aec7b), 261226-173416-faf4d8 (probe build at consensus:4055424, exit 0), 261226-173041-13e239 and
261226-173047-6a34dc (cancelled, superseded).

## Result

Round 1 at consensus:4055424 (6 commits): Core 2,040 -> 576-line body (10 mechanism headers),
Worker 1,432 -> 367 (7), Driver 1,259 -> 389 (5), HostTransport 1,794 -> 501 (6, transport/), test
Simulation 1,012 -> 167 (same file); no class body over 1,000 lines (largest 813). Moves only:
split_check --members 0 errors; all 66 headers compile alone. Mutant tables retargeted (176 edits);
tools/mutants.sh --check 17/17, driver_mutants check 45/45. Layout and verdicts:
docs/dev/splits.md. Open: Blocked on 1 (fnsizes) and 2 (test suites), CI.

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

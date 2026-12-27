# split-consensus: journal

State: ready for review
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

1. Read CI on consensus:5544017 to its end (A4); a red job there that also fails on main is the
   lead's (see Evidence A4).
2. The A/B and the splits.md text are done; nothing else open.

## Blocked on

Nothing. msg-1 (lead's ruling of 2026-12-26) answered: 1. the inlinehint explanation is in
docs/dev/splits.md ("What a Release build changes": cause, probe 261226-180155-6aec7b, the __text
deltas of 261226-174830-d76b0f), consensus:a7e00ca; the strict A/B with its A/A band is queued
(Evidence). 2. The three test suites' verdict reads "Split in split-consensus-tests" in
docs/dev/splits.md. The SPLITTING.md line about inlinehint goes to the lead (not edited).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | `docs/dev/splits.md`: "This page gives each flagged file its verdict and lists the pieces." The three suites read "Split in split-consensus-tests". |
| A2 | 261226-174826-48cdb1 (split_check --members, base consensus:dde8c7e: 0 errors, 51 warnings answered under Rulings), 261226-180158-2d1076 (selfcontained: 66 headers ok) |
| A3 | [manual] lead, 2026-12-26, read the file list and docs/dev/splits.md at consensus:5544017: Core splits by Raft mechanism (drive, election, lease, lifecycle, log, membership, reads, receive, replication, snapshot), Driver by its calls, close, install, loop and waiters, Worker by open, turn, submit, source, checkpoint, snapshot and close, HostTransport by hosting, links, send, receive, rpc and fetch; each piece is one mechanism a reader can hold, and every class body is under 1,000 lines (largest 576) |
| A4 | CI run 52033829098 at consensus:a7e00ca (running; its head 5544017 pushed, rerun pending: read to its end). At 4055424 (run 52027238643) tsan failed rotate_held-caller/-server and peers (abort), asan failed rotate_stream-both; each also fails on main (runs 52023517712 held-*, 51951034013 stream-both, 52008256681 peers on macos-x86_64): pre-existing flakes, the lead's. |
| A5 | 261226-174826-48cdb1, 261226-174828-779f5d (largest body 813); fnsizes 261226-174830-d76b0f explained in docs/dev/splits.md "What a Release build changes" (Clang inlinehint, probe 261226-180155-6aec7b, __text +0.22% to +1.42%); strict A/B: base 261226-184904-043ce4 and 261226-184909-adace3 (A/A), head a7e00ca 261226-184907-825b00; medians with ranges in docs/dev/splits.md "Timing at both commits": head inside the A/A band on every row but two, by under the band's width (1 KiB commands 1,532 vs base 1,663/1,555, commit p50 6,480 vs 6,075/6,428 us; one4 84.6 MB/s vs 86.5/83.8). The two base runs differ by up to 6.5% themselves. |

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

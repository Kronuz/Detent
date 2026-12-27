# split-consensus-tests: journal

State: blocked on lead: macos-x86_64 still hits the 60 min limit at consensus:1d3e810 (see Blocked on); every other CI job green
Quest: .campaign/detent/quests/split-consensus-tests.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Cut the three suites with scratch tools (/Users/kronuz/code/Kronuz/Detent/.scratch/detent/split-consensus-tests: ents.py, plan.py, assemble.py, dropped.py; plans ct/wt/gt.plan): each suite's main stays in its own file, the pieces are suite_<piece>.cc, the shared fixtures go to a support header (inline, in <suite>_detail). Commits: consensus:dfd763a, f8ae480, 15cc4d9, e2d170a, 947a468. consensus_test and worker_test build and pass (jobs 261226-203218-5d3d79); split_check at 55440171a2bb: 0 errors.

## Next

00. CI 52059535830 (fd66c21): mutants fixed (consensus_mutant_* 193-247 s on macos-x86_64, main 214-232 for the same ones: repair-ignores 203.3, repair-above 203.9, repair-below 224.9, limits 231.4) but macos-x86_64 was cancelled at 60 min again at test 160/248: its build ran 25 min against 14.5 min at main run 52023517712 (main's whole job 52.5 min). Cause: each split piece re-parses the headers; per-TU compile (job 261226-235732-3b1dbe, ninja -j1, CI flags, ccache off): base consensus_test 41.4 s, worker_test 71.6 s, groups_test 108.8 s (221.8 s); head consensus 6 pieces 147 s, worker 7 pieces 426 s groups 7 pieces 376 s: split total about 950 s vs base 222 s). Same-load A/B, job 261227-010955-8eda8e (ninja -j1, CI flags, ccache off): base 5544017 consensus 37.1 + groups 80.4 + worker 61.3 = 178.8 s; head 1d3e810 unity consensus 33.1 + groups 74.1 (+ groups_test_fetch.cc 63.5, out of the unity build) + worker 54.0 = 224.7 s (+46 s; the three split suites at fd66c21 split: ~950 s). Fix consensus:831343a + 1d3e810 (groups_test_fetch.cc skips the unity build: its fetch_alongside definition repeats groups_test.cc's default argument, and removing it fails split_check, job c4f07a, so db3e4d7 was reverted): UNITY_BUILD (one TU per suite) on the three split targets + mutants.sh finds the unity command. Next: job timing the unity build, ctest of the suites, e2e mutant; campaign verify; push; read CI.

0. CI 52045474833 failed: macos-x86_64 hit the 60 min limit (consensus_mutant_* about 35% slower than at main). Cause measured (job 261226-221833-cca34e, unit build of one mutant, Release, ccache off, 3 reps): main 5544017 25.5-27.4 s; 947a468 78.9-101.0 s (6 TUs each re-parse Core's headers). Fix consensus:fd66c21: mutants.sh builds the pieces as one generated TU. Job 261226-223038-af236d: 27.0-33.0 s, unit passes (40017 checks, 0 failures). Then: probe 366064 (real mutants.sh on two mutants), State ready for review, push, read CI.

1. When CI on consensus:fd66c21 (run 52059535830; the 947a468 run 52045474833 failed on the macOS x86_64 60 min limit) ends green (known flakes: linux-tsan rotate_held, ASan rotate_stream-both, macos-arm64 starvation), the quest is done.

## Blocked on

CI run 52072014200 at consensus:1d3e810: all jobs green but macos-x86_64, cancelled at 60:00 at test 200/248 (the 4 cited mutants now 229.3/233.3/234.4/236.1 s vs 224.9/231.2/216.6/214.3 at main in 160895042739: +1..+10%, runner noise level; the 17 mutants sum 4257 s here vs 3611 s in main run 52023517712, which finished the whole job in 52.5 min). Build step 18.4 min (main 14.5 min; split pieces were 25 min), tests ran 20% slower than the main run's, so the remaining overshoot is mostly runner variance on a job with ~8 min headroom at main (main run 52043680604: 57.5 min). Nothing left in the quest's file set that cuts it further without changing what the mutants run. Options: (a) raise the job's timeout-minutes in the shared workflow (cpp-libraries cmake.yml, not mine) -- recommended; (b) reduce the mutants' seeds/steps (CMakeLists.txt `400 10000`, the lead's coverage call); (c) land with --no-ci REASON citing the green jobs and the build/mutant numbers.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | `docs/dev/splits.md` (consensus:947a468): verdict rows for `test/transport/groups_test.cc` ("Split into six cases pieces and three fixture headers ... `groups_test.cc` keeps `main` and the case table (129)"), `test/worker_test.cc` ("Split into six pieces by the Worker's modes ... keeps `main` and its mode table (52)") and `test/consensus_test.cc` ("Split into five pieces by Core mechanism ... keeps `main` (32)"), and "The test suites" with each piece's lines and what it holds |
| A2 | 261227-005818-b61563 (split_check --base 55440171a2bb test: 0 errors, 212 warnings answered under Rulings) |
| A3 | 261227-005819-fb29b8 (ctest -N: the same 248 test cases at the base and the head), 261227-005820-eea268 (build and full ctest at the head, passed); CI run 52045474833 on consensus:947a468 pending |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- tools/mutants.sh is outside the quest's file set: its unit build compiled test/consensus_test.cc alone, which no longer links; it now compiles test/consensus_test*.cc (one line). Needed, not a design choice.
- test/transport/mutant_commit.py names the files its two groups_test mutants patch: sync-on-loop is now in groups_test_cluster.h, leads-ignores-leader-sync in groups_test_fetch.cc. The second's search text is stale at the base already (it lacks `|| kernel >= 1'000`), so that mutant does not apply on main either; left as it was (pre-existing, the lead's).
- Non-moves, by kind (split_check warnings): each shared function or variable gained `inline` (in the support headers); the cases left their anonymous namespace for external linkage and each has a prototype in its suite's support header (fetch_alongside, with a default argument, is declared in groups_test.cc instead); one `using namespace <suite>_detail;` per piece; one anonymous namespace per suite, in the piece whose struct only it uses (SnapshotSenderFixture, SlotNode, forced_u and LoopLags).
- groups_test splits.md verdict changed from the split-consensus draft: joiner and lagging use the consensus Cluster, so they sit with relayout and identity (hosts), not in a connections piece beside leftover only.

# hunt-faultlab-barrier-mark: journal

State: waiting on jobs CI run 52821024790 (jobs read)
Quest: .campaign/detent/quests/hunt-faultlab-barrier-mark.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 5 (F12, D279; correctness r3). Head faultlab:8573a87: value case in model_test.cc "a listed foreign file's
sync fails" (24 scenarios: plain/full x earlier point x g listed first x 3 tails; thrower vs the reference run
where the point never happened, or only g's did). Mutant foreign-no-drop at faultlab:28032082 (local ref
refs/mutants/hunt-faultlab-barrier-mark/foreign-no-drop; reviewer's script). Class: a failed point that staged
nothing leaves the model as if it never happened; the foreign-throw site now has its value case.


Round 4 (design review CHANGES at ce71b9a: D1-D5). Head faultlab:659e99f.
Class (one line): a failed point that staged nothing leaves the crash model as if it never
happened; one that staged, as if it returned. Its sites: the directory check's drop (io.h `if
(!staged)` after check), the stage/sync throw path (new catch in order_files_and_directory, both
branches), file::stage's at_mark erase at the point's epoch, drop_mark/forget (round 3's oracle).

- D3 fix (io.h): the stage loop is in a try; a throw drops the point unless an earlier listed file
  staged, then rethrows. Partial case ruled: kept, as the directory check already keeps a point
  that staged.
- Oracle gains `how`: dir (round 3's 45,024 configs, unchanged), dir_h (failing points list h,
  stage it, then fail at the check: kept in the reference), stage (failing points list h if
  stage_h, then g; g's stage faults, armed at the window's end: kept iff h staged).
- D1: `faultlab_model_test oracle K N` runs shard K of N (by FNV of the reference key, so each
  reference is computed once and memoized); `cases` runs all but the oracle; no argument runs
  all. CMakeLists registers faultlab_model (cases) and faultlab_model_oracle_0..31, TIMEOUT 300.
- D5b: value case "a listed file's stage holds the point's bytes for it": h pushed, rewritten,
  rewritten in the call; must equal the run with the last write before the point.
- D4: lifecycle row "A listed file's sync or stage fails"; CHANGELOG line.
- Lead's addition (Q3, f7-exact): probe 261230-093702-0888f9 at ce71b9a: 45,024 configs, 0 differ
  with the exact reference (3,912 adjusted; all 1,152 settles_names configs adjusted, 0 differ).
  Adopted (659e99f): config::settled(i) (a full sync in point i's call before its check) puts the
  point in the reference; settles_names and the data-only tolerance are gone; every config is
  compared whole.
- Oracle at 659e99f (probe 261230-095211-0e2c20, Release, whole): 93,324 configs (dir 45,024,
  dir_h 9,660, stage 38,640), 12,150 references, 0 differ (7,824 with a settled failing point);
  model_test whole 262 s real on a loaded host. At 083e422 (dfffad): 93,324, 0 differ, 317 s.
- Mutants on 659e99f: stage-keeps-mark b648b62 (D3), drop-staged 3288d17 (D5a, 60aa28's),
  stage-drop-staged 2ddcadd (the catch's !staged), stage-no-erase ce8265f (D5b, b16d38's).

## Next

1. Read the three queued fails-without logs whole (each must FAIL only its named case: drop-staged
   and stage-drop-staged the oracle, stage-no-erase the value case) and CI run 52788374018's
   linux-tsan shard times (each < 150 s) and every other leg; then lead: re-review (design).

## Blocked on

- F7 (unchanged, same class, on main too): a full sync inside a point's call, before the point
  fails, has already applied the names logged before it; no drop takes it back. The oracle's
  reference now keeps exactly those points (config::settled), every config compared whole.
  Options: (a) marks get an open state (a new state machine, table first); (b) accept and keep it
  documented. Recommend (a) as its own hunt quest; not needed for this quest's outcome.

## Result (round 4, so far)

- D1: the oracle runs as 32 ctest tests (faultlab_model_oracle_0..31) plus faultlab_model
  (cases); at 659e99f CI linux-asan-ubsan (run 52788374018) 50/50 passed, shards 0.6-77.1 s
  (max 26% of TIMEOUT 300), Total 914 s; local suite b99531 50/50, max shard 24.8 s, 130 s.
  Shard configs sum to 93,324 = 45,024 (dir: round 3's configs, unchanged) + 9,660 dir_h +
  38,640 stage; whole-run head f8db67 prints that breakdown.
- D3: fixed in io.h (catch: drop unless staged, rethrow); the oracle's stage configs fail without
  it (72e382: 20,904 differ).
- D5: drop-staged and stage-no-erase (the reviewer's 60aa28/b16d38 mutants) as fails-without
  jobs c7171f and 2e18cb; the catch's own !staged as abd6ee.
- D4: lifecycle row in docs/mechanisms/crash-model.md; CHANGELOG line.
- D2 stays a note: forget's at_mark-first choice is unobservable without a mapped store or a keep
  fault (synced() == flushed() at every push the oracle makes), so staged-first survives; no
  change, at_mark-first kept as it matches as_of.
- Lead's addition: f7-exact 0888f9 showed 0 differ, adopted (659e99f).

## Rulings I made

- Round 4: CMakeLists.txt (root) is outside the brief's file set, which names a nonexistent
  test/CMakeLists.txt; the shards must be ctest tests (lead's D1 scope), so the test block of the
  root CMakeLists.txt is that file's stand-in.
- Round 4: a point whose listed file's stage throws after an earlier listed file staged keeps its
  point (the partial case), as the directory check already keeps a point that staged.
- Round 4: the stage-failing file is g (clean), listed after h; failing at h itself would drop h's
  unstaged bytes, which a stage-at-open reference cannot model (an op of its own, not the drop).
- Round 4: D5b is a value case, not an oracle dimension: the erase is only observable when the
  listed file is written inside the point's call, which the stage-at-open reference cannot
  express; the case compares against the run with that write before the point.
- Round 4: shards split by FNV-1a of the reference key, so each reference is computed once per
  shard (memoized) and a shard holds the same configs on every platform.

- Round 3: the oracle's extra kind `split` carries the reviewer's push_bytes case (a push with no
  write since the point before it) inside the one oracle instead of a separate case.
- Round 3: under F7's condition the oracle still compares the data projection, stricter than a
  skip; the reviewer measured 0 data differences there.
- Round 3: model_test jobs build Release: the 45024-config oracle runs 126 s Release locally; a
  default (unoptimized) build ran past 15 min.

- docs/mechanisms/crash-model.md is outside the brief's file set (it lists a nonexistent
  test/CMakeLists.txt); the lifecycle table belongs with the crash model's doc, so it went there.
- Lifecycle table committed before the code, but I did not stop for the design check: the lead's
  assignment asked for the fix and its jobs in this run. The design lens can take the table at the
  re-review.
- The oracle enumerates every coin sequence instead of 4096 seeds: exact sets, 5 s per run.

## Messages

None listed by brief.

## Evidence

Round 5 read whole: head 7f7425 GREEN (0 failures, every case ok); foreign-no-drop c35ba5 RED, exit 1, only the new case
(model_test.cc:1258 `seen[0] == seen[1]`, 12 failed checks; every other case ok); suite a43c6c exit 0. CI 52821024790:
freebsd, tsan (5m32s), macos-x86_64, gcc green; asan, arm64 legs still running when this ran.

Round 5 at faultlab:8573a87 (F12, A1 drop class): head `cases` 261230-131439-7f7425 (must pass); fails-without
foreign-no-drop (faultlab:28032082) 261230-131449-c35ba5 (must FAIL only the new case); suite 261230-131456-a43c6c
(A5); CI run 52821024790 (push of 8573a87; asan/tsan shards each < 150 s to read). The reviewer's probe, for the
record: head 055bbe 0 of 24 differ, mutant a06609 12 of 24.

Round 4 at faultlab:659e99f (each job builds model_test Release in its own dir). Read whole:
head 261230-100958-f8db67 GREEN (93,324 configs, 0 differ, 7,824 settled); stage-keeps-mark
261230-101010-72e382 RED, only the oracle (20,904 differ, how=stage configs); suite
261230-101101-b99531 50/50 (A5); A3 261230-101110-e079aa FIXTURE EQUAL. Pending (A1
fails-without): drop-staged 261230-101020-c7171f, stage-drop-staged 261230-101031-abd6ee,
stage-no-erase 261230-101043-2e18cb. CI run 52788374018 at 659e99f: asan green (above),
freebsd green, tsan and the rest queued. Probes (read whole):
0888f9 f7-exact 0 differ; dfffad and 0e2c20 0 differ of 93,324; CI 52783127410 at 083e422:
linux-asan-ubsan green, oracle shards 36-84 s (TIMEOUT 300), freebsd and linux-arm64-gcc green,
superseded by the push of 659e99f before TSan finished.


Round 3 at faultlab:ce71b9a (mutants rebuilt on it; each job builds model_test Release in its own
dir). Pending: head 261230-035900-51613d (A1, A2); fails-without, A1: drop-last-mark 17bc24,
f1-next-point-bytes cdf808, f2-empty-cut e3563e, f3-no-shift 3e3dd5, previous-point 983abc,
f4-by-epoch e57d82, f5-no-guard b9b08f, stage-by-epoch 03c862 (F8), next-point-true 11d488 (F9),
no-push-bytes 630c78 (F9), no-repush-erase 70dee4, always-flushed ce8c4a, dup-next df9f1f; A2:
no-order-pushed c1358c (all 261230-0359xx). Suite 261230-035956-d0e6b9 (A5); A3
261230-035959-3847db. Round 1-2 evidence below stands for the record.
Read whole so far: head 51613d GREEN, oracle 45024 configs 0 differ (792 settled-names configs,
data equal); drop-last-mark 17bc24 RED (A1 case, oracle 17544 differ, settled-mark case); suite
d0e6b9 exit 0, 18/18, faultlab_model 196 s under ctest -j4 (TIMEOUT 300: a margin to watch on a
loaded host); A3 3847db FIXTURE EQUAL. The 13 other mutant jobs were still queued at 05:41 (host
busy with strict holds), so this run ended; read each log for its FAIL lines when they finish.

All read whole: head model_test GREEN, oracle 5916 configs 0 differ; each fails-without RED on
its named case (oracle diffs: f1 102, f2 1542, f3 1726, previous-point 230, f4 1428 plus the
settled-mark case, no-order-pushed 138 plus the A2 case, drop-last-mark 2796 plus the A1 case;
f5-no-guard SIGSEGV, exit 139). Unfixed-model probe 261229-223953-139732 at faultlab:1e82b8f:
RED, 1326 of 4176 differ.

| Criterion | Evidence |
|---|---|
| A1 | 261229-223815-a79b0d; fails without: 261229-223829-70329c (F1), 261229-223839-b76142 (F2), 261229-223848-b07def (F3), 261229-223857-5fbf38 (F1/F2 previous-point), 261229-223904-2d6c45 (F4), 261229-223911-2e91a4 (F5), 261230-005847-462b1d (drop-last-mark) |
| A2 | 261229-223815-a79b0d; fails without: 261229-223918-e376da |
| A3 | 261229-223945-18ce24 (FIXTURE EQUAL) |
| A4 | CHANGELOG.md 2026-12-29 "A failed ordering point never happened" at faultlab:abd7888 |
| A5 | 261229-223950-f4d308; CI run 52680809002 (macos-arm64 rerun pending) |

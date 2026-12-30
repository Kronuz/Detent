# hunt-faultlab-barrier-mark: journal

State: waiting on jobs 261230-035911-cdf808 261230-035915-e3563e 261230-035918-3e3dd5 261230-035921-983abc 261230-035924-e57d82 261230-035927-b9b08f 261230-035930-03c862 261230-035934-11d488 261230-035937-630c78 261230-035940-70dee4 261230-035943-ce8c4a 261230-035946-df9f1f 261230-035950-c1358c
Quest: .campaign/detent/quests/hunt-faultlab-barrier-mark.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 3 (converge ruling 2026-12-30 on round 2 CHANGES, F8-F11). Head faultlab:ce71b9a.
Class (one line): a dropped point leaves the crash model as if it never happened. Its sites:
drop_mark (guard, lookup by id, erase), inode::forget (at_mark bytes, pushed-bytes fallback,
repush erase, next_point, dup guard, later/flushed, previous, shift), file::stage's lookup by id.

- Test only, no product change (faultlab:ce71b9a): model_test's drop_oracle is the reviewer's
  ext_oracle: every interleaving of opens and checks for up to 3 points (opens in order, each check
  after its open; a point opens after a drop), an op after each open and optionally each check,
  kept ordering points listing h and staging it at their check (plain only), plus kind `split`
  (writes every other op, pushes with no write in between: the reviewer's push_bytes shape, 1ef7b4).
  Reference: the same events in sequence, kept points only. Local Release run: 45024 configs, 0
  differ; model_test 126 s on this machine (CI asan ran the old one in 4.5 s; ctest TIMEOUT 300).
- F10: the full-mode mixed skip is now exactly F7's condition (`settles_names`: a failing point
  after the first), and there the data projection must still match (792 such configs, data equal);
  the other full-mode mixed configs run whole.
- F11: crash-model.md lifecycle table gains the stage row and the supersede clause; "A dropped or
  settled point's call fails" reworded to "A settled point's call fails"; oracle paragraph updated.
- F5 nit: model_test line-buffers stdout, so a crash names the case before it.
- Mutants rebuilt on ce71b9a (refs/mutants/hunt-faultlab-barrier-mark/*): the 8 earlier ones
  cherry-picked, plus the reviewer's stage-by-epoch (F8), next-point-true, no-push-bytes (F9),
  no-repush-erase, always-flushed, dup-next. no-at-guard is equivalent (reviewer), no job.

## Next

1. Jobs (Evidence, round 3), then lead: re-review correctness and the design lens on the ruling's
   code. CI: branch pushed at faultlab:ce71b9a.

## Blocked on

- F7 (unchanged, same class, on main too): a full sync inside a point's call, before a later point
  fails, has already applied the names logged before it; no drop takes it back. The oracle checks
  data only there. Options: (a) marks get an open state (settle applies the log only up to the
  newest closed mark; a new state machine, table first); (b) accept and keep it documented.
  Recommend (a) as its own hunt quest; not needed for this quest's outcome.

## Rulings I made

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

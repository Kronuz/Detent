# hunt-faultlab-barrier-mark: journal

State: waiting on jobs 261229-223815-a79b0d 261229-223820-87ca86 261229-223829-70329c 261229-223839-b76142 261229-223848-b07def 261229-223857-5fbf38 261229-223904-2d6c45 261229-223911-2e91a4 261229-223918-e376da 261229-223945-18ce24 261229-223950-f4d308
Quest: .campaign/detent/quests/hunt-faultlab-barrier-mark.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 2 (fix round for the correctness review, CHANGES at faultlab:7023e41,
.campaign/detent/reviews/hunt-faultlab-barrier-mark-correctness.md). Head faultlab:90ddf64.

- Oracle first, faultlab:1e82b8f: model_test "a dropped ordering point leaves the crash model as if
  it never happened" (drop_oracle: up to 3 points in flight on sequenced threads, every check order
  and failing subset, kinds name/write/push/mixed/even/odd, pre-push, 3 tails, full/plain, kept as
  ordering point or sync_data; crash outcomes enumerated over every coin sequence via crash_access,
  against the same ops in sequence with only the kept points) and "a failed ordering point whose
  mark a full sync settled drops nothing, nor the point that took its place" (F4, F5; reachable
  name sets by value). At the unfixed model: 1326 of 4176 configs differ, both cases RED.
- Lifecycle table: docs/mechanisms/crash-model.md "A failed ordering point" (faultlab:fb298c7,
  committed before the code).
- Fix, one mechanism (faultlab:9ee94ab): each mark has an identity (`open_mark`, never reused,
  also after clear_marks) and its epoch is its index now (`epoch_of`); `drop_mark(id)` erases the
  point and every inode runs `inode::forget(epoch)`: pushes staged at it wait for the next point
  (F1) with their bytes at it recorded (F1 data), a later push for the next point supersedes them,
  its bytes at the point go to the previous point if that one recorded none, later epochs shift
  down (F2: no emptied mark remains; F3: window pushes land at the next point). An id a settle
  cleared drops nothing (F4, F5). `file::stage` resolves its point by id. Oracle: 5916 configs, 0
  differ (faultlab:90ddf64 adds even/odd kinds so every forget branch has a killing config).
- F6: CHANGELOG entry rewritten (faultlab:abd7888).
- Mutants (refs/mutants/hunt-faultlab-barrier-mark/*, each on 90ddf64, one part reverted); local
  sweep: every one RED:
  drop-last-mark (A1: main's body), no-order-pushed (A2: barrier skips order_pushed),
  f1-next-point-bytes, f2-empty-cut (7023e41's emptied cut), f3-no-shift, previous-point,
  f4-by-epoch (drop by the epoch it opened at), f5-no-guard (crashes).

## Next

1. Read each job whole when it ends (fails-without: a FAIL line or a crash); paste brief's table.
2. Branch and mutant refs pushed after submit (see Evidence).

## Blocked on

- F7 (new, same class, on main too): a full sync (settle) inside a point's call, before the point
  fails, has already applied the names logged before that point (settle_staged applies the log up
  to the newest mark, in flight or not); no drop can take it back. 168 configs (full mode, mixed
  windows: create + write + full sync) differ; the oracle skips that slice, named in the test and
  in crash-model.md. Options: (a) marks get an open state: a settle applies the log only up to the
  newest closed mark, open marks survive it rebased and flagged, and a flagged mark's successful
  check applies its names then (exact against the sequential reference; a new state machine, so
  table first and a design check); (b) accept and keep it documented. Recommend (a) as its own
  hunt quest; it is not needed for this quest's outcome.

## Rulings I made

- docs/mechanisms/crash-model.md is outside the brief's file set (it lists a nonexistent
  test/CMakeLists.txt); the lifecycle table belongs with the crash model's doc, so it went there.
- Lifecycle table committed before the code, but I did not stop for the design check: the lead's
  assignment asked for the fix and its jobs in this run. The design lens can take the table at the
  re-review.
- The oracle enumerates every coin sequence instead of 4096 seeds: exact sets, 5 s per run.

## Messages

None listed by brief.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261229-223815-a79b0d (head 90ddf64); fails-without: drop-last-mark 261229-223820-87ca86, F1 f1-next-point-bytes 261229-223829-70329c, F2 f2-empty-cut 261229-223839-b76142, F3 f3-no-shift 261229-223848-b07def, F1/F2 previous-point 261229-223857-5fbf38, F4 f4-by-epoch 261229-223904-2d6c45, F5 f5-no-guard 261229-223911-2e91a4 |
| A2 | 261229-223815-a79b0d; fails-without: no-order-pushed 261229-223918-e376da |
| A3 | 261229-223945-18ce24 (head; earlier 261229-205800-aa2f54 at a89cc96) |
| A4 | CHANGELOG.md 2026-12-29 "A failed ordering point never happened" at faultlab:abd7888 |
| A5 | suite 261229-223950-f4d308; CI on the pushed branch |
| probe | 261229-223953-139732: drop oracle at faultlab:1e82b8f, the unfixed model (expect RED: 1326 of 4176 differ locally) |

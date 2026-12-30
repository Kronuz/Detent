# hunt-faultlab-barrier-mark: journal

State: waiting on jobs 261229-210250-7d2a36 261229-205800-aa2f54 261229-205807-e74c0e
Quest: .campaign/detent/quests/hunt-faultlab-barrier-mark.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Code at faultlab:7023e41 (branch pushed): `drop_last_mark` becomes `drop_mark(epoch)`
  (filesystem.h, io.h): pops its own mark when last, else empties it to the previous cut position
  (epochs of in-flight callers stay valid); at_mark of its epoch only. Tests in test/model_test.cc:
  "a failed ordering point drops its own mark, not one another barrier pushed meanwhile" (A1: injector
  runs a second ordering point inside the first's call; fault on the first, nth 2; crash seeds
  checked: never "b" without "a", reachable {"", a, ab}) and "macOS plain sync_data orders a pushed
  file's later write at its point" (A2, by value: epochs none + fresh sectors reads `y`).
- Mutants pushed: refs/mutants/hunt-faultlab-barrier-mark/drop-last-mark (A1: pops newest),
  /no-order-pushed (A2). CHANGELOG 2026-12-29 (A4).
- Jobs done at 7023e41: A1/A2 model_test green 261229-190454-a8aae2; fails-without drop-last-mark
  261229-190500-a41b75 (35 failures, the A1 case), no-order-pushed 261229-190506-8160fe (1 failure,
  the A2 case); suite 261229-190527-dc8693 exit 0.
- A3: regenerate_memory_io.sh fails in the build step (script hides cmake output). 261229-192626-bc00af
  rebuilds verbosely to show the compile error (memory_io_gen.cc:24); fix goes in
  test/fixtures/memory_io_gen.cc/.cmake, then rerun the regenerate and cmp.

## Next

1. Jobs: A1/A2 (model_test at head), fails-without at both mutants, A3 regenerate, A5 suite.
2. If A3 fails to compile, fix memory_io_gen.cc (and .cmake) to the current IO seam.
3. Paste brief's Evidence table; Result.

## Blocked on

Nothing.

- A3 cause: MemoryIO is abstract (no flush_device) and final. Fix at the faultlab head below: memory_io_gen.cc drives Disk and MemoryFile directly; rerun regenerate + cmp.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261229-210250-7d2a36 (head); fails-without 261229-190500-a41b75 |
| A2 | 261229-210250-7d2a36 (head); fails-without 261229-190506-8160fe |
| A3 | 261229-205800-aa2f54 |
| A4 | CHANGELOG.md 2026-12-29 "A failed ordering point drops its own mark" at faultlab:7023e41 |
| A5 | 261229-205807-e74c0e |

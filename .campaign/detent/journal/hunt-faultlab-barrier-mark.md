# hunt-faultlab-barrier-mark: journal

State: ready for review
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
- A3 (row 21): not yet run; the first job shows whether memory_io_gen.cc:24 fails to compile.

## Next

1. Jobs: A1/A2 (model_test at head), fails-without at both mutants, A3 regenerate, A5 suite.
2. If A3 fails to compile, fix memory_io_gen.cc (and .cmake) to the current IO seam.
3. Paste brief's Evidence table; Result.

## Blocked on

Nothing.

# hunt-faultlab-barrier-mark review: correctness

Commit: faultlab:7023e41c22ec1c6ff7c6d36273dfbf3ed5a5b164
Verdict: CHANGES
Date: 2026-12-29

## Evidence I relied on

- 261229-190454-a8aae2: model_test green at 7023e41, both new cases `ok`.
- 261229-190500-a41b75 (mutant 7203d30: `drop_mark` pops the newest, erases at_mark >= size, i.e. main's body): RED, 35 failures, and the only FAIL line is "a failed ordering point drops its own mark, not one another barrier pushed meanwhile". Killed by the case it names.
- 261229-190506-8160fe (mutant a6e9486: `barrier()` without `order_pushed`): RED, 1 failure, the only FAIL line is "macOS plain sync_data orders a pushed file's later write at its point". Killed by the case it names.
- 261229-190527-dc8693: suite exit 0 at 7023e41.

Both new cases check values: A1 compares the exact reachable name set `{"", a, ab}` and `!b || a` per seed; A2 compares `view("f")` with the expected bytes per row (none+fresh gives `y`, all+fresh `y`, none+old `o`). Risk 3 is answered.

## What I checked myself

Scripts in `/Users/kronuz/code/Kronuz/Detent/.scratch/detent/review-hunt-faultlab-barrier-mark/`; rerun with `bash run.sh` (args: seeds, max n) and `bash run_epoch_reuse.sh` as jobs at the fixed head.

- `probe.cc`, job 261229-205820-3d2668 at 7023e41 (FAIL, as a probe): an exhaustive small model. It covers n = 1..3 ordering points pushed in order 0..n-1, every check order (real threads, sequenced), and every subset failing before its effect. The ops between points are a create, a write, or a write plus push. It tries with and without a push before the points, three tails (none, ops, a point then ops), full mode, and macOS plain with the kept points as `order_files_and_directory` or `sync_data`. For each config it compares the set of crash outcomes (names plus f's sectors, 4096 seeds, any difference confirmed at 65536) with a reference that runs the same ops in sequence with only the surviving points. The result: 3132 configs, 756 differ, 0 errors.
  - Every name-only config without a pre-push matches the reference exactly, at every n, check order and failing subset. The namespace half of the fix is exact. That answers risk 1 for names, including three barriers, a drop of the oldest, drops in either order, and a barrier completing after another's drop.
  - The differences all come from data: a push staged at a dropped epoch, or a trailing emptied mark. These are F1, F2 and F3.
- Same probe at faultlab main b3a0c6c, jobs 261229-205821-19c6ad (n ≤ 3) and 261229-214801-bd25b9 (n = 1 only): both abort with `std::length_error: vector`. For n = 1, the only difference between main and the branch is `drop_mark`'s guard and erase, so main pops an empty `marks_` when a full sync in the window cleared it (F5).
- `epoch_reuse.cc`, job 261229-215110-85647d at 7023e41 (FAIL): full mode, A in flight, then a full `f->sync()` in A's window (which clears the marks), then create "a", then barrier B, which reuses epoch 0. A then fails, `drop_mark(0)` pops B, and create "b" follows. The outcomes include `[b]` (F4).
- Risk 4: the only caller is `include/faultlab/faultfs/io.h:175`. `drop_mark` is private. No source in journal, completion, consensus, strata or Detent names `drop_last_mark` or `drop_mark`; the only hits are faultlab copies fetched into `journal/build-rel/_deps`.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | A non-newest drop moves the cut back (`filesystem.h:461`) but leaves the pushes staged at that epoch attached to it. The failed point still orders them ahead of later ops, and the next point's `order_pushed` skips them (`staged.back().first != epoch`, `filesystem.h:343`). This narrows the crash model. Names: n=2, checks 01, A fails, push P before A, create `na` in A's window, B kept. The reference reaches `[na,\|oo] [na,\|op] [na,\|po]` (na kept, P lost); the model reaches none of them, so it claims "na implies P", which no surviving barrier gave. Data: the reference's `[\|ao]` is lost and `[\|po]` is added. 144 + 36 + 202 + 156 configs. | 261229-205820-3d2668 (DIFF n=2 checks=01 fail=F. op=name prepush …; op=write prepush …) | At a non-newest drop, hand the emptied epoch's staged pushes to the next point, as if they had been pushed for it. Record their bytes at that point as its `order_pushed` would have (the bytes at the next point's push, which note_write skipped because the epoch was staged). Test: `probe.cc`'s outcome-set comparison against a never-happened reference, as a model_test case (n ≤ 3, check orders, failing subsets), failing at 7023e41. | a dropped point leaves the crash model as if it never happened | "" |
| F2 | yes | defect | this branch | When the newer point also fails, `pop_back` removes only it. The older emptied mark becomes the newest and stays as a live ordering point: a later write's `note_write` records the bytes at it, and a crash treats it as a cut. Full mode, no pushes: n=2, checks 01, both fail, writes a then b, then a tail create z and a write of z. The model reaches `[\|ab] [\|ob]` (b kept, z dropped); the reference, with no points at all, does not. 27 + 15 configs widen, and it feeds the F1 "both" rows. | 261229-205820-3d2668 (DIFF n=2 checks=01 fail=FF op=write tail=1 full …) | After a pop, also pop the trailing marks that were already emptied (track the dropped epochs; no caller holds them). The same test as F1 covers it (fail=FF rows). | a dropped point leaves the crash model as if it never happened | "" |
| F3 | no | defect | main | The pop path with a push in the failing point's window: the push stages at `marks_.size()` after the failing point's `push_back`. After the pop, that epoch lies beyond the next point, so the next point does not order it. n=1, plain: the reference never reaches `[z,\|oo] [z,\|oz] [\|oz]` (z created after the tail point, the earlier push lost); the model does. The pop branch behaves as main's `drop_last_mark` does (the erase sets are equal when the epoch is newest). Hunt candidate, same class; folding it into F1's fix is cheap. | 261229-205820-3d2668 (DIFF n=1 checks=0 fail=F op=push tail=2 …) | Re-stage pushes at epochs ≥ the new `marks_.size()` to the next point's epoch on a pop; the same outcome-set test. | a dropped point leaves the crash model as if it never happened | "" |
| F4 | no | defect | main | An epoch is not a stable identity: a full `File::sync` or `sync_directory` in the failing point's window runs `settle_staged` → `clear_marks`. Another barrier then pushes the same epoch, and `drop_mark(epoch)` pops that barrier's mark: "b" survives without "a". This is the quest's own outcome ("never pops another barrier's mark") at a site A1 does not cover. Main does the same. I recommend folding it in here. | 261229-215110-85647d (outcomes `[] [a] [ab] [b]`) | Give each mark generation an id (bumped by `clear_marks`) that `order_files_and_directory` records; `drop_mark` does nothing when it changed. Test: `epoch_reuse.cc` as a model_test case. | drop removes only its own mark | "" |
| F5 | no | gap | this branch | The new `if (epoch >= marks_.size()) return;` (`filesystem.h:457`) is load-bearing: main aborts with `std::length_error` when a full sync in the window cleared the marks before the drop. No named test or fails-without shows it. | 261229-214801-bd25b9, 261229-205821-19c6ad (main aborts); 3d2668 runs all n=1 configs | Covered once F1's test includes full-mode pushes in the window (it does in `probe.cc`), or name it in F4's test. | drop removes only its own mark | "" |
| F6 | no | nit | this branch | CHANGELOG: "`drop_mark(epoch)` pops only its own mark" overstates the fix while F4 stands, and "leaves an empty cut" is not as if the point never happened (F1, F2). | CHANGELOG.md:11-15 | Reword once F1 to F4 are settled. | | "" |

## Not run

- A3 (memory_io_gen regeneration): out of this review, per the brief.
- n ≥ 4 and ops mixing kinds within one interleaving: the probe uses one op kind per config.
- Faults with `after` or `keep` on the ordering point's check, and `power_left_` cuts inside the window.
- TSan on the probe's threaded runs; the threads are fully sequenced, so I claim no race result.
- The exact main config behind the `length_error` (F5 rests on the diff being the only n=1 difference).

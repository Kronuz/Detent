# hunt-faultlab-barrier-mark review: correctness

## Round 2

Commit: faultlab:90ddf6418af358d3f47e7053882c18432c5e6979
Verdict: CHANGES
Date: 2026-12-30

The behavior at 90ddf64 is right. An extended oracle finds 0 differences across 31068 configs
beyond the in-tree ones. The suite, though, does not pin three parts of the fix: `file::stage`
resolving its point by id, `forget`'s `next_point`, and `forget`'s pushed-bytes fallback. A
mutant of each passes the in-tree oracle's configs (F8, F9). The fix is test-only: port the
probe's interleavings into `model_test` and add fails-without jobs.

## Evidence I relied on

- 261229-223815-a79b0d: model_test at 90ddf64, every case `ok`, "drop oracle: 5916 configs, 0 differ".
- 261229-223953-139732 at faultlab:1e82b8f (unfixed model): RED, 1326 of 4176 differ, and the settled-mark case FAILs. The oracle is red before the fix.
- 261229-223950-f4d308: suite exit 0 at 90ddf64.
- Fails-without jobs, all logs read whole. Each mutant reverts one part (I diffed every `refs/mutants/hunt-faultlab-barrier-mark/*` against 90ddf64), and each fails only in the cases tied to that part:
  - 70329c (f1-next-point-bytes): oracle 102 differ.
  - b76142 (f2-empty-cut): oracle 1542 differ.
  - b07def (f3-no-shift): oracle 1726 differ.
  - 5fbf38 (previous-point): oracle 230 differ.
  - 2d6c45 (f4-by-epoch): the oracle (1428) and the settled-mark case.
  - 261230-005847-462b1d (drop-last-mark): the A1 case, the oracle (2796) and the settled-mark case.
  - e376da (no-order-pushed): the oracle (138) and the A2 case.
  - 2e91a4 (f5-no-guard): SIGSEGV, exit 139. Its log names no case because stdout is not flushed before the crash. The only change is the guard, so the crash is `marks_.erase(end())`. A1 holds no settled mark, so the crash comes after it, in the oracle (full-mode push windows) or the settled-mark case. Answers risk 4: F5's guard is load-bearing.
- CI run 52680809002: every job green except macos-arm64, which is still queued (rerun).

## What I checked myself

Scripts are in `/Users/kronuz/code/Kronuz/Detent/.scratch/detent/review-hunt-faultlab-barrier-mark-r2/`. `run.sh MUTANT [max_n]` copies `$JOB_SRC` and applies `mutants/MUTANT.sed.*`; each sed script must change its header. It then builds and runs `ext_oracle`, or the `TARGET` env.

`ext_oracle.cc` generalizes model_test's drop_oracle:
- Each point's open and check are events in any interleaving (open_i before check_i, opens in order), so a point can open after another's drop.
- An op may run after each check (`checkops`).
- Kept ordering points may list a faultfs file `h`. They stage it at check time, after earlier drops (`stage_h`, plain only).
- It enumerates every coin sequence for both runs, as the in-tree oracle does.
- It tallies four slices: `orig`, exactly the in-tree configs; `ext`, the rest; and `f7-orig` and `f7-ext`, mixed windows in full mode.

1. **Risk 1: the oracle is a true reference.** The `orig` slice reproduces the in-tree count, 5916 configs.
   - It runs the same ops: window op i after point i's open, the tail, and kept points at their open position.
   - It covers every dimension of round 1's probe (n ≤ 3, check orders, failing subsets, name/write/push, pre-push, three tails, full/plain/sync_data), and adds mixed/even/odd windows and exact sets instead of 4096 seeds. Sector-size cut picks are off, but f stays 1024 bytes, so they cannot matter.
   - Its gap: every open precedes every check, no op runs after a check, and no point stages a faultfs file (F8, F9).
2. **Head:** job 261230-012510-4246dd, PASS. `orig` has 5916 configs and 0 differ. `ext` has 31068 configs and 0 differ.
3. **Risk 1, the F7 slice:**
   - `f7-orig`: 348 configs, 168 differ (the contributor's count), all names, 0 in the data projection.
   - Every differing config has a failing point after the first one, which is F7's condition.
   - The 108 configs in the slice without that condition all match. The skip is no wider in effect, but it excludes 108 exact configs (F10).
   - `f7-ext`: 1260 configs, 624 differ, the same pattern.
4. **Mutants of forget's branches** (jobs 261230-012512-5b63c0 through 261230-012524-80342e), as differing configs in the `orig` and `ext` slices:

   | Mutant | `orig` | `ext` | Killed by the in-tree oracle |
   |---|---|---|---|
   | no-repush-erase | 660 | 4104 | yes |
   | always-flushed | 54 | 108 | yes |
   | dup-next | 16 | 137 | yes |
   | next-point-true | 0 | 378 | no (F9) |
   | stage-by-epoch, round 1's `stage(epoch)` | 0 | 1440 | no (F8) |
   | no-push-bytes | 0 | 0 | no (F9) |
   | no-at-guard | 0 | 0 | equivalent (note) |

5. **`push_bytes.cc`** (`TARGET=push_bytes`) targets the fallback at `types.h:226`. Plain mode: K0 is kept, f is written `a`, K1 is kept, then a push with no write. D is in flight, and in its window f is written `b` and pushed again; D then fails. At head (261230-031855-6c8fe6) the model's outcomes equal the reference `[a] [b] [o]` at every tail. With no-push-bytes (261230-031857-1ef7b4) the model loses `[a]`. The branch is reachable and load-bearing.
6. **Risk 2: forget reaches every recorded mark.** I traced every place that holds an epoch or a log position:
   - Epochs live only in `inode::staged` and `inode::at_mark` (`types.h:115-116`) and in each mark's index in `marks_`. `strays_` and `pushed_` hold inode ids, and `marks_[].at` holds log positions, which a drop does not move.
   - Every log erasure (`filesystem.h:315`, `:515`, `:527`) follows `settle_staged`'s `clear_marks`.
   - A full sync clears its own inode (`file.h:224-226`), then all of them (`settle_staged` → `clear_marks`). A crash clears them all (`filesystem.h:674-678`).
   - Inode ids are never reused (`next_id_`). An inode a handle still holds stays in `inodes_` (`unreferenced_`), so `drop_mark`'s loop reaches every record.
   - Snapshot and move copy `mark_ids_` (`filesystem.h:738`, `:777`). Ids are never reset, across a crash either.
   - The only epoch held across the lock was `order_files_and_directory`'s. It is now an id resolved at `file.h:194`, which the suite does not test (F8).
7. **Risk 5: the lifecycle table** (`docs/mechanisms/crash-model.md:89-98`) matches `open_mark`, `note_write`, `push`, `settle_staged`, `drop_mark` with `forget`, and `rebuild`. It is missing the stage event (F11).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F8 | yes | gap | this branch | `file::stage` resolving its point by id (`file.h:194`, and `==` at `:198`) has no test. A kept ordering point stages its own files at check time, after any drop in between. Round 1's `stage(epoch)` passes every in-tree oracle config and the settled-mark case, because no point there stages a faultfs file. The head is right: 0 of 31068 `ext` configs differ. | 261230-012524-80342e (stage-by-epoch: `orig` 0, `ext` 1440, e.g. `n=2 ev=o0o1c0c1 fail=F. op=name plain kept=order stage_h`); 261230-012510-4246dd (head PASS) | Add `ext_oracle`'s `stage_h` interleavings to model_test's drop oracle (a kept point lists a faultfs file after its window). Add a fails-without job at the stage-by-epoch mutant (`mutants/stage-by-epoch.sed.*`). | drop removes only its own mark | round 1 |
| F9 | yes | gap | this branch | Two forget branches have no killing config in the suite, so the journal's "every forget branch has a killing config" does not hold. `next_point` (`filesystem.h:472`) matters only when an op follows a drop. The fallback `bytes = pushed->second` (`types.h:226`) matters when a push has no write since the previous point. Both are right at head. | 261230-012516-0eb54e (next-point-true: `orig` 0, `ext` 378, e.g. `n=1 ev=o0c0 fail=F op=write checkops prepush tail=2`); 261230-012514-3e1cc1 (no-push-bytes survives both); 261230-031857-1ef7b4 (no-push-bytes: `[a]` lost); 261230-031855-6c8fe6 (head same) | In model_test's oracle, let points open after drops and run an op after each check (`ext_oracle`'s schedules and `checkops`). Add `push_bytes`'s case, a push with no write in the window. Add fails-without jobs at next-point-true and no-push-bytes. | a dropped point leaves the crash model as if it never happened | round 1 |
| F10 | no | nit | this branch | The F7 skip (`model_test.cc`, `k == kind::mixed && mode == full`) is wider than F7. Its 108 configs with no failing point after the first all match, and skipping on "a failing point i ≥ 1" would keep them in the suite. Within the slice the differences are names only, 0 in data, all under F7's condition, so the skip hides nothing else. | 261230-012510-4246dd (`f7-orig`: 168 of 348 differ, 0 data, 0 without the condition; `f7-ext`: 624 of 1260, same) | Narrow the skip to F7's condition, or keep it as is. | | "" |
| F11 | no | nit | this branch | The lifecycle table has no row for a point's call staging its files. Staging uses `epoch_of` at stage time, and a settled point stages at `marks_.size()` as a stray (`file.h:180-198`). The drop row leaves out that a later push for the next point supersedes the dropped point's push (`types.h:227-228`). "A dropped … point's call fails" cannot happen: a drop occurs only in the point's own failing call, so only "settled" applies. | `docs/mechanisms/crash-model.md:89-98` | Add the stage row and the supersede clause. Reword that row to "A settled point's call fails". | | "" |

Non-blocking notes:
- no-at-guard (`types.h:231`, the `at != pushed->second` check) is an equivalent mutant. `as_of` gives at_mark the win at a tie, and the bytes are equal there. The guard mirrors `order_pushed`, and keeping it is fine.
- The F5 fails-without job, 2e91a4, crashes without naming a case. A `std::fflush(stdout)` per case, or running the case alone, would make the attribution visible.
- I am a subagent, not a session of my own, so the session-title rule does not apply.

## Not run

- n ≥ 4, and op kinds mixed per slot beyond even/odd.
- Faults with `after` or `keep` on a point's check, and `power_left_` cuts inside a window.
- A kept point staging a file whose bytes change between its open and its check. The probe keeps `h` constant, because the model's semantics there (stage at check time) are pre-existing.
- TSan on the probe. Its threads are fully sequenced, so I claim no race result.
- A3 (memory_io_gen) and the design lens on the lifecycle table: not this review.

## Round 3

Commit: faultlab:659e99f2f150b2c7b7db18a9f05fb8e598053363
Verdict: CHANGES
Date: 2026-12-30

The behavior at 659e99f is right on every path I ran. The shards partition the oracle exactly,
the F7 reference is exact, journal's suite passes on this faultlab, and every CI leg is green.
One new branch has no test. io.h's new catch also drops the point when a listed foreign file's
sync throws, and the CHANGELOG and the lifecycle row claim that. A mutant that skips that drop
passes the whole suite (F12). The fix is test-only.

## Evidence I relied on

- Head 261230-100958-f8db67: 93,324 configs, 0 differ. Suite 261230-101101-b99531: 50/50. CI run
  52788374018: every leg green, slowest oracle shard 77.1 s (asan), 29.96 s (tsan).
- Fails-without jobs, logs read whole, each RED only on its named case:
  - 72e382 (stage-keeps-mark): the oracle, 20,904 differ, how=stage.
  - c7171f (drop-staged): the oracle, 9,256, how=dir_h.
  - abd6ee (stage-drop-staged): the oracle, 9,256, how=stage.
  - 2e18cb (stage-no-erase): only the value case, model_test.cc:1179.
- Round 2's F8 is confirmed by 261230-035930-03c862 (stage-by-epoch: RED, `stage_h` configs).
  F9 is confirmed by 261230-035934-11d488 (next-point-true) and 261230-035937-630c78
  (no-push-bytes). All three ran at ce71b9a-based mutants. Since ce71b9a the headers changed only
  in io.h, and the oracle's `dir` configs are round 3's 45,024 unchanged, so those mutants' kills
  still hold at 659e99f. The passing side is f8db67 and b99531.
- Round 1's design D1, D3 and D5 are confirmed. D1 by CI run 52788374018 and 261230-122006-1d9048.
  D3 by 72e382 and f8db67. D5 by c7171f, abd6ee and 2e18cb.

## What I checked myself

Scripts are in `/Users/kronuz/code/Kronuz/Detent/.scratch/detent/review-hunt-faultlab-barrier-mark-r3/`
(design round 2 lists them).

1. **The shards and the memo.** In 261230-122006-1d9048, the 32 shards sum to 93,324. The sorted
   config lists of the shards and of the whole run are equal, with 0 repeated. All 81,174 memo
   hits recompute to their stored reference. The model's drops match `settled`/`lists_h` in every
   config.
2. **The catch's branches, as mutants of io.h run through the whole suite.**
   - staged-before-stage (261230-110101-3b967a): killed, every oracle shard RED.
   - foreign-no-drop (261230-110059-c86650): **survives**, 50/50.
     - The mutant sets a flag around `f->sync()` in the else arm and skips the drop when it is
       set.
     - The path is reachable. Probe `foreign_throw.cc` lists a foreign File whose sync throws
       EIO, alone or after a dirty g that stages. At head (261230-122008-055bbe), 24 scenarios
       match the reference, 0 differ.
     - At the mutant (261230-122010-a06609), 12 differ: every scenario with nothing staged, in
       plain and full mode.
3. **A dirty failing file and main.** dirty_stage passes at head, 48 scenarios, 0 differ
   (261230-110303-7d830f). At main (261230-110304-0aad6f) the first-file scenarios differ.
4. **Downstream.** Journal main's whole suite runs on faultlab 659e99f (261230-110103-719c2e) and on
   main (261230-110106-81662d), 257/257 on each.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F12 | yes | gap | this branch | io.h's catch (`order_files_and_directory`, the `catch (...)` around the listed-files loop) also drops the point when a listed foreign file's `sync()` throws. CHANGELOG ("or a foreign file's sync") and the lifecycle row claim this. No test fails without it: the oracle's only foreign file, the window injector, never throws. The head is right. | 261230-110059-c86650 (foreign-no-drop: suite 50/50); 261230-122008-055bbe (head: 0 of 24 differ); 261230-122010-a06609 (mutant: 12 of 24 differ) | Add a test where a listed foreign file's sync throws before anything staged, and one where it throws after an own file staged. That can be an oracle `how` (the window's `on_sync` throws after its op) or a value case like `foreign_throw.cc`. Add a fails-without job at a foreign-no-drop mutant (`mutants/foreign-no-drop.py`). | a dropped point leaves the crash model as if it never happened | round 4 |

Non-blocking notes:
- Design round 2 has D6 (the power-cut caveat in the lifecycle row) and D7 (the `reference()` key
  in barrier mode).
- I am a subagent, not a session of my own, so the session-title rule does not apply.

## Not run

- n ≥ 4, mapped stores and keep faults in the oracle.
- TSan beyond CI's linux-tsan leg (green).

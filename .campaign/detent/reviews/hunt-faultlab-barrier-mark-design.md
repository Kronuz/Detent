# hunt-faultlab-barrier-mark review: design

Commit: faultlab:ce71b9ab75faf4d46cef8bd8ab10627a7589a805
Verdict: CHANGES
Date: 2026-12-30

The ruling's oracle is right, and at ce71b9a it ends the class it was built for. It is a true
reference: the same faultfs model runs the same ops with only the kept points, so drop_mark and
forget never run on the reference side. It enumerates every interleaving the ruling names.
Every mutant the ruling lists fails it, and each fails only for its own part. Of my 12 further
mutants of the mechanism, 9 fail the suite. The 3 survivors are one choice inside forget (D2) and
two branches main already had (D5). The one blocker is the test's cost (D1). The oracle runs
past faultlab_model's 300 s ctest TIMEOUT on CI's linux-asan-ubsan and linux-tsan, so CI is red
at the head. That is a deterministic failure, not a flake risk. The fix is test-only, and it can
keep every config.

## Evidence I relied on

Every log below was read whole: its ok/FAIL lines and the oracle's count line.

- Head 261230-035900-51613d: GREEN. "drop oracle: 45024 configs, 0 differ (792 settled names
  before a failing point, data equal)". Every case is `ok`.
- Suite 261230-035956-d0e6b9: 18/18 pass. faultlab_model took 196.36 s.
- Fixture 261230-035959-3847db: FIXTURE EQUAL. Its first log line names the slot's previous
  stamp, fd81cd1, not the commit it ran. The job ran at ce71b9a.
- The 14 fails-without jobs. I diffed every `refs/mutants/hunt-faultlab-barrier-mark/*` against
  ce71b9a. Each is a child of ce71b9a and changes only its named part. Each job fails only the
  case or cases tied to that part:

  | Job | Mutant | Fails | Oracle differ |
  |---|---|---|---|
  | 17bc24 | drop-last-mark | A1 case, oracle, settled-mark case | 17544 |
  | cdf808 | f1-next-point-bytes (≡ next_point false) | oracle | 882 |
  | e3563e | f2-empty-cut | oracle | 9729 |
  | 3e3dd5 | f3-no-shift | oracle | 11922 |
  | 983abc | previous-point | oracle | 1443 |
  | e57d82 | f4-by-epoch | oracle, settled-mark case | 7458 |
  | b9b08f | f5-no-guard | SIGSEGV, exit 139 | (crashed) |
  | 03c862 | stage-by-epoch (F8) | oracle | 1637 |
  | 11d488 | next-point-true (F9) | oracle | 462 |
  | 630c78 | no-push-bytes (F9) | oracle | 269 |
  | 70dee4 | no-repush-erase | oracle | 5106 |
  | ce8c4a | always-flushed | oracle | 324 |
  | df9f1f | dup-next | oracle | 159 |
  | c1358c | no-order-pushed (A2) | oracle, "macOS plain sync_data orders a pushed file's later write at its point" | 708 |

  b9b08f's stdout is now line-buffered. Its last line is `ok` for the A1 case, and the drop
  oracle's count line never prints, so the crash is inside the oracle.
- no-push-bytes is killed, and the kill was measured: job 630c78, 269 differing configs. The
  contributor's "reasoned, not measured" is out of date. Each F8/F9 kill comes through the
  dimension added for it:
  - 03c862's differences all have `stage_h`, e.g. `n=2 events=o0o1c0c1 fail=F. op=name stage_h`.
  - 11d488's have `checkops`, e.g. `n=1 events=o0c0 fail=F op=write checkops prepush tail=2`.
  - 630c78's have `op=split`, e.g. `n=3 events=o0o1o2c0c1c2 fail=..F op=split tail=1`.
- CI run 52726374087 at ce71b9a: linux-asan-ubsan and linux-tsan failed. In both, faultlab_model
  hit "Timeout 300.1 sec". All other jobs passed. The faultlab_model times were gcc 62.1 s,
  clang 58.1 s, linux-arm64 61.1 s, freebsd 61.9 s, macos-arm64 82.2 s and macos-x86_64
  186.0 s. Round 2's run 52680809002, at 90ddf64 (5916 configs), took asan 78.7 s, tsan 25.2 s
  and gcc 2.66 s.

## What I checked myself

Scripts are in `/Users/kronuz/code/Kronuz/Detent/.scratch/detent/review-hunt-faultlab-barrier-mark-design/`:
- `run.sh build|run NAME` copies `$JOB_SRC`, applies `mutants/NAME.sed.<header>` (each must change
  its header) or `patches/NAME.py`, and builds and runs faultlab_model_test Release.
- `run_probe.sh build|run TARGET NAME` builds a probe from this directory against the copy.

1. **Q1, the reference.** `without_failed` (model_test.cc:242-258) runs every kept point whole at
   its open. A failed point does not run at all. Ops run at the same event positions in both runs.
   - The in-flight run differs from it in one way only: a kept point stages h at its check, and
     the reference stages h at its open. h is written once in setup and is never changed, so the
     bytes are equal. What differs is the epoch the stage resolves, which is F8's lookup.
   - `schedules` enumerates every event sequence: opens in order (points are symmetric), each
     check after its open. The oracle crosses that with every failing subset, seven op patterns,
     an op after each check, stage_h (plain, kept=order), pre_push, three tails and three
     mode/kept pairs.
   - It is a superset of round 2's ext_oracle: the same loops plus `split`, a push with no write
     since the point before it.
   - Mutant results at ce71b9a, each a job, where "killed" means the oracle FAILs:

   | Branch | Mutant | Job | Result |
   |---|---|---|---|
   | forget `previous` | always false | 4ae911 | killed, 5390 differ |
   | forget `previous` | staged half only | eed8a5 | killed, 638 |
   | forget `previous` | at_mark half only | dd1b49 | killed, 4695 |
   | forget at_mark at the point | not erased | d9f84a | killed, 9909 |
   | forget `later ? *later : flushed()` | flushed arm → pushed bytes | 75ee8d | killed, 324 |
   | forget `if (!bytes)` | staged push over at_mark | 1f64b2 | **survives**, 0 differ (D2) |
   | forget `bytes && epoch && …` | no epoch guard | 6e4c1b | killed, 241 |
   | forget shift `>` | `>=` | 5bb3fa | killed, 4947 |
   | drop_mark | never drops | 29f480 | killed, 29178 |
   | order_files_and_directory `!staged` (main) | drops after staging too | 60aa28 | **survives** the whole suite (D5) |
   | file::stage at_mark erase (main) | removed | b16d38 | **survives** the whole suite (D5) |
   | file::stage stray insert | removed | f25025 | killed by the full-mode stray case, not by the oracle (0 differ) |

   Equivalent: the stray test's `==` (was `>=`), because `epoch_of` never exceeds
   `marks_.size()`, and round 2's no-at-guard.
2. **D2, the staged-first survivor.** In forget, at_mark's bytes at the dropped point and its
   staged push differ, with no record at the previous point, only when synced() ≠ flushed() at
   the push. That takes a mapped store (or a keep fault), and the oracle has neither.
   - Probe `staged_first.cc` builds that state, at head (a20ad4) and at the mutant (cdcb5f): a
     shared mapping's store is folded, P0 is kept, f is pushed, and D is dropped. order_pushed
     records `mo` at D's point, and the push staged `oo`.
   - In both runs the reachable outcomes equal the reference's at every tail. The per-sector old
     or new choice covers both values.
   - So the choice is unobserved in the one state that makes the two values differ, but not shown
     equivalent.
3. **Q3, F10's narrowing.** `settles_names()` (model_test.cc:112) is `mixed && full && (fail >>
   1) != 0`.
   - In mixed full mode, the op after every open is a create, a write and a full sync. That sync
     settles and clears every mark before the failing point's check, so the point's drop is the
     guard's no-op. A failing point i ≥ 1 has names logged before its open, and the sync makes
     them durable. That is F7, and the predicate is F7's static condition.
   - It holds 1152 configs: n=2 has 3 schedules × 2 subsets × 12 = 72, and n=3 has 15 × 6 × 12
     = 1080. At head, 792 of them differ in names only, with data equal, and 360 match whole.
     Outside the predicate every config is compared whole, and all of them match.
   - Whether the 792 name differences are exactly F7's is probe `patches/f7-exact.py` (job
     ac2a16, cancelled before it ran). It drops the tolerance and keeps, in the reference, each failing point
     whose window holds a full sync. That is exact, because such a sync clears every mark before
     the point's check.
4. **A failed stage (D3, main).** A fault on a listed file's stage (op::sync, `file.h:183-192`)
   throws out of `order_files_and_directory` at io.h:163, before the drop at io.h:173, so the
   point's mark stays.
   - Probe `stage_fault.cc` (head f445b8, main adfda8): create a, a point listing h whose stage
     fails, then create b. With the failed point the outcomes are {ab} {a} {}. Without any point
     they are {ab} {a} {b} {}, and the same holds in full mode.
   - The model keeps a failed point's ordering. main does the same, so this is a hunt row.
5. **The lifecycle table** (`docs/mechanisms/crash-model.md:88-98`) matches the code after F11.
   It has the stage row, the supersede clause and "A settled point's call fails". It has no row
   for D3's event, a listed file's stage failing (D4).
6. **Q4, the timeout.** The 300 s TIMEOUT is not just a tight margin: it already fails on two CI
   jobs (D1).
   - The head oracle costs about 23× round 2's on gcc (62.1 s against 2.66 s). Scaling round 2's
     sanitizer times by that gives asan about 30 min and tsan about 10 min, against a 50 min CI
     test bound.
   - macos-x86_64's 186 s is 62% of the TIMEOUT, and the local suite's 196 s is 65%.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| D1 | yes | defect | this branch | faultlab_model runs past its 300 s ctest TIMEOUT (`CMakeLists.txt:29`) on linux-asan-ubsan and linux-tsan, so CI is red at the head. macos-x86_64 (186 s) and the local suite (196 s) use about 63% of the TIMEOUT. The cause is the 45024-config drop oracle in one test: 23× round 2's cost on gcc. | CI run 52726374087 (asan and tsan "Timeout 300.1 sec"; other jobs 58-186 s); run 52680809002 at 90ddf64 (asan 78.7 s, tsan 25.2 s, gcc 2.66 s); suite d0e6b9 (196.36 s) | Keep every config (D152). Give model_test a drop-oracle shard argument, e.g. by kind × mode/kept, 21 shards of about 2.1k configs. Register each shard as its own ctest test with TIMEOUT 300, each printing its count, the counts summing to 45024. Optionally memoize `reachable(b)` per distinct reference op trace. Do not just raise the TIMEOUT: asan would need about 30 min serially. Confirmed by CI green on linux-asan-ubsan and linux-tsan with each shard under half its TIMEOUT, and a head job whose shards total 45024 configs, 0 differ. | the suite runs within its bound on every CI platform | round 3 |
| D2 | no | gap | this branch | One branch of forget survives: taking the dropped point's bytes from at_mark before its staged push (`types.h:220-226`). Mutant staged-first passes all 45024 configs. The two values differ only when synced() ≠ flushed() at the push: a mapped store or a keep fault, which the oracle never runs. My probe of that state does not tell head from mutant. So the branch is unobserved, not shown equivalent. | 261230-081102-1f64b2 (mutant GREEN, 0 differ); 261230-085039-a20ad4, 261230-085041-cdcb5f (staged_first probe: head and mutant both equal the reference) | Either add a mapped-store op to the oracle (a shared mapping's store folded before a push) and find a config that tells them apart, with a fails-without job at staged-first, or show by a run that the two agree in every crash outcome there. Then keep at_mark-first, which matches `as_of`. | a dropped point leaves the crash model as if it never happened | "" |
| D3 | no | defect | main | A point whose call fails in a listed file's stage (an op::sync fault, before anything staged) keeps its mark: the throw at `io.h:163` skips the drop at `io.h:173`. The crash model then orders the names before the point ahead of later ones, which a run without the point does not. | 261230-081202-f445b8 (head), 261230-082005-adfda8 (main): failed point {ab} {a} {}, no point {ab} {a} {b} {}, in plain and full | Hunt row: drop the point when its first listed stage throws before staging anything (and decide the partial case), then add the case to the oracle (a failing point listing h, with a stage fault). | a failed point never happened | "" |
| D5 | no | gap | main | Two branches of the drop mechanism that main already had are tested by no case. One is `order_files_and_directory`'s `if (!staged)` (`io.h:173`): a point that fails after staging is kept. The other is `file::stage`'s at_mark erase at the point's epoch (`file.h:195`). A mutant of each passes the whole suite. The oracle never lists h on a failing point, and h never has an at_mark record. | 261230-085741-60aa28 (drop even when staged: GREEN, 0 differ); 261230-085743-b16d38 (no erase: GREEN, 0 differ) | Hunt row, with D3: let failing points list h in the oracle, and make h pushed or written after a point, so that these rows (and D3's) have a reference. | a failed point never happened | "" |
| D4 | no | nit | this branch | The lifecycle table has no row for a listed file's stage failing inside the point's call. The mark stays (D3). | `docs/mechanisms/crash-model.md:88-98` | Add the row as the code behaves now, and change it when D3 is fixed. | | "" |

Non-blocking notes:
- F10: the predicate is F7's static condition, and outside it every config is compared whole.
  Inside it, 360 of 1152 configs match whole, and in those a names-only regression would pass.
  The f7-exact probe (ac2a16, cancelled before it ran) measures an exact reference. If it shows 0 differ, swapping it in tightens the
  check, which D152 allows, and removes the data-only tolerance.
- Q5, confirm mapping for correctness. F8 = 261230-035930-03c862 (stage-by-epoch fails-without).
  F9's next_point = 261230-035934-11d488 (next-point-true). F9's pushed-bytes fallback =
  261230-035937-630c78 (no-push-bytes). The passing side is head 261230-035900-51613d and suite
  261230-035956-d0e6b9.
- The F5 nit is closed: b9b08f names the case before the crash.
- I am a subagent, not a session of my own, so the session-title rule does not apply.

## Not run

- Required next round: f7-exact (`patches/f7-exact.py`), which settles Q3. Job ac2a16 was
  cancelled before it ran: `run.sh build|run f7-exact` reruns it.
- Mapped stores, keep faults and power cuts in the oracle (D2).
- h written between a kept point's open and its check. The model stages at check time, which is
  pre-existing.
- TSan on the oracle beyond CI's (timed-out) run.

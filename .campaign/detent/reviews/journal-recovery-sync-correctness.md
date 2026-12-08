# journal-recovery-sync review: correctness

Commit: 2446cb0
Verdict: CHANGES
Date: 2026-12-08

Reviewed against the re-scoped quest (lead's decision of 2026-12-08: the served_* sweep as the
regression guard, the L7 and O3 mutants, strata A2, the recovery-sync doc, the suite). The change
is journal:d842da3 (test, mutants, docs, CMake); journal:2446cb0 only merges main's faultlab pin.
`git diff 10168c3 d842da3 -- include` is empty: no library code changes.

## Evidence I relied on

- Suite 261208-083221-4e6295 at 2446cb0: done, exit 0 (A4; the served_* entries pass, A1's passing run).
- strata 261208-083246-3b15c5 (strata:411c5956, journal 2446cb0): `crash full`, `crash plain`,
  `crash full kill later`, `crash plain kill later` all exit 0, 0 FAIL, 0 BLOCKED (A2).
- The contributor's mutant jobs 261208-083223-d4c0fa (L7) and 261208-083228-7e4f82 (O3): both
  recorded **failed** (exit 0, "the test passed without the fix"), although their logs show the
  mutant killed with real FAIL lines (F1).

## What I checked myself

Scripts in `.scratch/detent/review-journal-recovery-sync-correctness/` (`mutant.py`, `faulted.py`),
each run as a job at 2446cb0 on a fresh checkout, Release.

- Risk 1, completeness. Every serve after a kill goes through `Host::open` (T13's ordering point,
  host.h:678; then each loop's `TurnDriver` constructed in the open, host.h:706-711, whose `TurnLog`
  constructor orders the newest segment, L7, turn_log.h:68, preallocates a new segment with
  `sync_file` + `sync_directory`, turn_log.h:431, since `spares_` is empty after a restart, and
  syncs the open record) or the owned `recover` (O3, journal.h:342). One turn is in flight at a time
  (`TurnLog::stage` refuses a second, turn_log.h:178) and never crosses a segment (`encode`), so the
  only unsynced log bytes a kill leaves are in `newest_segment_`. The doc's three rows hold. But the
  namespace row is not guarded: F2.
- Risk 2, minimum. No clean/unclean signal exists, so none can go stale: L7 and T13 run on every
  open, as before this quest; no sync is added (empty `include` diff). A3's "no added calls" holds.
- Risk 3, mutants. 261208-083907-1ceccd (L7 removed): served_checkpoint, served_append,
  served_found each exit 1 with FAIL lines in plain and full (kills 31; 17 19 21; 33), no crash, no
  timeout. 261208-083911-89ca4c (O3 removed): served_owned exits 1 with FAIL lines in both modes
  (kills 8, 32). The tests are live; only the jobs' recording is wrong (F1). Plain fails at L7
  exactly as full does, despite the consumer's device flush: the plain sweep is not vacuous.
- Risk 4, errors. 261208-083919-8b1d44 (`faulted.py`): kill after each mutation, then the restart
  with the n-th `sync`, `sync_directory` (ordering points included) or `flush_device` failing
  (n 1..8, before and after its effect, 4 draws), then a cut: append, checkpoint and owned, both
  modes, about 40,000 restarts; every one either refused (threw) or kept what it served, 0 FAIL.
- Namespace coverage. 261208-083915-a20d82: with T13, L7 and the preallocation's `sync_directory`
  all removed, served_close still passes in both modes (served_found fails, through L7). With
  `host_serve` reading a closed group's status instead of opening it (the `STATUS` test patch in
  `mutant.py`): passes at the code (261208-085340-f7cc9a), fails at kill 11 in both modes with the
  three removed (261208-085345-b0a17f: "group 1 keeps what the restart served, {(closed):}, not
  {a-state:}"), passes with T13 alone removed (261208-085349-e313c0; L7's device-wide ordering
  point covers it, as the doc says).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | gap | A1's fails-without jobs cannot pass: `test/mutants.py` exits 0 when the mutant is killed (`return 0 if killed`), and a `--fails-without` job must exit nonzero, so both are recorded failed although the mutants die with FAIL lines. A1 has no fails-without evidence. | 261208-083223-d4c0fa, 261208-083228-7e4f82 (state failed, note "the test passed without the fix"; logs end KILLED); test/mutants.py `main` | Resubmit both inverted, as journal-rule5-power-cut did (261201-174458-345b32): `--for A1 --fails-without -- bash -c '! python3 test/mutants.py served-turn-unordered -DCMAKE_BUILD_TYPE=Release'`, and the same for served-manifest-unsealed. |
| F2 | yes | gap | served_close cannot fail on the case it names (a's close: the table commit). `host_serve` records only bundle and batches, and its `Group::open` of a closed group reopens it with a durable commit of its own, so a lost close rename is invisible: the case passes with every namespace ordering point of the open removed. The doc's namespace row (T13) has no test that fails without it. | 261208-083915-a20d82 (passes at T13+L7+PREALLOC); 261208-085340-f7cc9a / 261208-085345-b0a17f (status-reading serve: passes at the code, fails at the mutant, both modes); test/record_order_test.cc `host_serve` | Have `host_serve` serve a closed group's status without opening it (the `STATUS` patch in the probe's `mutant.py`), and add a fails-without job at a mutant removing T13, L7 and the preallocation's `sync_directory` (one mutant: they are redundant, so none fails alone); name it in the doc's Mutants table. |
| N1 | no | nit | The owned `recover` calls the consumer's `replay` and `restore` before O3's `sync_directory` (journal.h:286-342). The doc's "its `sync_directory` before it serves" holds for what `recover` returns, not for the callbacks. | journal.h | Say "before `recover` returns"; a consumer acts on callback data only once `recover` returns. |
| N2 | no | gap | `settle_damage` commits the table's lost/bound verdict from inside the `TurnLog` constructor before L7 (turn_log.h:58 vs 68), so it rests on a tail that may be unsynced. It needs media damage and a kill together; this is record-order's domain, not this quest's. Not probed. | turn_log.h:57-68, host.h `settle_damage` | Owner's call; a probe, if wanted, in journal-record-order's sweep. |
| N3 | no | nit | A restart with a different loop count re-partitions via `TurnLog::read`, which reads the killed generation without L7. It copies records into synced new logs, so it looks safe, but no served_* case covers it. | turn_log.h:74-77, host.h `open` (`repartition`) | Optional served_repartition case. |
| N4 | no | nit | The plain sweep flushes the device after the serve (the contributor's ruling, matching sync-mode.md). The quest's background reads "with or without the consumer's own flush". Plain without a flush (only the prefix promise) is not swept by served_*. | test/record_order_test.cc `served` | Lead to confirm the ruling; no code change needed. |

## Not run

- No measurement: the cost criterion was dropped in the re-scope, and no library code changes.
- No real-device crash (VM or power) run. The guarantee is shown only in faultlab's model of
  `F_FULLFSYNC`, ordering points and plain syncs.
- Linux paths (`fdatasync`, `io_uring` completion) and sanitizers are CI's.
- No independent check of strata's sweep beyond reading job 261208-083246-3b15c5's result.

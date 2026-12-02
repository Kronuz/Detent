# faultlab-flush-device review: correctness

Commit: faultlab:08dcfcb7fd28c5d2ff346361f31d9cd8a744f1a2
Verdict: CHANGES
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261201-182016-b638e0 (model + faultfs tests at 08dcfcb, exit 0): the five new model_test cases
  pass; they check values (512-byte views, both crash outcomes reached, errno, op counts).
- 261201-182023-b8ac8c (recorder_test at 08dcfcb, exit 0): `flush_device` is one event, replayed
  on the real PosixIO and the shadow, in full and plain mode; a fault before records nothing, a
  fault after records the event; the cut after the flush keeps the plain syncs' name and bytes,
  the cut before it may lose them.
- 261201-182025-aed8ac (fails-without at mutant faultlab:983bf7e, exit 8 as required): the four
  plain-mode cases FAIL and the full-mode case passes, which is the right reason for a plain-mode
  no-op (bytes, names, ordering-point staging and the `after` fault all go unsettled).
- 261201-182027-97e372 (suite at 08dcfcb, exit 0) and CI run 46794304140 on the branch (success).

## What I checked myself

Scripts in `/Users/kronuz/code/Kronuz/Detent/.scratch/detent/review-faultlab-flush-device-correctness/`:
`run.sh CASE...` builds `faultlab_model_test` at `$JOB_SRC` and compiles `probe.cc` (or
`$PROBE_SRC`) with its compile and link lines; each case crashes 128 seeds and prints every
outcome (`name=first byte`).

- 261201-182756-c18040 at 08dcfcb, exit 1:
  - `control` (pushed create, flush): PASS, 128 x `a=n`.
  - `rename` (create tmp, sync, plain `sync_directory`, unsynced `replace tmp final`, flush): FAIL,
    128 x empty. Every crash loses the file under both names; a real device flush keeps `tmp`
    durable and the rename either happened or not.
  - `remove` (pushed create a, unsynced `remove a`, flush): FAIL, 128 x empty; a real crash may
    keep `a`.
  - `recreate` (pushed a=x, unsynced remove and create a=y, flush): FAIL, 128 x `a=y`: the
    unsynced create is made durable, `a=x` never survives.
  - `overwrite` (durable c, pushed a=a, unsynced `replace c a`, flush): FAIL, 61 x `a=c`,
    67 x `a=c c=c`: the unsynced rename is always durable, and half the crashes show one inode
    under two names, which no real crash produces; `a=a c=c` never appears.
- 261201-182758-6010ad at 08dcfcb, exit 1:
  - `switch-flush` (plain sync and directory sync, `set_flush_mode(full)`, flush): FAIL, 65 x
    empty, 46 x `a=` (cut bytes), 17 x `a=n`.
  - `switch-sync` (plain directory sync, `set_flush_mode(full)`, a full `File::sync`): FAIL,
    67 x empty, 61 x `a=n`.
- 261201-182959-c7a1b8 at faultlab main 83fbde7 (`PROBE_SRC=probe_main.cc`, `switch-sync` only),
  exit 1, the same 67 / 61 split: `switch-sync` is pre-existing, not introduced here.

Read: the diff of 08dcfcb and 983bf7e, `filesystem.h` (`settle_log`, `settle_staged`,
`push_directory`, `rebuild`'s log replay), `file.h` `flush`, `io.h`, `recorder.h` `primitive`,
completion:9ca83cc `io.h` and `docs/mechanisms/flush-mode.md`.

Answers to the lead's questions:

1. The model of the bytes and the ordering points is right, and it leaves unsynced writes and
   never-synced names unsettled (conservative against Linux's `syncfs`, which writes back
   everything, but exactly completion's contract "for the writes already synced"). The names
   are wrong: `settle_log` copies each touched path's *current* name into the durable map, which
   is right for `sync_directory` (it settles every op of the directory) but not for a subset of
   the log. A flush after a pushed name and a later unsynced op on the same path settles the
   unsynced op or drops the pushed one (F1). In full mode it also ignores pushes a plain phase
   left (F2).
2. Yes. `io::flush_device` is `sync_directory`'s shape (lock, `enter`, `check`, fail before,
   effect, `collect`, fail after); the power-off fault fails it before. model_test checks both
   modes by value; the recorder's `primitive` is the one `sync_directory` uses.
3. Yes (b8ac8c), with both pairings; the shadow's snapshot after the event is device-wide, as a
   device flush is.
4. Yes, by value; the mutant fails the four plain cases for the right reason. They do not cover a
   later unsynced op on a pushed name, which is why F1 passes them.
5. No. `verify` compares current names and bytes, which the real IO's mode does not change; the
   earlier recorder tests never call `flush_device`, and the new test runs the plain pairing too.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | `flush_device` in plain mode settles the pushed log entries through `settle_log`, which sets each touched path's durable name to its *current* name. A later unsynced op on that path is thereby made durable (`recreate`, `overwrite`) or the pushed op is lost (`rename`, `remove`), and a crash can show states no device produces: a file gone under both names, one inode under two names after a rename. | 261201-182756-c18040; `include/faultlab/faultfs/filesystem.h:295-296` with `settle_log` at 480-501 | Settle the pushed entries by applying them in log order to `durable_names_` (as `settle_staged` applies an ordering point's prefix) and erase them, leaving later ops in the log for the crash to replay; keep `settle_directory`'s current-name copy. Test: the four probe cases (`rename`, `remove`, `recreate`, `overwrite`) in model_test, each checking the outcome set by value; they fail at 08dcfcb. |
| F2 | yes | defect | `flush_device` in full mode is a no-op even when plain-mode pushes are pending (after `set_flush_mode(full)`), so its F_FULLFSYNC leaves pushed bytes and names losable, while a full `File::sync` settles the pushed bytes ("a full sync after plain ones flushes the drive" in model_test). | 261201-182758-6010ad (`switch-flush`); `filesystem.h:296` (`if (plain())`) | Drop the `plain()` guard: with nothing pushed, settling the pushes is the no-op full mode needs, and the doc's "in full mode it changes nothing" stays true. Test: `switch-flush` in model_test; it fails at 08dcfcb. |
| N1 | no | gap | Pre-existing, now two mechanisms: a persisting sync (full `File::sync`, full `sync_directory`, a full ordering point) runs `settle_staged`, the device flush without the pushed names, while `flush_device` settles the names too. The docs say both are "the device flush". | 261201-182758-6010ad and 261201-182959-c7a1b8 (`switch-sync`, same 67/61 at main 83fbde7) | One device-flush routine (staged, pushed bytes, pushed names) called from every persisting sync and from `flush_device`; owner's call whether it belongs in this quest. |
| N2 | no | nit | The new recorder test runs after `fs::remove_all(.scratch/recorder-<pid>)`, so its `flush-plain` and `flush-full` directories stay behind on every run. | `test/recorder_test.cc:164` | Move the test above the cleanup line. |
| N3 | no | nit | `op::flush_device` is inserted mid-enum, renumbering `create` through `lease`; nothing in faultlab, journal's tests or the seed scenarios uses the numbers. | `include/faultlab/faultfs/types.h:29` | None needed; append it last if a numeric use ever appears. |

## Not run

- The recorder test at the mutant (A2 does not need a fails-without; only the model test ran there).
- A fixed variant of F1 or F2: the suggested fixes are not built here; the probe cases are their tests.
- Cross-directory renames or links under a plain flush (`push_directory` marks by `parent(e.a)`, as
  `settle_directory` settles by it): pre-existing, outside this quest.
- Linux and FreeBSD hosts: the probes use the macOS platform model, which is platform-independent code.
- Sanitizers (CI's).

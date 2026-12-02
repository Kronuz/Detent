# consensus-create-from-capture review: correctness

Commit: consensus:4dedd1851dbbe31952af63a85ab7070b992b26b1
Verdict: APPROVE
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

The evidence, probes P1-P4 and their scripts are in `consensus-create-from-capture-durability.md`;
this file adds the correctness questions.

## Evidence I relied on

Same jobs as the durability review: 12cf51, 11497b, 893e56, 40de43, 8397eb, and CI run
46830266770 (TSan and ASan green; macos-x86_64 still running when written).

## What I checked myself

| Probe | Job | Result |
|---|---|---|
| P5 `malformed`: capture through 0, capture term 0, a joiner configuration; a capture over the replacement pool; an empty capture; a capture at epoch 5 | 261201-232230-9b1179 | 0 failures: the three refusals are `std::invalid_argument` with DRIVER.md's messages and leave the disk unchanged; the oversized capture fails `length_error` "checkpoint application chunk bound", no Sink Fenced, absent after close and after restart; the empty capture founds and recovers empty; epoch 5 founds (at epoch 0) |
| worker_test `partial_control_pack` pool sweep, hard 1335-1370 x control 1170-1200, all four checks per point | head 261201-232238-e760f4, main 261201-232240-26fcd6 | the passing region is the same quadrant at both commits, its corner moved from (1343, 1179) at main to (1359, 1191) at head; at head (1358, 1191) fails the election, tick and pack-denial checks and (1359, 1190) fails "cannot fund continuation pack" |

Scripts: `wt_patch.py` (pools from `WT_HARD`/`WT_CONTROL`), `wt_sweep.sh`; raw points in
`sweep-261201-232238-e760f4.txt` and `sweep-261201-232240-26fcd6.txt`.

Answers:

- Q2 term and membership: `check_whole` reads the recovered hard state, base, configuration and
  founding roles past the Driver, for plain voters and for roles with a witness (12cf51); P4 shows
  the closed-into-table path restores the same and elects at term + 1.
- Q3 refusals: `exists` for stored, closed and opened (40de43); term below, cancelled token
  (40de43); joiner and no boundary (P5); failed loop surfaces EIO, no internal retry (P2).
- Q4: 4dedd18 does not loosen worker_test (sweep above: same checks, same shape, the minimum moved by
  the 16 + 12 bytes the closed hard state adds). The faultlab `op` enum gained `flush_device` before
  `create`; consensus names ops only by enumerator (driver_close_test.cc:1039, driver_leave_test.cc:534-620),
  never by value. `flush_device` is pure virtual in completion 9ca83cc (io.h:281), both test IO
  wrappers forward it, and journal dbd0dc4 calls it only from `Host::flush_device`, which consensus
  never calls; faultfs's directory-sync change applies only in plain flush mode, which no consensus
  test sets. Suite 197/197.
- Q5: the tests check values (hard state fields, base, frontier fields, artifact bytes, placement
  index and term, the applied range); the mutant fails on those values (893e56).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| C1 | no | gap | The suite does not test the joiner and no-boundary refusals DRIVER.md lists. | P5 9b1179 | Two lines in `refused`. |
| C2 | no | nit | An oversized capture ends the founding as a capture throw does (`length_error`, row fenced quietly, absent); "Ending early" names only a cancel and a read that throws. | P5 9b1179 | Name it. |
| C3 | no | nit | A capture's `epoch` is ignored (the group founds at epoch 0), unstated in DRIVER.md. | P5 9b1179; worker.h `create_from_capture` | One clause. |
| C4 | no | gap | `test/driver_mutants.py` is outside the file set (journal "Blocked on"); its one entry is the A2 fails-without, so option (a) is the right one. | `campaign status` | Lead: add it to the file set. |

## Not run

Multi-threaded completion; Xapiand's consumer path (strata refound).

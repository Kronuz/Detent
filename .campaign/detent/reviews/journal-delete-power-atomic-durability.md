# journal-delete-power-atomic review: durability, round 3

Commit: journal:518a2090d32fe7b6d9d12b5443778e416239e158
Verdict: APPROVE
Date: 2026-12-07

Round 2 approved journal:909f158. This round reviews 909f158..518a209 (one commit: the staged
close is withdrawn after `io_->flush_device()`, `verify` no longer admits a lost late close, and
docs name the flush and `Order`). The fix sits in the delete's lifecycle, so I re-read the whole
mechanism at 518a209: `delete_group` (host.h:352-376), `close_group`, `commit_closes`, `hold`,
`lose` and `park` (every `closes_` writer), `update`, `commit`, `remove_orphans`, `mark_lost`;
faultfs's `flush_device` (a fault with `after=false` fails before it flushes, `after=true` after),
and host_delete_test's `verify`, `crash_in`, `crash_finish_in` and `failed_flush`.

## Evidence I relied on

Read whole, all at journal:518a209:

- 261207-110855-4a75b3 and 261207-092944-8e458d `crash_plain`: 7 kinds, 6,642 checks, 0 failures;
  the late kinds give 138 whole (closed) and 62 gone over cuts 1-20, so no outcome reads `stored`.
- 261207-110856-b60203 and 261207-092948-1e81d0 `crash_finish_plain`: 43,421 checks, 0 failures.
- 261207-110856-ee701c and 261207-092953-ed1868 `crash_split_plain`: 404 checks, 0 failures.
- 261207-110857-206140 and 261207-093003-c1b6f0: full `crash`, `crash_finish`, `refused`
  (`failed_flush` included): 0 failures.
- 261207-110856-1f146a, 261207-092958-d9ccf7 (`delete_tear`), 261207-110857-f7c8cc,
  261207-093007-e218bf (`power`, `power_one`): torn by the delete 0, every variant.
- Suite 261207-093022-90a2f0: 132 of 132 passed.
- Fails-without 261207-093012-f4f0f0 at journal:4963964 (518a209 with only the erase moved back
  before the flush): exactly `failed_flush(true)`'s 3 checks fail. 261207-093017-1b9505 at
  journal:73333d7 (518a209 with only the flush removed): 324 failures, the three late kinds at
  every cut 1-19: 70 each "never another status (1)" or "c stays closed" (the close lost, which
  the old verify admitted as whole), 19 each "the turn log lost this group" and 19 each
  status 3 (lost). 324 - 114 = 210 = 3 x 70: the old verify's admissions, exactly.

## What I checked myself

Scripts in `.scratch/detent/review-journal-delete-power-atomic-durability-r3/` of the home
checkout: `run.sh "CASE MODE"...` builds `probe.cc` inside `host_delete_test.cc`'s translation unit.
The probe adds a kind, `staged close`: a's close deferred and left staged (no `commit_closes`), so
whole is `stored` with its checkpoint.

Risk 1, cuts between the flush, the withdrawal and the first update. The withdrawal is memory only
and nothing can throw between it and `update` (a map erase), so the cut set is round 2's: cut 0
before the flush, cut 1 after it, then the commit's writes. Probes at 518a209:

- 261207-111504-9d6e36 `staged plain` (20 mutations, cuts 0-20, 10 draws: 148 whole, 62 gone),
  `staged full` (43 whole, 41 gone), 0 failures. After every cut delete the probe also runs
  `commit_closes`; no cut leaves the group closed, closed-and-deleted, or deleted with its close
  committed. After an uncut delete `staged_close` is false and `commit_closes` returns 0.
- Same job, `commit_fail`: the delete's first ordered commit faulted before the rename and after
  it, plain and full, every draw: it throws, the group is in doubt, the close is withdrawn,
  `commit_closes` closes 0, and after a power cut the reopen finds it stored whole or gone; 264
  checks, 0 failures. Deleted-but-still-staged is unreachable: on success or a commit failure
  the close is gone; only a failed flush keeps it, with nothing written.
- `commit_closes` on another loop: its contract is "with no loop running", and `race_owner` (same
  job) shows a `commit_closes` off the staged group's loop aborts on the range table's owner check
  (debug), so it cannot commit that group's close while its loop deletes it.

Risk 2, a failed flush, then a retry cut at every mutation. 261207-111455-0b2ba7 (plain) and
261207-111500-1da927 (full), every kind plus `staged close`, the flush faulted unapplied and
applied: each first delete throws EIO with the group not in doubt and not deleted, a staged close
stays staged, and every retry cut 1-20 leaves a whole or gone (plain 148/62 or 146/64, full
43/41 or 42/42), 0 failures (15,930 and 6,940 checks). Retry cut 0 (power off before the retry's
flush), with the failed flush unapplied, plain: 7 of 10 draws per late kind read the close lost
(status `stored`, or c `stored`). That is the close's own window, identical to a cut before any
delete (Ruling 7, host-delete.md "A cut before the delete's first mutation is not the delete's"):
the failed flush wrote nothing and the group is not in doubt, so it is never in doubt with its
close lost. With the flush applied, cut 0 loses nothing.

Teeth: 261207-111518-921172 runs `retry plain` and `staged plain` at journal:4963964 (the C1
mutant). It fails exactly 2 checks, "the failed flush keeps the close staged" (staged, unapplied and
applied), the intended kill; its other 21 FAIL lines are the unchecked retry cut 0 above, the same
21 printed at the fix, where the probe resets the count. `staged` passes at the mutant too: the
withdrawal's place has no disk effect, only the in-memory close after a failed flush.

Risk 3, the tightened `verify`. It is strictly narrower than the old one (two disjuncts removed,
no branch added), so it admits nothing the old rejected. It rejects a lost late close at every cut
`crash_in` sweeps (1b9505: every cut 1-19, 70 per kind). `crash_finish_in` starts at cut 0 but
calls `verify` only when the cut left a filed `deleted` entry with artifacts, which a cut 0 never
does (b60203 and 1e81d0 pass), so no cut-0 lost close reaches the strict check.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| D1 | no (resolved r2) | defect | Round 1's unflushed close kept over torn bytes. | 4a75b3, 8e458d | Done |
| D2 | no (resolved r2) | defect | Round 1's split node removed after a plain directory sync. | ee701c, ed1868 | Done |
| N5 | no (resolved) | nit | The staged close was erased before the flush (correctness C1). It is now erased after it; `failed_flush` pins it. | f4f0f0 (3 checks), 921172 (2 probe checks), 9d6e36, 0b2ba7 | Done |
| N6 | no (resolved) | nit | The `delete_group` comment now names the flush (host.h:350-351). | 518a209 | Done |
| N1 | no | defect | Kill then power cut in the finishing open: pre-existing, documented (host-delete.md "Ordering"), still open in both modes; unchanged by this round. | round 2: 949acf, cca8f6 | Owner's call, as in round 2 |
| N4 | no | gap | The flush runs in every mode, redundant where syncs reach the medium (macOS full, Linux); unchanged. | round 2: ecc688 | Option, as in round 2 |
| N7 | no | nit | host-delete.md says "A failure in step 2 leaves the group in doubt", but step 2 now begins with the flush, whose failure changes nothing (as the step itself says). | `git show 518a209:docs/mechanisms/host-delete.md`, "The steps" | "A failure in step 2's commit" |

## Not run

- The suite, sanitizers and CI, and the A3 benches: relied on through the jobs above, not rerun.
- A failed device flush on real hardware: faultfs models it as nothing flushed or all flushed.
  A Linux `syncfs` whose error consumes the dirty state (a retry that succeeds with an earlier
  commit dropped) is not modeled; on Linux the close's own `fsync` already reached the medium.
- Strata's two-disk sweep at journal:518a209 (A1b): round 2 compared it at 416c509; this delta
  changes no disk write, so I did not rerun it.
- A concurrent `commit_closes` in a release build (no owner check): a contract violation, shown
  only through the debug owner check.
- This reviewer ran as a subagent, not a session of its own, so no session title applies.

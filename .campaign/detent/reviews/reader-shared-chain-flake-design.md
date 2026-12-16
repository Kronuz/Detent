# reader-shared-chain-flake review: design

Commit: 3f0e6fdf1fe1f840257f1352804338f6eea68fde
Verdict: APPROVE
Date: 2026-12-15

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Re-review of D1's fix, Detent:29abb9a3..Detent:3f0e6fdf (code commit Detent:a8ddde18; Detent:a071e037
and Detent:3f0e6fdf touch only the journal). The previous round's evidence and sweep (round 1,
Detent:29abb9a3) stand for everything this range does not touch: the range changes
`tests/detent_reader/thread_count.hh` and the two fork tests' call sites only.

## Evidence I relied on

- None at this commit: the converge item refused the contributor's criterion-tagged jobs, so no
  suite, A4 or fails-without job has run at Detent:3f0e6fdf. Round 1's A4 jobs ran other code.

## What I checked myself

Scripts under `.scratch/detent/review-reader-shared-chain-flake-design/`:

- `fork_x20.sh`, job 261215-172949-648dcc (no `--for`): builds `test_reader_core` at Detent:3f0e6fdf
  (RelWithDebInfo, the A4 command) and runs fork_adoption, fork_adoption_lagging_list,
  fork_after_lookup and fork_after_lookup_lagging_list 20 times. Exit 0 in 96 s; the log (47 lines, read whole)
  shows the build of `test_reader_core.cc` at this commit, `ok` in each of the 20 rounds and no FAIL line.
- The follow-up's A2 grep at Detent:3f0e6fdf (`git grep -nE "thread_count\(\) *(==|!=|<|>)" 3f0e6fdf --
  tests`, by hand): names `test_reader_switch.cc:113` and `:265` only, both in the follow-up's file
  set. Line `test_reader_core.cc:1312` is gone; the follow-up's A2 is attainable from its own files.
- The whole lagging-list mechanism, by reading Detent:3f0e6fdf:
  - `ListedThenGone` (`thread_count.hh:111-155`): the constructor takes `thread_ids()`, starts the
    two threads, waits until both run (`started_`), and records the ids added (`ids_`). The caller's
    `before` is taken after that, so it lists both, the same ordering round 1's hook had. `leave()`
    joins them and polls `thread_ids()` until none of `ids_` is listed, failing at 30 s with
    `std::_Exit(1)` and a line naming the ids and the ones still listed. Off, it starts none and
    `leave()` returns at once. No unbounded wait remains in the mechanism.
  - `ids_` could also take an unrelated thread started inside the constructor's window. At both
    call sites none starts there: the writer is reset (fork_adoption, `test_reader_core.cc:1295`)
    or out of scope (fork_after_lookup, `:1356-1359`) before it, and the reader core starts no
    thread. Such a thread would make the wait longer, failing at 30 s, never shorter.
  - `await_started_gone` (`thread_count.hh:99-110`): the loop and deadline are round 1's, moved
    verbatim; only the failure message changed, from counts to the started ids still listed and
    `before`'s ids (what the follow-up's A1 asks for).
  - Call sites (`test_reader_core.cc:1308-1310, 1335, 1362-1364, 1368`): `before` is still taken
    between construction and `leave()`, and each test still waits with `await_started_gone` before
    the fork (fork_after_lookup) or the waitpid (fork_adoption).
- D152, no check loosened: `leave()` went from a count wait with no deadline to an identity wait
  with a failing deadline (stricter: a count could end while a hook thread stays listed and another
  `before` thread left); `await_started_gone` keeps its condition; the child checks, the `read`
  checks and `mappings(store) == 0` are unchanged (the diff touches no CHECK).
- Contracts: `.campaign/detent/quests/reader-switch-thread-identity.md` Contracts names
  `ListedThenGone` and `await_started_gone` in `thread_count.hh`.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|
| D1 | no (fixed) | defect | Round 1: `ListedThenGone::leave` waited on a thread count with no deadline (`test_reader_core.cc:1312` at Detent:29abb9a3), outside the ruling's identity rule, and the hook was file-local, so the follow-up could not pass its A2 nor share the hook. Fixed at Detent:a8ddde18: the hook and `await_started_gone` live in `thread_count.hh`; `leave()` waits on its own threads' ids to 30 s; both failures name the ids. The follow-up's A2 grep no longer names a line outside its file set, and the four fork tests pass 20 runs at the fix. | `thread_count.hh:94-155` at Detent:3f0e6fdf; A2 grep by hand (above); probe 261215-172949-648dcc | Done at Detent:a8ddde18. The contributor still owes A4's fails-without at this head (status lists 261215-145042-f3c80c and 261215-145045-927668 as stale: the test changed) | Thread waits compare identities, polled to a deadline | round 2 (A4, Detent:41710f7d) |
| N1 | no | nit | The lease wait compares a count (`leases(store) == 3`), not the generations expected (the table's two and the reader's one), so it does not match the ruling's identity rule. A wrong set of three would end the wait; the charge check still runs after it, so no defect is hidden today. Unchanged at Detent:3f0e6fdf. | `tests/detent_reader/test_reader_core.cc:1208-1213, 1245-1258` | Optional: wait until the `.lease` names equal {the selected generations, the reader's}. | Waits compare identities | "" |
| N2 | no | nit | Thread ids on Linux and FreeBSD are cyclic; a reuse would end a wait early, not hang it. Addressed: `await_started_gone`'s comment now says so (`thread_count.hh:97-98`). | `tests/detent_reader/thread_count.hh:97-98` | Done. | Thread waits compare identities | "" |

## Not run

- No fails-without at this head: I did not rerun the count-wait mutant against the moved hook. The
  hook's ordering is round 1's, so I expect the mutant to hang there as before, but that is A4's
  evidence for the contributor to resubmit, not shown here.
- No suite, sanitizer or CI run at Detent:3f0e6fdf; no Linux or FreeBSD run of the moved hook.
- Session: run as a subagent of the lead, so not titled `detent · reviewer reader-shared-chain-flake design`.

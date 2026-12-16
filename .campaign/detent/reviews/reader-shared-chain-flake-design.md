# reader-shared-chain-flake review: design

Commit: 29abb9a313117e115385e7a56f10f55e5903903e
Verdict: CHANGES
Date: 2026-12-15

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Reviewed: the lead's converge ruling (2026-12-15) against the code at Detent:71245085 (head
Detent:29abb9a3), the quest file, the follow-up quest reader-switch-thread-identity, and the
journal. The ruling's class and design are right; one site of the class remains in this quest's own
file set, and it makes the follow-up's A2 unattainable from the follow-up's file set.

## Evidence I relied on

- A4: 261215-145042-f3c80c, 261215-145045-927668 (fails-without at the count-wait mutant: both
  lagging-list hooks fail at the 30 s give-up), 261215-151551-743ea7 (x20 at the fix), probe run
  49671978019 checked by 261215-164351-8191fd (macos-15 arm64: 120 idle, 120 beside hogs, no hang).
  Enough to show the identity wait ends main's hang and the hook reproduces it.
- A1/A2: 261215-112955-5e3602 (shared_chain_late_lease fails at main's single collection); the
  journal's CI run 49626769608 (49 of 400 at main under load, 0 of 400 at the fix).
- A3: 261215-151601-9961b1 (suite at Detent:71245085). I did not rerun any of these.

## What I checked myself

Scripts under `.scratch/detent/review-reader-shared-chain-flake-design/`:

- `a2_grep.sh`, job 261215-172341-c212da: the follow-up's A2 grep at this commit; passes when a line
  outside `test_reader_switch.cc` and `thread_count.hh` matches. Same grep run by hand at the
  worktree: it names `tests/detent_reader/test_reader_core.cc:1312` (D1).
- `tid_unique.sh` / `tid_unique.cc`, job 261215-172342-c275c4: on macOS, 40,000 threads started and
  joined in batches of 8; each id (pthread_threadid_np, the THREAD_IDENTIFIER_INFO id `thread_ids()`
  lists) must be new, increasing, and listed by `thread_ids()` while the thread runs (risk 2).
  Both jobs were queued behind the host's queue when I wrote this; the lead reads their results.
- Risk 1 sweep by reading (`git grep` for thread_count, task_threads, /proc/self/{task,fd,maps},
  F_GETFD, `.lease` counts, `mapped_bytes`, `.generations` checks across tests/), each site checked
  for an asynchronous releaser between the action and the check:
  - In the class: `test_reader_switch.cc:113` (`threads_settle`, a count to 5 s, also behind its
    callers at :254-256, :325, :333), `:265` (single-instant `thread_count() == before`), `:335`;
    all named by the follow-up. `test_reader_core.cc:1312` (D1), not named anywhere.
  - Not in the class (no lagging releaser, or the test already waits on the cause):
    `test_disk_store.cc:207-214` (polls collection until the lease leaves),
    `test_paged_root_reclaim.cc:29-37` (waits for an exclusive flock), `test_directory_ownership.cc:50,62`
    (after `domain.close().wait()`), `test_trusted_paths.cc:154-159` (no retirement runtime),
    `test_trusted_restart.cc:416-426` (each `GenerationWriter` is fresh: the previous one's
    destructor closed its domain), `test_paged_root_partial_reclaim.cc:97-107` (the test's own
    flock, released synchronously), `test_agent_store.cc:369-496` (no retirement runtime),
    `test_reader_switch.cc:333-338` descriptors and mappings (the publisher is another process; the
    reader core has no retirement runtime, `src/detent_reader/core.cc:534` attaches with
    `ViewLimits::prepared()`, so close releases synchronously), `test_reader_core.cc:1370, 1391`
    mappings after a synchronous close.
- Risk 3 by reading the diff: the charge oracle (`test_reader_core.cc:1262-1272`) is unchanged; the
  new loop waits for the writer's retirement worker to release the superseded head's lease (the
  cause, journal "The cause" 1-2, `generation_writer.cc:108`'s runtime) and fails at 10 s naming the
  store's leases and the reader's generations instead of passing. A reader that kept a second
  generation, or offered a collected delta, still fails. Not a loosening (D152). The late-lease hook
  holds delta 13's lease through the first collection at 15, the same ordering the writer's lag
  produces.
- Risk 2 by reading: macOS `thread_identifier_info.thread_id` is a 64-bit system-wide id that is not
  reused within a boot (the probe above shows it for this host); a thread that ended between
  `task_threads` and `thread_info` answers no info and is left out (thread_count.hh), so a dead
  reader never keeps the wait going. Linux `/proc/self/task` tids and FreeBSD `ki_tid` are
  allocated cyclically: a reused id would need the pid space to wrap within the wait, and would end
  the wait early (a false pass), never hang it (N3).
- Risk 4: `state.json` gives reader-switch-thread-identity `needs: [reader-shared-chain-flake]` and
  files `tests/detent_reader/test_reader_switch.cc` only: disjoint from this quest's set, landing
  after it. Sound, except that its A2 and its A1 hook depend on code this quest keeps file-local (D1).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|
| D1 | yes | defect | The ruling says thread waits compare `thread_ids()` sets and no test relies on a count, but this quest's own hook still waits on a count, unbounded: `ListedThenGone::leave` loops `while (t::thread_count() > before.size() - threads_.size())`. The follow-up's A2 (`git grep -nE "thread_count\(\) *(==\|!=\|<\|>)" -- tests` names no line outside `thread_count.hh`) matches this line, which is outside the follow-up's file set, so the follow-up cannot pass A2. Its A1 also asks for the same lagging-list hook in `test_reader_switch.cc`, while `ListedThenGone` and `await_started_gone` are file-local to `test_reader_core.cc`: the follow-up would copy them (two shapes). | `tests/detent_reader/test_reader_core.cc:1312`; `.campaign/detent/quests/reader-switch-thread-identity.md` A1, A2, Contracts; probe 261215-172341-c212da | Move `ListedThenGone` and `await_started_gone` into `thread_count.hh`. `leave` records its threads' kernel ids (the `thread_ids()` difference across their start) and waits until `thread_ids()` lists none of them, to a deadline whose failure names the ids; `await_started_gone`'s failure names the started ids too (the follow-up's A1 asks for that). Test: the four fork tests and both `*_lagging_list` variants pass at the fix (the existing A4 jobs' command), and `a2_grep.sh` at the fix finds no line outside the follow-up's file set (it then exits 1). Add `ListedThenGone` and the wait to the follow-up's Contracts. | Thread waits compare identities, polled to a deadline | round 2 (A4, Detent:41710f7d) |
| N1 | no | nit | The lease wait compares a count (`leases(store) == 3`), not the generations expected (the table's two and the reader's one), so it does not match the ruling's identity rule. A wrong set of three (the reader's lease gone while a superseded one stays) would end the wait. The charge check still runs after it, so no defect is hidden today. | `tests/detent_reader/test_reader_core.cc:1208-1213, 1245-1258` | Optional: wait until the `.lease` names equal {the selected generations, the reader's}. | Waits compare identities | "" |
| N2 | no | nit | The ruling and both quests describe thread ids as never reused. On Linux and FreeBSD they are cyclic, so reuse needs the id space to wrap within one wait. A reuse would end the wait early, not hang it. | `tests/detent_reader/thread_count.hh` thread_ids | None needed; worth one clause in the helper's comment. | Thread waits compare identities | "" |

## Not run

- Probes 261215-172341-c212da and 261215-172342-c275c4 had not run when I wrote this (the host's
  queue); D1 rests on the `file:line` and the quest text, not on the job.
- I did not rerun the suite, the fork tests, the CI legs or A2's queued 261215-165858-01ec0e.
- No Linux or FreeBSD tid-reuse probe; N2 is from the allocators' documented behavior.
- I did not check whether tests outside tests/ (bench/, tools/) count threads or leases.
- Session: run as a subagent of the lead, so not titled `detent · reviewer reader-shared-chain-flake design`.

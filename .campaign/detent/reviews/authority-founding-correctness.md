# authority-founding review: correctness

Commit: e193a40e6a2d7226a7e2be317775316ab3d7444e
Verdict: CHANGES
Date: 2026-12-22

Re-review of the fix round. Code at Detent:477f3378, mutants and docs at Detent:a55b0847. The
round's jobs ran at Detent:cb020e1c, whose code is the same as the head's (e193a40e adds only the
journal). Lens: correctness, carrying the quest's durability and security questions. The earlier
review (CHANGES at d691c669) is replaced here; F1-F11 keep their IDs below.

## Evidence I relied on

1. Suite 261222-182602-6a3cbb: done, exit 0, "100% tests passed out of 262". test_founding passed
   in 45.7 s and test_state_door in 1.0 s. The one skip, test_local_trusted_paths, is not this
   quest's. I read the log whole.
2. Plain run 261222-182616-4fa528: done, exit 0, test_founding passed in 63.7 s.
3. My earlier probe 261222-175616-7bf879 at the old code (55dae7d2's tree). It failed with 4 FAILs:
   B passed the lock while A cleaned up, then exited 78 on `mkdirat tls` in an unlinked
   `S/.founding`, and no `S/founded` was published. That run confirms F1. Its planted-link and
   planted-file rows passed, matching F2's reading.
4. CI at cb020e1c. Docs: success. RPM: failure, in the founding job only (F12). CI: still running.
   No run exists at e193a40e itself, because the journal commit was not pushed.

## What I checked myself

Scripts are under `.scratch/detent/review-authority-founding-correctness/` (`run2.sh` builds both
binaries at the job's checkout, then runs `probe2.py`).

1. Probe 261222-183448-782ff2, built at e193a40e. It has 4 cases:
   1. `slow-cleanup`: round 1's failing case (A fails at `io_at` with 60,000 entries to remove)
      now passes. B never reaches founding-locked while A is alive. B finds `S/.founding` empty,
      on a fresh inode, and founds whole.
   2. `killed-cleanup`: A gets SIGKILL 0.3 s into its removal, with 59,128 entries left.
   3. `termed-cleanup`: A gets SIGTERM 0.3 s into its removal, with 59,833 entries left.
   In both signal cases B takes the lock only after A dies, finds the leftover (`bulk`, `tls`),
   empties it in step 5 and founds whole. SIGTERM's default action applies during founding: the
   stop handlers are installed after it (`main.cc:402-417`).
   4. `slow-holder` failed. B used another port, and it failed at `S/authority`'s owner lock
      beside A's running daemon ("lock journal owner: Resource temporarily unavailable", exit 1).
      Root cause: two authorities in one S, which is release 1's store exclusion, not founding
      (F13). Rerun 261222-184810-d47c8a gave both starts one port, as test_founding does, and
      passed. B waited 8 s on the lock, past step 3's 5 s, then ran from `S/founded`: exit 0, no
      founded line, no "tries".
2. F1, by reading (`founding.cc:387-464`). Every exit from the try after step 3 goes through
   `abandon`. That covers both catches, `config_error` included (F6), so cleanup always runs before
   the release: `remove_held` + `sync_directory`, then `lock.reset()`.
   1. `abandon` cannot throw past its own try. Its `std::exception` catch covers `system_error` and
      `bad_alloc`, and the hook is a no-op outside the twin.
   2. If the cleanup fails partway, the lock is released over a partly emptied inode. That is safe,
      because this start never touches it again, and the next holder's step 5 empties it.
   3. A non-`std::exception` unwinds `lock` before `io`, with no further writes.
   4. Step 4's refusal sets `held = false` only after its own removal and sync, so `abandon` does
      not remove twice.
3. The V5 class: only the holder, and only on the inode the name still holds. A start that never
   held the lock reaches only `mkdirat` (EEXIST when present), `PosixIO`'s read-only open (no
   creation, `posix.h:94-115`), and a `flock` (directory mode takes no `owner.lock`,
   `io.h:152-154`). Its `abandon` changes nothing.
   1. `remove_held` empties through the held descriptor, then unlinks only if the name is still
      that inode.
   2. The check and the unlink cannot race: only a holder renames or removes the name, and at any
      moment at most one start holds the inode the name points to.
   3. Tests cover this. The refusal rows (link, file, 0777 leftover) check for byte-identical S,
      `removed_unlocked` is killed if its job fails, `recheck` checks that the refusing holder
      leaves no `S/.founding`, and my probes 1-3 above.
4. F3, the bound. `attempt` grows only on ENOENT at the open or on a failed inode recheck. The
   lock wait is the inner loop and has no bound, so a slow holder never spends a try (probe 1.4's
   rerun). Each failed try means another start held and then removed or renamed an inode, so a
   start fails at most once for each other start. A legitimate start refuses only beside 50 or
   more concurrent starts in one S (note N1). On the timeouts:
   1. Founding runs before `run_daemon`, so the daemonize handshake does not include it.
   2. The authority unit is `Type=simple`, so no `TimeoutStartSec` covers it.
   3. C7's unit change adds `RestartPreventExitStatus=78` (design table, line 354), so the
      pathological 78 does not loop.
   5 s is adequate.
5. Ruling 12 (a regular main file that appears after the lookup runs). The row only answers
   `run`. `main.cc:363-367` parses again, and runs what `founded_main` (`config.cc:199-209`)
   returns: an own S, `S/founded` a directory and not a link, the main file regular and not a
   link. That is the step-1 lookup's own check, so the new row widens nothing. Another account
   cannot plant in an own S: the door refuses a group- or other-writable S, ACL entries included.
   A half-published founding is never visible, because founding publishes only by the one
   `renameat` of a whole staged directory, and the running start syncs S first (step 1 and step 4
   both call `sync_directory`). Ruling 12 is safe.
6. D152 and the hooks. `check_planted` keeps both assertions (78 naming S with "other-writable",
   and S entry for entry as before) and adds a SIGKILL at founding-staging. A start that writes in
   the planted S can no longer pass by refusing later, so the check is stronger. `founding-opened`
   and `founding-failed` reach `stop_at` only through the hook. `stop_at` reads the environment
   only under `DETENT_AUTHORITY_STOP_HOOK` (`main.cc:213-247`), which only the twin target defines
   (`tests/detent_authority/CMakeLists.txt:132`). The twin is not packaged; rpm.yml builds it for
   the container only. An operator cannot reach either phase.
7. The mutant patches. Each drops exactly one decision, at the lines the head has: flock, recheck,
   leftover emptying, release before removal, removal without the lock, the bound, and the
   regenerated door_unchecked. Whether each is killed for its own reason is the pending jobs'.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no | defect | this branch | Fixed. On failure, `abandon` removes `S/.founding` and syncs S under the lock, then releases it. The fix covers both catches, signals (shown by run), a failing cleanup and `config_error`. | probes 261222-175616-7bf879 (old code: 4 FAIL) and 261222-183448-782ff2 (head: cleanup cases pass); `founding.cc:387-399,457-463` | released_first 261222-182621-0a71e6 (running) | S/.founding is changed only under its lock | |
| F2 | no | gap | this branch | Fixed: refusal rows for a link, a file and a 0777 leftover. | `test_founding.py` check_refusals; suite 261222-182602-6a3cbb | | refusals name their entry | |
| F3 | no | defect | this branch | Fixed: 50 tries 100 ms apart, then 78 naming `S/.founding`. A slow holder spends no try. | `founding.cc:402-405`; rerun 261222-184810-d47c8a; check_retargeted | unbounded 261222-182643-242e2b (queued) | no path re-resolution | |
| F4 | no | gap | this branch | Fixed: state-door.md's start column now names founding. | `docs/mechanisms/state-door.md:34,41` | | one place per rule | |
| F5 | no | gap | this branch | Row added (`test_founding_container.sh:58-65`), but it has never run (F12). | RPM run 51208364955 | Closes with F12 | refusals name their entry | |
| F6 | no | nit | this branch | Fixed: `config_error` goes through `abandon`. | `founding.cc:457-459`; check_recheck | | | |
| F7 | no | nit | this branch | Fixed: both sides compared after `absolute(...).lexically_normal()`. Ruling 14 gives it no test, which I accept: a skipped sync is not observable. | `founding.cc:348-355` | | | |
| F8 | no | nit | this branch | Fixed: a main file that is a link refuses naming itself. | `founding.cc:179-185`; refusal row | | refusals name their entry | |
| F9 | no | nit | this branch | Fixed: exit 1 and its text are asserted, and a fresh founding is checked to log no warning. | `test_founding.py` status and expiry | | values, not counts | |
| F10 | no | gap | this branch | Fixed: mutants for the flock, the recheck and the leftover emptying. The sync of S has none (ruling 14). | `unlocked`, `unrechecked`, `leftover_kept` jobs (queued) | | | |
| F11 | no | gap | this branch | Fixed: a macOS acl-deny start founds whole. | check_acl_deny; suite | | | |
| F12 | yes | defect | this branch | rpm.yml's founding job has never passed. At cb020e1c, "Build detent-authority-stop-hooked" fails to link: `/usr/bin/ld: attempted static link of dynamic object /usr/lib/x86_64-linux-gnu/libz.so`. FindZLIB hands `-static` the shared library's absolute path. So the container half of A1 has not run: system founding as the account, the bob-planted S (R2 against another account), and F5's row. A4 is red. Round 2 left the workflow unchanged, so this dates from round 1 (Detent:423ea0aa); d691c669's RPM run was cancelled. | RPM run 51208364955, job 58179213207 (`.scratch/detent/review-authority-founding-correctness/ci/founding-cb020e1c.log:330-337`) | Link zlib statically for the twin, for example `-DZLIB_USE_STATIC_LIBS=ON` (CMake 3.24 or later) or `-DZLIB_LIBRARY=.../libz.a` in that step. The founding job must then pass with every check, F5's row included. | CI evidence names its job | |
| F13 | no | gap | main | A second authority on another port in the same S exits 1 with "lock journal owner: Resource temporarily unavailable". The exclusion is right, but the message names neither `S/authority` nor the running authority. This is release 1's store open, outside the file set. Hunt candidate. | probe 261222-183448-782ff2 slow-holder | Name the store and that another authority holds it. | refusals name their entry | |

Non-blocking notes:

- N1: step 3's bound counts one try for each other start that held, so 50 or more starts racing in
  one S could refuse a legitimate start with 78. This is unrealistic, and the doc states the bound.
- N2: the authority unit still passes `--config /etc/detent/detent-authority.json`, so `--system`
  founding is unreachable under systemd until C7 drops it (design line 354). This is C7's job, not
  this quest's.

## Not run

Still queued or running when I wrote this. Read each log whole once it ends:

- Fails-without jobs: released_first 261222-182621-0a71e6 (running), unlocked
  261222-182626-c52327, unrechecked 261222-182630-d5d43d, leftover_kept 261222-182635-fb0da5,
  removed_unlocked 261222-182639-0d22fe, unbounded 261222-182643-242e2b, door_unchecked
  261222-182648-2d1cc0, the regenerated mutants 261222-182652-43e3fa, 261222-182657-0163f9,
  261222-182703-07e6c7, 261222-182708-eef074, 261222-182714-14050f and 261222-182721-6c3db5, and
  root_line 261222-182727-1e45f0.
- Census 261222-182733-9bd6c1 and goldens 261222-182739-6a325c (A3).
- CI's CI workflow at cb020e1c (running). No run at e193a40e.
- The container founding job's checks, blocked by F12. On a fix, read its log for every
  PASS and FAIL line: F5's row, the account's founding, and the planted S.
- Linux behavior beyond CI's ctest matrix, and power loss (the design's model, not rerun).

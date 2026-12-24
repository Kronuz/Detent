# authority-founding review: correctness

Commit: b5daf1d0066114bcb4e25965127231cdcd16aa85
Verdict: CHANGES
Date: 2026-12-22

Confirmation of Detent:aaa09aee, the one code commit since Detent:d172754d (Detent:b5daf1d0 adds
only the journal). It narrows the agent-producer case's snapshot to `S/agent` and `S/producer` after
CI run 51215623647 failed on linux-x86_64-gcc: `snapshot(case.state)` walked
`S/authority.history` beside the running authority and a `.tmp-seal-0000000000000002` vanished
under `lstat` (`test_founding.py:507` then `:57`, FileNotFoundError). The fix is right and keeps
the check's strength (F14). One sibling site of the same race remains, on macOS (F15, blocking).
F1-F13 keep their IDs below.

## The snapshot fix

1. D152: the check is unchanged in strength for what it names. `snapshot(S/agent)` and
   `snapshot(S/producer)` each hold the root entry (`.`, its type and mode) and every entry
   beneath, so both trees are compared entry for entry: type, mode, bytes or link target. A
   removed tree (`{}`), a tree replaced by a link (the root's `lstat`) and a changed `kept` all
   still fail. The old prefix filter also caught a new sibling such as `S/agent.new`; the new one
   does not, which is outside "S/agent and S/producer untouched" (note N4).
2. Every `snapshot(` call site (`test_founding.py`), by whether an authority runs during it:
   1. `:253`, `:258`: `S/founded` beside a running authority. Founding publishes `S/founded` once
      by `renameat`, and the running authority writes only `S/authority` and
      `S/authority.history`, so nothing changes beneath it. Safe.
   2. `:419`: before the start. Safe.
   3. `:422`: `snapshot(case.config)` after `case.start()` succeeds, the authority still running.
      On Linux C is `~/.config/detent`, apart from S. On macOS S is `C/state` (`:82-84`), so the
      walk `lstat`s and reads every entry of `C/state/authority.history` before the
      `startswith("state")` filter drops them: the same race as the CI failure (F15).
   4. `:442`, `:448` (`refused`) and `:550`, `:555` (`check_planted`): every start there refuses
      with 78, so no authority runs. Safe.
   5. `:505`, `:508`: the fixed site.
   The fresh case's `case.home.rglob("*")` (`:242`, macOS) walks S too, but takes names only, no
   `lstat`, and drops S's names. Safe.
3. Jobs at b5daf1d0: suite 261222-204907-459628 exit 0, 262 of 262 (one skip,
   test_local_trusted_paths), and plain run 261222-204911-493501 exit 0, test_founding passed in
   37.0 s. I read both logs.
4. CI run 51231662476 at b5daf1d0: every Linux job succeeded (linux-x86_64-gcc, -clang,
   arm64-gcc, asan-ubsan, tsan), and macos-x86_64 too. The run's conclusion is failure only
   because macos-arm64 was cancelled after 29 minutes with no step run (note N5).

## F12's fix

1. The diff is confined to the build step. `git diff e193a40e d172754d` is 3 added lines in
   "Build detent-authority-stop-hooked" (`rpm.yml:176-179`): a comment and four cache variables.
   The test step, the container script and every other job are untouched.
2. It links from archives. The founding job's configure finds `libz.a` and `libcrypto.a`
   (`ci/founding-d172754d.log:138,232`), fetches and builds lz4 v1.10.0 and zstd v1.5.7 as
   `liblz4.a` and `libzstd.a`, and links the twin (`:455`). The only linker output is glibc's
   usual static-NSS warnings (note N3). Without the pins, 4c232642's run failed on `liblz4.so`
   (RPM run 51213386364), which is why the second commit is needed.
3. Every required container check runs, each a PASS line that checks a value. There are 23
   `check` calls in `test_founding_container.sh` and 23 PASS lines, with no FAIL and no `setup:`.
   1. F5's row (`:511-513`): exit code equals 78, stderr holds the exact "state directory
      /var/lib/detent: " prefix, and `/var/lib`'s tree (owner, group, mode, type, sha256) is
      unchanged, with no `/run/detent`.
   2. System founding as the account (`:515-528`): ready by `--status`, the founded line matched
      by pattern with a 32-hex cluster, `S/founded` and `tls` `detent detent 700` by `stat`, every
      file `detent detent 600` as one exact list, no `S/.founding`, a 200 from curl verifying the
      founded leaf, and a second start that does not found and leaves `S/founded`'s tree unchanged.
   3. C (`/etc/detent`) byte for byte (`:520-521`): tree with sha256 equal to before, and
      `root 755` by `stat`.
   4. The planted S from another account (`:530-533`): alice's twin held at `founding-read`, bob
      makes `/srv/states/detent` 0777, and the start exits 78 with stderr equal (`grep -qxF`) to
      "... is not the caller's own: owned by uid $bob, not $alice", and S's tree unchanged.
4. The static build does not change what is tested.
   1. Rows 1-3 and the last row run the installed RPM's `detent-authority`, not the twin, so they
      test the shipped binary and the twin's link flags do not reach them.
   2. The twin is `main.cc` with the hook, linked against `detent_authority_service` and the same
      libraries as before (`tests/detent_authority/CMakeLists.txt:131-133`), and the job builds
      `libdetent_authority_founding.a` into it. Only the link mode changed.
   3. The pinned lz4 and zstd are the versions `packaging/rpm/pins.json` gives the RPM build
      (v1.10.0, v1.5.7; `build.sh:76-83`). Its OpenSSL is Ubuntu's 3.0.13, not the RPM's 3.5.10,
      but the twin's row refuses at the door before any TLS is minted or served, so the OpenSSL
      version touches none of its checks.

## Evidence I relied on

1. RPM run 51215622854 at d172754d: success, every job. I read the founding job's log whole
   (`.scratch/detent/review-authority-founding-correctness/ci/founding-d172754d.log`).
2. The round's finished fails-without jobs, at cb020e1c's code (the same as the head's). Each exits
   1 with "MUTANT KILLED", and each FAIL line is its own mutant's reason, so none failed wrongly:
   released_first 261222-182621-0a71e6 (failed cleanup), unlocked 261222-182626-c52327 (two
   starts both 78), unrechecked 261222-182630-d5d43d (two starts, 0 and 64), leftover_kept
   261222-182635-fb0da5 (restart after a kill at founding-tls), removed_unlocked
   261222-182639-0d22fe (the three refusal rows), unbounded 261222-182643-242e2b (retargeted),
   door_unchecked 261222-182648-2d1cc0 (planted S, SIGKILL at founding-staging), and the
   regenerated founded_nonempty 261222-182652-43e3fa, in_place 261222-182657-0163f9 and
   link_followed 261222-182703-07e6c7.
3. Suite 261222-182602-6a3cbb: exit 0, 262 of 262, test_founding in 45.7 s, at cb020e1c. Plain run
   261222-182616-4fa528: exit 0.
4. Docs at cb020e1c: success. CI at d172754d (run 51215623647): still running.

## Founding, checked earlier at e193a40e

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
| F1 | no | defect | this branch | Fixed. On failure, `abandon` removes `S/.founding` and syncs S under the lock, then releases it. The fix covers both catches, signals (shown by run), a failing cleanup and `config_error`. | probes 261222-175616-7bf879 (old code: 4 FAIL) and 261222-183448-782ff2 (head: cleanup cases pass); `founding.cc:387-399,457-463` | released_first 261222-182621-0a71e6 (killed: 5 FAILs in failed cleanup) | S/.founding is changed only under its lock | |
| F2 | no | gap | this branch | Fixed: refusal rows for a link, a file and a 0777 leftover. | `test_founding.py` check_refusals; suite 261222-182602-6a3cbb | | refusals name their entry | |
| F3 | no | defect | this branch | Fixed: 50 tries 100 ms apart, then 78 naming `S/.founding`. A slow holder spends no try. | `founding.cc:402-405`; rerun 261222-184810-d47c8a; check_retargeted | unbounded 261222-182643-242e2b (killed: retargeted row) | no path re-resolution | |
| F4 | no | gap | this branch | Fixed: state-door.md's start column now names founding. | `docs/mechanisms/state-door.md:34,41` | | one place per rule | |
| F5 | no | gap | this branch | Fixed and run. The row passes in the container: the account's `--system` with `/var/lib/detent` absent exits 78, its stderr names `/var/lib/detent`, and `/var/lib` is unchanged by tree and digest, with no `/run/detent`. | RPM run 51215622854, founding job, `ci/founding-d172754d.log:511-513`; `test_founding_container.sh:58-65` | Closed with F12 | refusals name their entry | RPM founding job |
| F6 | no | nit | this branch | Fixed: `config_error` goes through `abandon`. | `founding.cc:457-459`; check_recheck | | | |
| F7 | no | nit | this branch | Fixed: both sides compared after `absolute(...).lexically_normal()`. Ruling 14 gives it no test, which I accept: a skipped sync is not observable. | `founding.cc:348-355` | | | |
| F8 | no | nit | this branch | Fixed: a main file that is a link refuses naming itself. | `founding.cc:179-185`; refusal row | | refusals name their entry | |
| F9 | no | nit | this branch | Fixed: exit 1 and its text are asserted, and a fresh founding is checked to log no warning. | `test_founding.py` status and expiry | | values, not counts | |
| F10 | no | gap | this branch | Fixed: mutants for the flock, the recheck and the leftover emptying. The sync of S has none (ruling 14). | `unlocked` 261222-182626-c52327, `unrechecked` 261222-182630-d5d43d, `leftover_kept` 261222-182635-fb0da5: each killed by its own row | | | |
| F11 | no | gap | this branch | Fixed: a macOS acl-deny start founds whole. | check_acl_deny; suite | | | |
| F12 | no | defect | this branch | Fixed. The twin's build step adds `ZLIB_USE_STATIC_LIBS`, `OPENSSL_USE_STATIC_LIBS` and pinned lz4 and zstd, so `-static` gets only archives (`libz.a`, `libcrypto.a`, `liblz4.a`, `libzstd.a`). The founding job now links and runs all 23 checks, with 23 PASS lines, no FAIL and no `setup:` line. Each check compares a value: an exit code, an exact stderr line or pattern, owners and modes by `stat`, and trees by entry, owner, mode and sha256. The run covers F5's row, system founding as the account, `/etc/detent` byte for byte, and bob's planted S refusing alice's held start with the exact uid line. | RPM run 51215622854 at d172754d (`ci/founding-d172754d.log:138,232,455,511-536`); failed before the fix: 51208364955 at cb020e1c (libz.so), 51213386364 at 4c232642 (liblz4.so) | `.github/workflows/rpm.yml:176-179` | CI evidence names its job | RPM founding job; fails without: 51208364955 |
| F13 | no | gap | main | A second authority on another port in the same S exits 1 with "lock journal owner: Resource temporarily unavailable". The exclusion is right, but the message names neither `S/authority` nor the running authority. This is release 1's store open, outside the file set. Hunt candidate. | probe 261222-183448-782ff2 slow-holder | Name the store and that another authority holds it. | refusals name their entry | |
| F14 | no | defect | this branch | Fixed. The agent-producer case snapshots `S/agent` and `S/producer` themselves, not all of S, so it no longer walks the running authority's `S/authority.history`. The comparison is entry for entry over both trees, as before. | CI 51215623647 linux-x86_64-gcc (FileNotFoundError on `authority.history/.tmp-seal-0000000000000002`, `test_founding.py:507`); `test_founding.py:504-509` at aaa09aee; CI 51231662476 Linux green; suite 261222-204907-459628 | `test_founding.py:504-509` | no walk of S beside a running authority | linux-x86_64-gcc, flaky (no deterministic fails-without) |
| F15 | yes | defect | this branch | The same race on macOS. `check_configuration_untouched` takes `snapshot(case.config)` after a successful start, the authority still running, and on macOS S is `C/state`, so it `lstat`s and reads `C/state/authority.history` while the daemon creates and removes `.tmp-seal-*` there. It can fail exactly as F14 did. | `test_founding.py:82-84,420-422` | Snapshot only C's own names: `{n: snapshot(case.config / n) for n in names}` with C's listing minus `state`, or the same per-name dict as F14. | no walk of S beside a running authority | macos-x86_64, macos-arm64 |

Non-blocking notes:

- N1: step 3's bound counts one try for each other start that held, so 50 or more starts racing in
  one S could refuse a legitimate start with 78. This is unrealistic, and the doc states the bound.
- N2: the authority unit still passes `--config /etc/detent/detent-authority.json`, so `--system`
  founding is unreachable under systemd until C7 drops it (design line 354). This is C7's job, not
  this quest's.
- N3: the static twin calls `getpwnam_r` and `getaddrinfo`, and the linker warns they need the
  link-time glibc's NSS at run time (`ci/founding-d172754d.log:456-463`). The twin's one row
  passes on rocky-8, and a row that sends the twin through account or name lookups should expect
  that hazard.
- N4: the agent-producer check no longer sees a new sibling of `S/agent` or `S/producer` (say
  `S/agent.new`). Other cases (`founded_whole`, the refusal rows) do not cover that either; add a
  listing of S's names minus `authority`, `authority.history` and `founded` if it matters.
- N5: CI run 51231662476's macos-arm64 job was cancelled with no step run, so the run is not green
  as a whole; A4 needs that job rerun at the head.

## Not run

From the confirmation at d172754d, queued then at 5d1c40a7; not rechecked here. Land waits on them:

- Mutants 261222-182708-eef074, 261222-182714-14050f and 261222-182721-6c3db5, root_line
  261222-182727-1e45f0, and 261222-193133-c3b79d.
- Census 261222-182733-9bd6c1 and goldens 261222-182739-6a325c (A3).
- Suite at the head 261222-193120-ef7786 (A2).
- CI's CI workflow at d172754d, run 51215623647 (A4).
- Linux behavior beyond CI's ctest matrix, and power loss (the design's model, not rerun).

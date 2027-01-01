# hunt-reclaim-checks-descriptor review: correctness

Commit: completion:c4e84dd6041ba723e6727c1db9046ab15c130453
Verdict: APPROVE
Date: 2027-01-01

Reviewed the range origin/main (completion:40da064)..c4e84dd: completion:3649fe9 (the fix) and
completion:c4e84dd (the Opening enum back to a trailing `bool candidate`; only posix.h changes,
the test is unchanged). The lead moved the review from 3649fe9 to the head c4e84dd.

## Evidence I relied on

- 270101-024037-1e9fe8 (reclaim_descriptor_test at c4e84dd, exit 0): every A1 swap is refused in
  every form. The valid and renamed-over valid candidates reclaim with their content.
- 270101-024049-f55fa6 (m1 completion:c84884f, `!moved && candidate` -> `!moved && false`):
  `FAIL at line 144: mode 0400 after the open (open_reclaim_candidate): expected "refused", got
  "reclaimed 0400 proof"`. It fails by value on the reclaimed file.
- 270101-024059-dd7c52 (m2 completion:59c74b1, no name recheck on a failed open): `renamed over by
  a mode 0400 file ... got "threw: open existing journal file: Permission denied"`.
- 270101-024104-00a306 (suite at c4e84dd, exit 0): the existing reclaim and open tests pass
  unchanged (A2). It supersedes 270101-023420-8f85cf, which failed only at 3649fe9 on
  `completion_mutants_anchors`, an anchor that c4e84dd restores.
- The mutants match the journal's descriptions (`git diff c4e84dd c84884f`, `git diff c4e84dd
  59c74b1`: one line each).

## What I checked myself

Probe: `.scratch/detent/review-hunt-reclaim-checks-descriptor-correctness/` (`probe.cc`, `run.sh`).
It runs every reclaim form (rw, ro, rw_into, ro_into) through the `replace_opened` seam. After each
case it checks that the lowest free descriptor is unchanged. After each refused or failed `_into`,
it checks that the destination is still closed (`native_handle() < 0`) and still takes a later
valid reclaim.

- Job 270101-024522-fdc655 at c4e84dd: `review_probe: ok 0`.
  - P1 chmods the opened name to each of the 512 permission modes at the first open. P2 renames a
    file of each of the 512 modes over the name. In both, the result equals the name rule of
    `reclaimable` at 40da064, frozen, applied to the name the swap left. Each gives "128 accepted,
    1920 refused" (32 modes x 4 forms accepted), with no throw on any refusal.
  - P3: a hard-linked file (nlink 2) renamed over the name is refused.
  - P4: a seam that throws after the open propagates, leaks nothing, and leaves the destination
    closed.
  - P5 tests the moved-name bound. With K = 16 rename-overs it reclaims the 16th swap. With K = 17
    it throws `open existing journal file: the name kept moving`. With 16 swaps whose last is a
    0400 file it refuses. Nothing leaks in any of them.
  - P6: `open_existing` and `open_existing_read_only` still open 0400 and 0644 files and still
    throw on 0622 and on a hard link (D152).
- Job 270101-024527-2b88b6, the same probe at m1 completion:c84884f: `review_probe: FAILED 2566`.
  The first failure is `FAIL P1 chmod 0000 rw: got "reclaimed proof", oracle refuses`, so the
  oracle probe bites.

Risks, answered:

1. No reclaim accepts what the name rule refuses. The descriptor check runs
   `detail::reclaimable_file` at posix.h:507 for every candidate open that is not moved, the
   reopens included. Its expression is the name rule's (posix_support.h `ownable_file` plus 0600
   plus `st_dev`), and P1, P2 and P3 show it by value over the whole mode domain. A different uid
   and a different device cannot be built without root. Both are read from the descriptor's fstat
   by the same predicate. The device check was already on the descriptor at 40da064
   (posix.h:492 there), as the journal's R5 says.
2. Refused descriptors are closed on every path: `if (refused) return -1` after `::close` at
   posix.h:516, `catch (...) { ::close(fd); throw; }` at :513 and at :348 in `reclaim()`. The
   `_into` forms return before `install` (:334). P1 to P5 show no leak and an untouched, reusable
   destination.
3. The moved-name reopen composes with reclaim. Every reopen gets the descriptor check (P2, P5).
   A name that is unlinked or no longer passes at a reopen is refused through the recheck at :488.
   The 17th move still throws ENOENT, as it did for a candidate at 40da064 (journal R4).
   Throw-to-false changes: a hard link, a 0022 mode or a vanished name in the window now refuses
   where it threw. That is the quest's "refuses exactly as reclaimable would", and the CHANGELOG
   names it. Nothing changed from false to throw: a failed open throws its errno only when the
   name still passes.
4. Nothing loosens. `validate_file` keeps the same expression through `ownable_file`.
   `open_file`'s failed-open throw is `system_failure`'s `std::system_error(errno,
   generic_category)`, with errno saved before the recheck. At c4e84dd, every call site except
   the two reclaim opens is textually as at 40da064. The suite and P6 pass. Detent's callers
   (src/detent_authority/history.cc:101, :120, :215, :227) already treat null as absent or unsafe.
5. A1 is driven by a seam, not by timing: `replace_opened` runs at the first openat, before the
   descriptor's fstat. m1 fails by value ("reclaimed 0400 proof").

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| N1 | no | nit | this branch | reclaim_descriptor_test does not assert that a refused `_into` destination stays closed and reusable. The code has it (posix.h:334) and the probe shows it. | probe P1/P2, job 270101-024522-fdc655 | optional: check `native_handle() < 0` after a refused `_into` in `Case::run` | refused reclaim leaves destination untouched | "" |
| N2 | no | nit | this branch | When the recheck after a failed candidate open hits an fstatat error other than ENOENT, it throws "inspect reclamation candidate" instead of the open's errno. Both are throws; only the message differs. | posix.h:488 with :324-329 | none needed | failed-open error reporting | "" |
| N3 | no | nit | main | A swap to a FIFO or device node is opened (O_NONBLOCK, no O_NOCTTY) before the descriptor check refuses it. It needs write access to the 0700 directory, and it is the same for every existing-name open at 40da064. This is a hunt candidate at most. | posix.h:481 | none in this quest | open-then-check side effects | "" |

## Not run

- Another uid and another device, which need root or a mount. Both are checked on the descriptor
  by the same predicate, by reading posix_support.h `reclaimable_file`.
- An allocation failure of `reclaim()`'s control under a managed context. Its `catch (...)` close
  at posix.h:348 is checked by reading only.
- CI (A4) was still running at c4e84dd when this was written. It is the land gate's.
- Platforms other than this macOS host. Linux and sanitizers are CI's.

# hunt-open-replaced-name review: correctness

Commit: completion:7505bac9ef789fb7f393472496c6c9eae211e729
Verdict: CHANGES
Date: 2026-12-31

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261231-225103-69f923 (open_replaced at head, macOS Debug): `race: 49324 opens (3105 reopens)
  beside 5001 renames: 0 refused, 0 wrong`, bound and refusals pass.
- 261231-225118-5f5d26 (suite at head): 30 of 30 pass.
- Fails-without, each dying on the changed path, not an unrelated assertion:
  261231-225107-6e71ed (A1, reopen dropped: line 134, "open 11 was refused: journal file requires
  exclusive ownership..."), 261231-225110-0423f8 (A2, unbounded: line 163, "opens: 1001"),
  261231-225114-0d599c (A3, nlink > 1 accepted: line 186, "st_nlink == 2 (read-write) ... got:
  opened").
- CI run 53090760962 at 7505bac: linux-tsan **failed** in `completion_open_replaced` (F1); the run
  was then cancelled (asan-ubsan, gcc, clang, arm64, both macOS never finished); freebsd-x86_64
  passed. Log kept at `.scratch/detent/review-hunt-open-replaced-name-correctness/ci-tsan.log`.

## What I checked myself

- Code, `include/completion/posix.h:467-502` and `posix_support.h:101-108`: one `fstat` per
  attempt; `moved = !create && st_nlink == 0` skips only the dropped descriptor's checks; every
  attempt that returns faces `validate_file` and the device check from scratch; `O_NOFOLLOW` is in
  `flags`, computed once; the descriptor is closed on the seam/check throw (`catch (...)`), on the
  moved path before the bound test, and never returned unvalidated. `validate_file` has one caller
  (posix.h:491): owner.lock (posix.h:443), the reclaim opens (posix.h:335, via `reclaimable`) and
  `file()` (posix.h:505) all reach it through `open_file`; directory opens (posix.h:104, 211, 237)
  and `replace` (posix.h:222) never did. Read-only and read-write differ only in `O_RDONLY|O_RDWR`.
- Probe 261231-231104-b65bd2 (`probe.sh`, `probe.cc`), read-only and read-write each: a name moved
  once after the first `openat` to a singly linked 0600 file opens it (2 opens); to a hard-linked
  file, a 0622 file, or a FIFO, the reopen refuses as a breach; to a symlink, ELOOP (O_NOFOLLOW
  kept); to a directory, EISDIR (rw) or breach (ro); unlinked, the reopen's `openat` throws
  `system_error(ENOENT)` "open existing journal file". No descriptor leaks in any case, nor across
  200 bound-exhausted opens (each exactly 17 opens, each `system_error(ENOENT)`). 45 of 45 ok.
- Contract: `std::system_error` derives from `std::runtime_error`, so a caller catching
  `runtime_error` still catches the new throw; no Xapiand source matches the breach message text.
  open-existing.md and CHANGELOG.md say what the code does (table, bound 16 / 17 opens, exception,
  create never reopens).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | The bound of 16 reopens is exhausted by the quest's own A1 race on linux-tsan: `race: 90366 opens (1667 reopens) beside 5001 renames: 16 refused`, "open 83171 was refused: open existing journal file: the name kept moving". 16 refusals consume 272 of the 1667 moved opens, so moved opens come in long correlated runs, not independent 1.8% events; the bound's premise (17 consecutive overtakes are improbable, open-existing.md) does not hold under a sanitized or loaded reader. A5 is red at the head. Root cause of the correlation is not settled: real renames inside each window (a slowed reader) versus a reopen seeing the same stale inode. | CI run 53090760962, job linux-tsan (164401512098), log lines 479-481 | Have the race test print the longest moved run and whether its inodes are distinct (st_ino per attempt), then fix the cause: if real renames, a larger bound and/or a yield between reopens, with A2 retuned to the new bound; if a stale inode, the lookup itself. Proven by `completion_open_replaced` green on linux-tsan and the rest of CI at the fixed head. | moved-name reopen bound | "" |
| N1 | no | nit | main | `reclaimable` (posix.h:322-331) checks `(mode & 0600) == 0600` by `fstatat` before `open_file`; neither the first open nor a reopen re-checks it on the descriptor. The window already existed between `fstatat` and `openat`; the reopen does not widen it in kind. | posix.h:329, 335 | Hunt candidate: move the 0600 check onto the descriptor's `fstat`. | reclaim checks on the descriptor | "" |
| N2 | no | nit | this branch | A moved name costs up to 17 `openat`s of whatever the name holds (a device node's open side effects repeat); bounded, and the directory is trusted. | posix.h:471-473 | None needed. | moved-name reopen bound | "" |
| N3 | no | nit | this branch | `campaign status` reports A4 as "system_error(ENOENT) is not in 7505bac"; open-existing.md spells `std::system_error(ENOENT, std::generic_category())` and CHANGELOG.md `std::system_error(ENOENT)`. The artifact is right; the journal's A4 line or the tool's text match needs adjusting. | `campaign status hunt-open-replaced-name` | Lead: align the A4 journal line. | criterion wording | "" |

## Not run

- A Linux run of `probe.sh` (macOS only); CI's other jobs at 7505bac (cancelled before finishing).
- The root cause of F1's correlated runs (no Linux host here): the fix round's instrumented race
  test is the required probe.
- Another-uid refusal as root (the suite used `/etc/passwd` as non-root).

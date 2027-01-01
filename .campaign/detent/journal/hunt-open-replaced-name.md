# hunt-open-replaced-name: journal

State: ready for review (F1 fixed at completion:40da064: jobs 270101-000315-fa9f22 270101-000319-729ad3 270101-000328-dac454 270101-000336-7d871b 270101-000339-346e7d passed; CI run 53098029643 queued)
Quest: .campaign/detent/quests/hunt-open-replaced-name.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2026-12-31: completion:76c4a77 the reopen loop in `PosixIO::open_file` (bound `detail::moved_name_reopens` = 16, then `system_error(ENOENT)`), `validate_file(const struct stat&)`, seam `replace_opened`; test/open_replaced_test.cc (race, bound, refusals). completion:7505bac docs/mechanisms/open-existing.md + CHANGELOG. Iteration job 261231-224305-7eab28 at 76c4a77 passed: `race: 49728 opens (3020 reopens) beside 5001 renames: 0 refused, 0 wrong`, bound and refusals ok.
- Mutants (local branches `mutant/hunt-open-replaced-name/a1..a3`): a1 completion:7911977 drops the reopen (`moved = false`), a2 completion:e431d27 drops the bound (`if (false)`), a3 completion:f7cd544 accepts `st_nlink > 1` (`!= 1` -> `== 0`).

## Next

1. Lead: read CI run 53098029643 at completion:40da064 to a terminal state (runners were saturated at hand-off; freebsd passed, the rest queued). If green: `campaign accept hunt-open-replaced-name correctness --confirm F1=270101-000339-346e7d` (the suite job; F1's without-fix failure is CI run 53090760962 at completion:7505bac, linux-tsan). If linux-tsan fails: read its `race:` line (the most reopens in one open) before changing the pause.
2. N3: the A4 row now names only paths (the tool read a backticked exception as a path); the artifact text was already right. N1, N2: Follow-ups.

## Blocked on

Nothing

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 270101-000315-fa9f22, 270101-000339-346e7d; fails without: 261231-225107-6e71ed, 261231-231127-1384a2, 270101-000319-729ad3 |
| A2 | 270101-000315-fa9f22; fails without: 261231-225110-0423f8, 261231-231132-dbb7ce, 270101-000328-dac454 |
| A3 | 270101-000315-fa9f22; fails without: 261231-225114-0d599c, 261231-231136-3899c2, 270101-000336-7d871b |
| A4 | [artifact] `docs/mechanisms/open-existing.md` (rule table, moved name, pause, bound 16, the ENOENT system_error) and `CHANGELOG.md` (2026-12-31, Fixed) |
| A5 | `ci:ci` (CI run 53098029643 at completion:40da064, queued at hand-off; run 53093387267 at completion:25c2ac2, same library code, passed every leg) |

Round 3 values (completion:40da064): head 270101-000315-fa9f22 `unpaused: 96989 opens beside 5001 renames: 4805 met st_nlink == 0 (0 with the name still on that inode) in 4805 runs; longest run 1 opens`, `race: 48961 opens (3078 reopens, at most 1 in one open) beside 5002 renames: 0 refused, 0 wrong`, ok; a1 `3134 refused`, FAIL line 198 (breach message); a2 FAIL line 227 `opens: 1001`; a3 FAIL line 250 `st_nlink == 2 ... got: opened`; suite 270101-000339-346e7d 30/30. Round 2 (completion:07391aa) and round 1 (completion:7505bac) values below.

Values read from the logs:
- 261231-225103-69f923 (head, completion:7505bac): `race: 49324 opens (3105 reopens) beside 5001 renames: 0 refused, 0 wrong`, `open_replaced: ok`.
- 261231-225107-6e71ed (a1, no reopen): `3103 refused`, `FAIL at line 134: ... open 11 was refused: journal file requires exclusive ownership and a singly linked regular inode`.
- 261231-225110-0423f8 (a2, no bound): `FAIL at line 163: read-write: a name that moves at every open is not opened (opens: 1001)`.
- 261231-225114-0d599c (a3, nlink > 1 accepted): `FAIL at line 186: st_nlink == 2 (read-write) is refused as a breach, got: opened`.
- 261231-225118-5f5d26 (suite): 30/30 passed, `completion_open_replaced` 33.2 s under ctest -j4.
- Also examined: iteration job 261231-224305-7eab28 at completion:76c4a77 (passed, 49728 opens, 3020 reopens).

## Result

`PosixIO::open_file` (completion `include/completion/posix.h`) reopens an existing name whose opened inode has `st_nlink == 0`, at most `detail::moved_name_reopens` = 16 times (`posix_support.h`), then throws `std::system_error(ENOENT)`; every other refusal and a create's `st_nlink == 0` stay the ownership `runtime_error`. One `fstat` per open. Test seam `PosixIO::replace_opened`. Under 5001 renames, 49324 opens all succeed with ~3100 reopens (6.3%); without the reopen 3103 of 45046 are refused. Docs: `docs/mechanisms/open-existing.md`, `CHANGELOG.md`. Test: `test/open_replaced_test.cc` (CTest `completion_open_replaced`). Leaves open: Xapiand's `read_stored` reopen can go at its next completion pin bump.

## Rulings I made

- R1 Retry on `st_nlink == 0` whatever the other fields say: the dropped descriptor is never used, and the reopened one faces the full check, so the accepted set is unchanged.
- R2 Bound 16 reopens (17 opens): Xapiand's rate was 6.4% per open; a normal open pays nothing.
- R3 The A2 stand-in is a public test seam `PosixIO::replace_opened(call, context)`, beside `replace_flock`; it runs after each `openat`, before the checks. The quest allows an injected hook.
- R4 Another uid without root: `/etc/passwd` (canonical path) through a `PosixIO` with `allow_shared_directory`; as root, `chown` to 12345. Preconditions checked by `stat`, else the case prints a skip.
- 2026-12-31 round 2: CI run 53090760962 at completion:7505bac failed linux-tsan: `race: 90366 opens (1667 reopens) beside 5001 renames: 16 refused`, `open existing journal file: the name kept moving`. 17 back-to-back opens all saw `st_nlink == 0`: on Linux `vfs_rename` does `d_move` only after the filesystem's rename dropped the target's link, so lookups resolve the name to the unlinked inode for the rest of the rename. completion:07391aa pauses before each reopen (`detail::moved_name_pause`: 1 us doubling, 65.5 ms over the bound; clamped shift), docs + CHANGELOG say so, and resets the race's reopen count after setup. Mutants regenerated: a1 completion:05004d1, a2 completion:d053dc1, a3 completion:7ce3e74.
- R7 Pause, not a larger count: the Linux window is time, not rename count; a count alone cannot cover it. The pause is inside the quest's "reopens a bounded number of times" and changes no contract.
- 2026-12-31 F1 round: lead message (review CHANGES, F1 blocking): measure first. Before it arrived, completion:07391aa had already added a pause (hypothesis: Linux `d_move` after the fs rename); its round-2 jobs at 07391aa: head 261231-231122-94a2c4 passed (`race: 39592 opens (3126 reopens) beside 5001 renames: 0 refused`), a1 261231-231127-1384a2, a2 261231-231132-dbb7ce (37.6 s), a3 261231-231136-3899c2 failed as intended, suite 261231-231139-75e031 passed; CI 53092806700 at 07391aa superseded by the push of 25c2ac2. completion:25c2ac2 adds the measurement: `unpaused_window` (raw openat+fstat back to back beside the writer: longest st_nlink == 0 run, its us, distinct inodes, how many the name still resolved to) and the race's most reopens in one open.
- F1 measurement so far: macOS job 261231-231653-bbdca3 at completion:25c2ac2: `unpaused: 87301 opens beside 5001 renames: 4779 met st_nlink == 0 in 4777 runs; longest run 2 opens over 112 us, 2 distinct inodes, 0 with the name still on that inode` (macOS: real renames, independent). CI 53093387267 at 25c2ac2: linux-tsan passed `completion_open_replaced` (with the pause), but ctest prints no output for a passing test, so the probe branch `quest/detent/hunt-open-replaced-name-probe` (completion:3d62e34 = b2b35c6 + the test failing on purpose after three window runs) runs CI 53095145691 to print the Linux numbers; cancel it once tsan/gcc/asan have reported, then delete the branch.
- F1 measured (Linux TSan, probe CI job 164415335287 at completion:3d62e34, the probe branch since deleted and its run cancelled): `unpaused: 1223318 opens beside 5001 renames: 4859 met st_nlink == 0 (2137 with the name still on that inode) in 4234 runs; longest run 115 opens over 248 us, 1 distinct inodes, 114 with the name still on that inode`. macOS (261231-231653-bbdca3): longest run 2 opens, 2 distinct inodes, 0 stale.
- R8 (F1 cause) A stale lookup window, not real renames: on Linux the name keeps resolving to the unlinked inode for up to 248 us (one inode, 114 of 115 opens with fstatat still on it), the kernel's `vfs_rename` doing `d_move` after the filesystem's rename drops the link. Not a lookup bug in posix.h: `openat` answers what the kernel resolves. Fix: the pause of completion:07391aa (1 us doubling, 65.5 ms over the 16-reopen bound), 264x the longest window measured; bound, A1 and A3 checks and the ENOENT contract unchanged, A2 untouched (the bound is the same count). CI 53093387267 at completion:25c2ac2 (with the pause) passed every leg, linux-tsan included. Fails without: CI run 53090760962 at completion:7505bac (no pause) failed linux-tsan with 16 refused.
- F1 class: moved-name reopen bound. Sites: `open_file`'s existing-name path is the only reopen loop; `open_existing`, `open_existing_read_only`, their `_into` forms, `reclaim_into`/`reclaim` and the owner.lock open all reach it (reviewer's list). The race test covers read-write and read-only; the other callers share the same code.
- Round 3 at completion:40da064: mutants a1 completion:87c4796, a2 completion:d6dce3a, a3 completion:c609098.
- R6 The lead's review questions, as I read them: (1) the reopen accepts only an fd that passes the full check (the dropped fd is closed unused); (2) the bound is a counter on the only loop, and every other path returns or throws; (3) `read_only` only picks `O_RDONLY`/`O_RDWR`, the loop is shared (both tested); (4) `validate_file` has one caller, `open_file`; `reclaimable()` stats the name, then `open_file` validates the fd it opens.
- R5 One `fstat` per open instead of two (validate_file took the fd and the device check stat'ed again).

## Follow-ups

- N1 (review): `reclaimable` checks `(mode & 0600) == 0600` by `fstatat` before `open_file`; a hunt could move it onto the descriptor's `fstat`. Pre-existing, outside this quest.
- N2 (review): a moved name costs up to 17 `openat`s of what the name holds; bounded, trusted directory. No change.

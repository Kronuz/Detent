# hunt-open-replaced-name: journal

State: waiting on jobs 261231-231122-94a2c4 261231-231127-1384a2 261231-231132-dbb7ce 261231-231136-3899c2 261231-231139-75e031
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

1. Read round 2 jobs at completion:07391aa: head 261231-231122-94a2c4, a1 261231-231127-1384a2, a2 261231-231132-dbb7ce, a3 261231-231136-3899c2, suite 261231-231139-75e031; CI on the pushed branch (A5).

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
| A1 | 261231-225103-69f923, 261231-225118-5f5d26; fails without: 261231-225107-6e71ed |
| A2 | 261231-225103-69f923; fails without: 261231-225110-0423f8 |
| A3 | 261231-225103-69f923; fails without: 261231-225114-0d599c |
| A4 | [artifact] completion `docs/mechanisms/open-existing.md` (rule table, moved name, bound 16, `system_error(ENOENT)`), `CHANGELOG.md` 2026-12-31 Fixed |
| A5 | CI run 53090760962 at completion:7505bac (pending at hand-off) |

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
- R6 The lead's review questions, as I read them: (1) the reopen accepts only an fd that passes the full check (the dropped fd is closed unused); (2) the bound is a counter on the only loop, and every other path returns or throws; (3) `read_only` only picks `O_RDONLY`/`O_RDWR`, the loop is shared (both tested); (4) `validate_file` has one caller, `open_file`; `reclaimable()` stats the name, then `open_file` validates the fd it opens.
- R5 One `fstat` per open instead of two (validate_file took the fd and the device check stat'ed again).

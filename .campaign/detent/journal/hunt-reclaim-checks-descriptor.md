# hunt-reclaim-checks-descriptor: journal

State: ready for review (completion:c4e84dd: jobs 270101-024037-1e9fe8 270101-024049-f55fa6 270101-024059-dd7c52 270101-024104-00a306 passed; CI run 53114407277 queued)
Quest: .campaign/detent/quests/hunt-reclaim-checks-descriptor.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2027-01-01: completion:3649fe9 (code worktree /Users/kronuz/code/Kronuz/completion-wt/detent/hunt-reclaim-checks-descriptor). `open_file` takes a candidate mode; a candidate: name gate `reclaimable(component)` first (-1), openat failure rechecks the name (-1 if it no longer passes, else the original errno throws), descriptor `detail::reclaimable_file(status, device_)` else close and -1; moved-name reopen unchanged for candidates. `detail::ownable_file` (validate_file's rule) and `detail::reclaimable_file` in posix_support.h. `reclaim()` opens before allocating its control (close on throw). Test test/reclaim_descriptor_test.cc (CTest `completion_reclaim_descriptor`), CHANGELOG 2027-01-01. Iteration job 270101-023113-a89a22 at 3649fe9 passed: every case "refused in every form", valid "reclaimed 0600 proof", renamed-over valid "reclaimed 0600 second", absent refused.
- Mutants (local branches `mutant/hunt-reclaim-checks-descriptor/m1..m2` in the code worktree): m1 completion:f5922dd drops the candidate descriptor check (`!moved && candidate` -> `!moved && false`: candidates face only the ownership rule, as at completion:40da064); m2 completion:5216230 drops the name recheck on a candidate's failed open.
- Round 1 jobs at completion:3649fe9: head 270101-023400-659249 passed; m1 270101-023408-206031 `FAIL at line 144: mode 0400 after the open (open_reclaim_candidate): expected "refused", got "reclaimed 0400 proof"`; m2 270101-023414-21a2a6 `FAIL at line 144: renamed over by a mode 0400 file (open_reclaim_candidate): expected "refused", got "threw: open existing journal file: Permission denied"`; suite 270101-023420-8f85cf FAILED 30/31: `completion_mutants_anchors`: `m1: anchor occurs 0 times in include/completion/posix.h` (the Opening enum changed the anchored `open_file("owner.lock", create)` line; tools/mutants.py is outside the file set).
- completion:c4e84dd: `open_file(name, create, read_only = false, candidate = false)`, the enum gone; every call site but the two reclaim opens is as at 40da064. `python3 tools/mutants.py --check` "all 36 anchors occur exactly once", `test/check_seam.py` ok (text checks, run locally). Mutants regenerated: m1 completion:c84884f, m2 completion:59c74b1.
- Round 2 jobs at completion:c4e84dd: head 270101-024037-1e9fe8 `reclaim_descriptor: ok` (17 cases x 4 forms, lines as in round 1); m1 270101-024049-f55fa6 `FAIL at line 144: mode 0400 after the open (open_reclaim_candidate): expected "refused", got "reclaimed 0400 proof"`; m2 270101-024059-dd7c52 `FAIL at line 144: renamed over by a mode 0400 file (open_reclaim_candidate): expected "refused", got "threw: open existing journal file: Permission denied"`; suite 270101-024104-00a306 `100% tests passed out of 31`.

## Next

1. Lead: read CI run 53114407277 at completion:c4e84dd to a terminal state (queued at hand-off; run 53113731809 at 3649fe9 was cancelled by the push). Launch the correctness review (the quest's three questions; answers as I read them in R8).
2. Follow-ups outside the file set: F-a docs/mechanisms/open-existing.md could state the candidate rule (name gate, descriptor check, -1 on a failed open of a name that no longer passes); F-b open_file has no O_NOCTTY: a swap to a tty between the gate and the open opens it before the descriptor refuses it (every open shares the flags; pre-existing).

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
| A1 | 270101-024037-1e9fe8; fails without: 270101-023408-206031, 270101-023414-21a2a6, 270101-024049-f55fa6, 270101-024059-dd7c52 |
| A2 | 270101-024037-1e9fe8, 270101-024104-00a306 |
| A3 | [artifact] `CHANGELOG.md` (2027-01-01, Fixed: "A reclaimed file is checked on the descriptor it opened") |
| A4 | CI run 53114407277 at completion:c4e84dd (queued at hand-off) |

Also examined: iteration 270101-023113-a89a22 and head 270101-023400-659249 at completion:3649fe9 (passed); suite 270101-023420-8f85cf at 3649fe9 FAILED (`completion_mutants_anchors`, fixed by c4e84dd; round 1 above). The m1/m2 results at 3649fe9 (270101-023408-206031, 270101-023414-21a2a6) failed the same lines as at c4e84dd; c4e84dd changed only the flag's spelling.

## Result

completion `PosixIO`'s reclaim opens (`open_reclaim_candidate`, `_read_only`, both `_into`) keep a descriptor only if its `fstat` passes `detail::reclaimable_file` (posix_support.h: `ownable_file` = regular, this uid, one link, not 0022; plus `(mode & 0600) == 0600` and the directory's device), the same predicate the name gate (`reclaimable`, `fstatat`) uses. A refused descriptor is closed and the reclaim returns false/null; a failed open of a candidate returns false/null when the name no longer passes, else throws its errno. Before (completion:40da064, m1), a candidate chmod'ed or renamed over between the check and the open was reclaimed at 0400/0200/0000/0444/0500 (`reclaimed 0400 proof`), and a hard link, 0022 mode, vanished name or symlink there threw. Test test/reclaim_descriptor_test.cc (CTest `completion_reclaim_descriptor`, 4.5 s): 17 cases x 4 forms through `replace_opened`, each checking the result by value and the lowest free descriptor before and after. CHANGELOG.md 2027-01-01. No signature or format change. Leaves open: F-a, F-b under Next.

## Rulings I made

- R1 The name check stays, as a gate before the open: it keeps the common refusals (absent, symlink, hard link, FIFO, device node) from being opened at all (an open has side effects on a device or FIFO; no allocation for an absent lookup, Detent history `find`). The descriptor check is authoritative; both call one predicate, `detail::reclaimable_file`.
- R2 A failed open of a candidate rechecks the name: -1 (false/null) if it no longer passes (absent, symlink, directory, a mode it cannot open), else the open's errno throws as before. io.h's contract: null means absent or unsafe/nonregular, genuine I/O failures throw. No errno list.
- R3 A descriptor that fails the candidate rule is closed and refused with -1, not the ownership runtime_error: "refuses exactly as reclaimable would". Before, a hard link, a 0022 mode or a vanished name in the window threw.
- R4 The moved-name bound (16 reopens, then system_error(ENOENT)) stays a throw for candidates, as for every existing-name open: the name was present at each open, not absent.
- R5 Another device: not buildable (a rename cannot cross devices; a mount over the name needs root). The descriptor's st_dev was already checked by open_file at completion:40da064 (posix.h line 492, after validate_file); reclaimable_file keeps it. The quest's "not the device" is off by that line; the gap was the 0600 bits only.
- R7 A trailing `bool candidate` on `open_file`, not an enum: the owner-lock step's call text is a tools/mutants.py anchor (outside the file set), and a flag leaves every other call site unchanged. Only the two reclaim opens pass it (with `create` false).
- R8 The lead's review questions, as I read them: (1) no reclaim accepts what the name check refuses: the descriptor faces the same predicate, and the reopened inode after a moved name faces it too (the test's "renamed over by a valid candidate" reclaims the new content; "renamed over by a mode 0400 file" is refused); (2) a refused descriptor is closed on every path: `refused` closes before -1, the catch closes before rethrow, the moved path closes before the reopen, `reclaim()` closes if its control's allocation throws; the test checks the lowest free descriptor around every reclaim; (3) the moved-name reopen runs for candidates unchanged (pause, bound 16, ENOENT throw, R4), the seam runs after each openat.
- R6 0200 and 0000 swaps: the test builds them as a chmod after the open (the descriptor is already open RDWR/RDONLY, its fstat reports the new mode) and as a rename of a 0200 file over the name (the reopen fails EACCES without root; the recheck refuses it).

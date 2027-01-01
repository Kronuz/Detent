# hunt-open-replaced-name: An open of an existing name that races a replace reopens, not refuses

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-open-replaced-name`.

## Outcome

`PosixIO::open_file` of an existing name (`create == false`) that races a rename over that name
opens the name's current inode instead of throwing. Today `openat` returns the old inode, the
rename drops its only name, and `validate_file` (posix_support.h:101-106 at completion:202429c)
sees `st_nlink == 0` and throws the plain `std::runtime_error` "journal file requires exclusive
ownership and a singly linked regular inode", which a caller cannot tell from a real ownership
breach (Xapiand msg-1770, quest blob-get-after-relaunch F10: 1287 of 20000 reads beside 8378
renames refused, every one a regular file of the caller's uid, mode 0600, `st_nlink == 0`).

An existing-name open whose inode has `st_nlink == 0` after `openat` closes it and opens the name
again, a bounded number of times; if the name keeps moving past the bound, it throws
`std::system_error` with `ENOENT`. Every other refusal stays exactly as it is: another owner, a
group- or other-writable mode, `st_nlink > 1`, not a regular file, another device, and
`st_nlink == 0` on a create.

## Acceptance criteria

- A1 A test reads an existing name by `open_file` while another thread replaces it by rename,
  at least 20000 opens beside at least 5000 renames, and every open succeeds on a file whose
  content is one of the versions written (by value, not a count of successes): the suite at the
  head, and a `--fails-without --commit` job at a mutant that drops the reopen, failing on the
  refused open.
- A2 The bound holds: a test (a stand-in or an injected hook, not timing) makes every reopen see
  `st_nlink == 0` and checks the open throws `std::system_error` with `ENOENT` after the bound,
  not `std::runtime_error` and not an endless loop; a `--fails-without --commit` job at a mutant
  with an unbounded loop or the old exception.
- A3 No refusal is loosened (D152): tests show `open_file` still refuses `st_nlink > 1` (a hard
  link), another uid's file where the test can make one, a 0622 mode, and `st_nlink == 0` on a
  create; a `--fails-without --commit` job at a mutant that accepts `st_nlink > 1`.
- A4 [artifact] `docs/mechanisms/open-existing.md` states the rule (which refusals are breaches,
  which is a moved name, the bound, the exception) in present tense, and CHANGELOG.md names it.
- A5 CI is green at the head.

## Contracts

`completion::PosixIO::open_file` / `file()` for `create == false`: a moved name is retried, then
`std::system_error(ENOENT)`; all other refusals unchanged. Xapiand's `read_stored` reopen stays
valid and can be dropped at its next completion pin bump.

## Decisions

Lead, 2026-12-31: Xapiand msg-1770. Reopen over a new exception alone: the caller asked for the
name, and after a replace the name's inode is the right answer; the system_error after the bound
lets a caller tell a moving name from an ownership breach. This widens what succeeds and narrows
no behavior. High risk: the ownership check is a security surface of a storage library; one
correctness review, whose questions are: can the reopen accept anything the old check refused
beyond a moved name; is the bound finite on every path; does a read-only open and a read-write
open behave the same; does anything else call `validate_file` on an fd whose name can move.

## May land early

None.

# hunt-reclaim-checks-descriptor: A reclaimed file is checked on the descriptor it opened

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-reclaim-checks-descriptor`.

## Outcome

`PosixIO::reclaimable` (include/completion/posix.h:323-331 at completion:40da064) checks a
reclamation candidate by `fstatat` on its name (regular, this uid, one link, not group- or
other-writable, mode 0600, the directory's device), then `reclaim_into`/`reclaim` open the name
again. `open_file`'s descriptor check (`validate_file`, posix_support.h:111) covers type, uid,
links and 0022, but not the 0600 bits or the device, so a swap between the two calls is checked
on less than the name was (hunt row "completion `reclaimable` checks 0600 by `fstatat`",
hunt-open-replaced-name review N1). After the fix every condition `reclaimable` checks holds on
the opened descriptor, or the reclaim refuses exactly as `reclaimable` would (returns false or
nullptr), never opens a file it would have refused.

## Acceptance criteria

- A1 A test swaps the candidate between the name check and the open (a seam or an injected hook,
  not timing) for a file failing each condition the descriptor check lacks (mode 0400 or 0200
  where the process can still open it, another device where the test can make one; a condition
  the test cannot build on the host is named in the journal) and checks the reclaim refuses by
  value: the suite at the head, and a `--fails-without --commit` job at a mutant that drops the
  descriptor check, failing on the reclaimed file.
- A2 No refusal is loosened (D152): the existing reclaim and open tests pass unchanged, and a test
  shows a valid candidate still reclaims with its content.
- A3 [artifact] CHANGELOG.md names the change.
- A4 [ci] CI is green at the head.

## Contracts

`completion::PosixIO::reclaim` / `reclaim_into`: same signatures and results; a candidate is
accepted only if the opened descriptor passes every check. No format changes.

## Decisions

Lead, 2027-01-01: check the descriptor (`fstat` after the open), one rule in one place; whether
`reclaimable`'s name check stays as a fast path or folds into the descriptor check is the
contributor's, with the reason in the journal. High risk: an ownership check of a storage
library. One correctness review, whose questions: can any reclaim accept a file the name check
refuses; is a refused descriptor closed on every path; does the moved-name reopen of
`open_file` (completion:40da064) interact with reclaim.

## May land early

None.

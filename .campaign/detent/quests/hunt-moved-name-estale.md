# hunt-moved-name-estale: A name that kept moving fails with ESTALE, not ENOENT

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-moved-name-estale`.

## Outcome

`PosixIO::open_file` of an existing name that is still moving after its bounded reopens
(include/completion/posix.h:499 at completion:c4e84dd) throws
`std::system_error(ESTALE, std::generic_category(), ...)` instead of `ENOENT`, so a caller can
tell "the name kept moving" (retry) from "no such file" (an absent name, which keeps `ENOENT`).
Xapiand msg-1775: its blob-get-after-relaunch review F1 found a truly missing blob volume answers
503 Retry-After forever because both cases share `ENOENT`; Xapiand will map only the give-up's
code to 503. Also (hunt rows from hunt-reclaim-checks-descriptor): `docs/mechanisms/open-existing.md`
states the reclaim rule, and the reclaim test asserts a refused `_into` destination stays closed
and reusable.

## Acceptance criteria

- A1 The bound test (test/open_replaced_test.cc A2) checks the give-up throws `system_error` with
  `ESTALE`, and a test checks an existing-name open of an absent name still throws `ENOENT`
  (both by value): the suite at the head, and a `--fails-without --commit` job at a mutant that
  throws `ENOENT` at the give-up.
- A2 Reclaim is unchanged (D152): the reclaim tests pass, and a new check shows a refused
  `reclaim_into` leaves its destination closed and reusable.
- A3 [artifact] `docs/mechanisms/open-existing.md` names ESTALE for the give-up, ENOENT for an
  absent name, and the reclaim rule (the name check, then the same check on the opened
  descriptor; a failed descriptor is closed and the reclaim returns empty); CHANGELOG.md names
  the errno change.
- A4 [ci] CI is green at the head.

## Contracts

`completion::PosixIO::open_file` / `file()` for `create == false`: the give-up after the bound is
`std::system_error(ESTALE)`; an absent name is `ENOENT`; all else unchanged. Tell Xapiand the
landed commit (msg-1775).

## Decisions

Lead, 2027-01-01: ESTALE as Xapiand asks: the opened inode went stale under its name, and no other
path of `open_file` raises it. Greenfield (D43): no compatibility for the ENOENT give-up, which
landed today. Normal risk: an error code of one path; the correctness lead reads the diff and the
jobs (waived review unless the diff touches more than the give-up, the docs and the tests).

## May land early

None.

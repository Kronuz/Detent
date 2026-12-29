# hunt-faultfs-mutant-rot: consensus faultfs_mutants.py's checkpoint-drops-suffix mutant applies and is killed

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-faultfs-mutant-rot`.

## Outcome

consensus test/faultfs_mutants.py's mutant `checkpoint-drops-suffix` applies to the current code again and the faultfs suite kills it, or it is replaced by a mutant of the same behavior that does (hunt.md row 33). The script exits non-zero when a mutant's search text is missing, so rot fails loudly next time, if it does not already.

## Acceptance criteria

- A1 A job runs checkpoint-drops-suffix at the landed code: it applies and a named test fails under it (killed).
- A2 A job shows every other mutant in faultfs_mutants.py still applies at the landed code (no other rot), or the journal names each that does not with file:line.
- A3 The suite check passes at the landed code.

## Contracts

<What this quest provides or consumes (APIs, formats, protocols), stated precisely enough that a
quest depending on it can start before it lands.>

## Decisions

Lead: exploration from hunt.md row 33, 2026-12-27.

## May land early

<Internal code behind tests, unless the quest is a format, wire or public API. "None" when
everything waits for the review; `land --upto` refuses then.>

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

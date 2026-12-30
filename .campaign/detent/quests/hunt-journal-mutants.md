# hunt-journal-mutants: Every journal mutant applies and a kill reads as a kill

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-journal-mutants`.

## Outcome

A mutant whose search text no longer occurs proves nothing, and journal's test/mutants.py exits 0 when a mutant is killed, so a campaign `--fails-without` job reads a kill as "passed without the fix" (hunt.md rows 22, 26, 30: 16 entries match nothing at main; journal-recovery-sync worked around the exit code). This is consensus's hunt-mutant-leader-sync (consensus:1f288fc) for journal.

## Acceptance criteria

- A1 A job at the head applies every mutant in every journal mutant file to the head and reports each by name: 0 fail to apply. The journal lists each repaired or removed mutant with its file:line and why.
- A2 test/mutants.py exits nonzero when a mutant is killed and 0 when it survives, so a `--fails-without` job at a mutant commit fails exactly when the test catches it; a job shows one killed mutant failing and one survivor passing.
- A3 Each repaired mutant is killed: a `--fails-without` job at its mutant commit (refs/mutants/hunt-journal-mutants/<name>) runs the test the file names for it and fails.
- A4 [artifact] A ctest in the suite applies every mutant to the checkout (no build) and fails naming any that does not apply; a job at a commit with one search text broken shows it failing.
- A5 The suite check passes at the landed code.

## Contracts

None.

## Decisions

Lead, 2026-12-29: hunt.md rows 22, 26 and 30 as one class. Removing a mutant needs the code it mutated to be gone; a mutant whose fault still exists elsewhere is repaired to the new text. Rows were "after release (D193)": v1.0.0 has shipped.

## May land early

None.

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

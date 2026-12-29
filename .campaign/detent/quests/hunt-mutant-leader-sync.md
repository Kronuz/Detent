# hunt-mutant-leader-sync: every consensus mutant applies at main, and the suite says so when one stops

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-mutant-leader-sync`.

## Outcome

A mutant whose search text no longer occurs proves nothing: its job exits before a verdict. At consensus main (the lead's sweep, 2026-12-27) 8 of the 98 mutants in test/transport/mutant_commit.py do not apply: stuck-ignores-drain, stuck-never-fails, refuse-newest, no-hand-off, rpc-no-drain, data-unbounded, control-unbounded, leads-ignores-leader-sync (hunt row: its search lacks `|| kernel >= 1'000`). The other mutant files (test/*_mutants.py, test/transport/*_mutants.py) were not swept. Every mutant is brought back to the code it was written against (the same seeded fault, at the line that now holds it), or removed with the reason when the code it mutated is gone, and a suite test fails when any mutant stops applying.

## Acceptance criteria

- A1 A job at the head applies every mutant in every consensus mutant file to the head and reports each by name: 0 fail to apply. The journal lists each repaired or removed mutant with its file:line and, for a removal, the commit that removed the code.
- A2 Each repaired mutant is killed: a `--fails-without` job at its mutant commit (refs/mutants/hunt-mutant-leader-sync/<name>) runs the test the file's comment names for it and fails.
- A3 [artifact] A ctest in the suite applies every mutant to the checkout (no build) and fails naming any that does not apply; a job at a commit with one search text broken shows it failing.
- A4 The suite check passes at the landed code.

## Contracts

None.

## Decisions

Lead: from hunt.md row 125 widened to its class by the lead's sweep (8 of 98 stale), 2026-12-27. Removing a mutant needs the code it mutated to be gone; a mutant whose fault still exists elsewhere is moved, not removed (D152).

## May land early

None.

## Tasks

None.

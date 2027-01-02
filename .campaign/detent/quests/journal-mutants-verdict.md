# journal-mutants-verdict: journal's mutants.py reports kills truthfully and every entry applies

Risk: low. The lead writes this quest; contributors read it and never edit it.

## Outcome

Hunt rows "journal test/mutants.py exits 0 when the mutant is killed" and "16 entries no longer
match main's sources" (journal-recovery-sync, 2026-12-08; due after release, D193). journal's
`test/mutants.py` exits nonzero when a mutant survives and 0 only when every selected mutant is
killed, so a campaign `--fails-without` job reads it directly; each entry's pattern matches
journal main's sources, or the entry is removed with the reason the code it mutated is gone.

## Acceptance criteria

- A1 mutants.py run over every entry at the quest's head: each entry reports applied and killed,
  none "pattern not found": jobs.
- A2 A deliberately harmless entry (or a flag selecting one) makes mutants.py exit nonzero (a
  survivor), and a killed one exits 0: jobs.
- A3 [artifact] journal's docs (the test README or AGENTS.md) state the exit-code contract.

## Decisions

Lead, 2027-01-02: exploration batch while operator-input-doors holds Detent's CLI files.

## May land early

None.

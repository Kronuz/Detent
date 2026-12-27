# journal-delete-tail: A full-mode delete's one-in-five 150 ms tail is explained or removed

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status journal-delete-tail`.

## Outcome

On macOS, about one full-mode delete in five takes ~150 ms against a ~109 ms median (journal-delete-flush-by-mode's exclusive job 261226-194312-68574e: head mean 118.8 ms against 108.7 ms before journal-delete-power-atomic, p90 131-153 ms against 110-113). The device flush is not the cause (probe 261226-194959-609f73). This quest names the cause with a measurement and removes it, or states it in docs/mechanisms/host-delete.md as the platform's cost with the evidence that nothing in journal can remove it.

## Acceptance criteria

- A1 The cause is named by an experiment that moves the tail (a profile, a syscall trace or an A/B that removes one step), as strict or exclusive jobs at named commits.
- A2 If the cause is in journal: the fix lowers the full-mode mean and p90 to within the A/A band of journal:1c7dab5 (before journal-delete-power-atomic) in an exclusive interleaved A/B, the crash suite of journal-delete-power-atomic still passes, and a test fails without the fix where a test can show it. If not: A2 is the [artifact] `docs/mechanisms/host-delete.md` stating the cause with its job ids.
- A3 The suite and CI pass.

## Contracts

None.

## Decisions

Lead, 2026-12-26: exploration first (references/assignments/exploration.md), at most three experiments; a fix only once the cause is named.

## May land early

None.

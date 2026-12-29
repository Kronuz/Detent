# hunt-quiescence-docs: consensus quiescence.md states the current rest and wake rules

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-quiescence-docs`.

## Outcome

consensus docs/mechanisms/quiescence.md states the current rest condition and wake list, matching docs/lazy-noop.md and the code (AppendNoOp in the wake list).

## Acceptance criteria

- A1 [artifact] `docs/mechanisms/quiescence.md`: "AppendNoOp"
- A2 [manual] The lead checks each stated rule against include/consensus/core.h at the landed code, with file:line in the journal.

## Contracts

None.

## Decisions

Lead: exploration batch from hunt.md, 2026-12-27.

## May land early

None.

## Tasks

None; one exploration contributor. (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

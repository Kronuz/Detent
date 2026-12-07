# journal-open-kill-power: A kill then a power cut in the finishing open never leaves a group naming missing files

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status journal-open-kill-power`.

## Outcome

From journal-delete-power-atomic's durability re-review N1 (reviews/journal-delete-power-atomic-durability.md): a process killed during an open, followed by a power cut during the next process's finishing open, leaves a whole group whose checkpoint names missing files. Pre-existing (fails in full mode at the delete fix's parent, 261207-041454-4cd435), documented in docs/mechanisms/host-delete.md as open. After this quest `mark_lost` orders its removal after what it depends on (the review names one ordering point before `remove_artifacts`), and no cut of that sequence leaves a checkpoint naming a missing file.

## Acceptance criteria

- A1 The kill-then-power-cut cases in plain and full mode (the review's probes 261207-091123-949acf and 261207-091126-cca8f6, as tests) pass at every cut, checked by value; they fail without the fix.
- A2 docs/mechanisms/host-delete.md states the open's ordering without the 'open' caveat; a CHANGELOG line.
- A3 The suite and CI pass.

## Contracts

None beyond the quest's own repository.

## Decisions

Lead, 2026-12-07: filed from the durability re-review's N1; pre-existing, so it lands after journal-delete-power-atomic rather than holding it.

## May land early

Tests only.

## Tasks

None: one contributor.

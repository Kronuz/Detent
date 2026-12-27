# hunt-faultfs-plain-keep: faultfs plain-mode keep measures loss against the newest staged bytes

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-faultfs-plain-keep`.

## Outcome

faultfs's plain-mode `keep` measures lost pages against the newest staged bytes (`staged.back()`, else `durable`), as `drop_unstaged` does, so a plain-mode power loss that keeps staged writes is scored correctly.

## Acceptance criteria

- A1 `keep` measures against `staged.back()` when staged bytes exist, else `durable`; a test checks the lost-page count by value, with a `--fails-without` job at the old comparison (the row's `review3_plain_staged_keep` shape: 9 of 24 power losses per row throw at the old code).
- A2 [artifact] A CHANGELOG line: `CHANGELOG.md`: "keep"
- A3 The suite passes; CI is a deferred check.

## Contracts

Provides faultlab's faultfs power-loss model; consumers (journal, consensus) build against the pin and see no API change.

## Decisions

Lead: exploration batch from hunt.md, 2026-12-26 (row from journal-append-one-barrier durability review R14).

## May land early

None.

## Tasks

None; one exploration contributor. (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

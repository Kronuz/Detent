# hunt-host-outlives-journals: A Debug ~Host check refuses a Host destroyed while a Journal holds a group

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-host-outlives-journals`.

## Outcome

Destroying a journal Host while a Journal on it still holds a group is refused by a Debug check in `~Host` (an assertion or a diagnostic abort naming the misorder), not a use-after-free in `~Journal` -> `Host::unhold`. Release builds are unchanged.

## Acceptance criteria

- A1 A Debug test (a death test or a subprocess) destroys a Host before its Journal and sees the check fire with its message; a `--fails-without` job at the base shows the misorder is not caught there (a crash, an ASan report or silence, not the message).
- A2 Release code and on-disk bytes are unchanged: the suite passes, and the check compiles out under NDEBUG.
- A3 [artifact] The lifetime rule is stated in the Host's docs: `docs/` or the header names that a Host outlives every Journal on it.
- A4 The suite passes; CI is a deferred check.

## Contracts

journal's Host API: no signature changes.

## Decisions

Lead: exploration batch from hunt.md, 2026-12-27.

## May land early

None.

## Tasks

None; one exploration contributor. (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

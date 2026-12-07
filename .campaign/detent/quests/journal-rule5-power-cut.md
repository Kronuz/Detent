# journal-rule5-power-cut: Rule-5 damage survives a power cut at epoch open

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status journal-rule5-power-cut`.

## Outcome

Rule-5 damage survives a power cut at epoch open, and a test keeps it so. The behavior itself is already on main: journal-bound-first-open (journal:870382d, landed at journal:a2d65da) commits the table before the open record. The review's probe finds 0 of 17 cuts disagree at journal:0163834, against 11 of 17 at journal:900a11a (jobs bb5115, cc2cb2, 95e7ca), and a wider sweep finds 0 of 1,656 in full flush mode (34fa46). This quest adds the crash loop to journal's own tests, so a reorder fails CI, and states the plain-mode behavior. Re-scoped by the lead, 2026-12-01: option (c).

## Acceptance criteria

- A1 journal's test suite runs `first_open`'s cut loop (every operation between the epoch's open record and the table commit, each cut ended the review's 18 ways) and checks that reopen reports each damaged group with its pre-cut bound, by value, in full flush mode.
- A2 A mutant that moves the table commit after the open record fails A1's test (fails without).
- A3 [artifact] journal's `docs/mechanisms/` holds the cut table and states plain flush mode's outcome (louder `lost`, or a silent prefix, within plain mode's documented promise), with the measured 262 of 3,312 (6faa76).
- A4 The suite, ASan and CI pass.

## Contracts

Consumes `journal:close` (journal-clean-close's manifest format). If the fix changes the turn-log or manifest bytes, it is a format change under D43: no compatibility with older files, and the crc fixture is regenerated.

## Decisions

D171: journal recovery is Detent's. Xapiand's lead asked for it in RC-2 (msg-555). Lead, 2026-12-01: the fix already landed (journal:a2d65da), so the quest is coverage plus docs (option c). Not chosen: dropping it, which would leave a durability fix unguarded; and a full sync before the open record in plain mode, because plain mode's documented promise already holds.

## May land early

None: a durability change waits for its review.

## Tasks

T1 Implementation (the files above; strong tier, high effort; after journal-clean-close lands).

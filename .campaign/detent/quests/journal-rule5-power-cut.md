# journal-rule5-power-cut: Rule-5 damage survives a power cut at epoch open

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status journal-rule5-power-cut`.

## Outcome

A power cut at any point between a new epoch's open record (`turn_log.h`, the open at 272-274 at journal-lost-bound's commit) and `Host::open`'s table commit never forgets rule-5 damage, which is damage past the newest epoch's last kept turn. On reopen, every group that had damage is reported damaged (or bounded) with the same bound as before the cut, never `stored` with a sequence silently gone. Found by Xapiand's journal-lost-bound durability review F2: 11 of 17 cuts reopen with `damaged 0` (jobs 261121-141538-9a63b7 at ebd3038). Owned by Detent per D171; requested by Xapiand's lead (msg-555) for RC-2; it serves Xapiand X2 R2.

## Acceptance criteria

- A1 The crash model cuts power at every write and sync between the epoch's open record and the table commit (the review's 17 cuts, plus every sync the fix adds); at each cut, reopen reports each damaged group with its pre-cut bound, checked by value. The job also fails at main (fails without).
- A2 A table in the journal lists every cut point, what is durable at it, and what reopen reports, each row with its test.
- A3 A mutant that drops the fix's ordering (or its new record) fails A1's test.
- A4 [artifact] journal's `docs/mechanisms/` states where rule-5 damage lives across an epoch open and why a cut cannot lose it.
- A5 The suite, ASan, TSan and CI pass.

## Contracts

Consumes `journal:close` (journal-clean-close's manifest format). If the fix changes the turn-log or manifest bytes, it is a format change under D43: no compatibility with older files, and the crc fixture is regenerated.

## Decisions

D171: journal recovery stays in Detent's campaign. Xapiand's lead (msg-555, 2026-12-01) asked for it in RC-2. Open, for the lead: whether the bound moves into the epoch's open record or the table commits before the record. Decide it by the crash model, not prose.

## May land early

None: a durability change waits for its review.

## Tasks

T1 Implementation (the files above; strong tier, high effort; after journal-clean-close lands).

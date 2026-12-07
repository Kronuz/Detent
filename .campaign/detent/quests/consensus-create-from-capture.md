# consensus-create-from-capture: A group can be founded from a capture, durably, at the capture's term

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-create-from-capture`.

## Outcome

`Driver::create_from_capture(GroupId, journal::Identity, Capture, Term term, cancel_token)` founds a group at the capture's `(through, term)` with the capture as its base artifact. Hard state is {term >= the capture's, no vote, commit = through}, epoch 0, and the configuration comes from the group's options as `Driver::create` does (driver.h:334). It returns only once the table entry, base checkpoint, artifact and hard state are durable; a crash before that leaves the group absent or whole. A later Start campaigns at term + 1. Xapiand's strata-refound (B13, gates X1), design approved at strata:c10202cb (strata `docs/design/refound.md`; review in Xapiand `.campaign/xapiand/reviews/strata-refound-design.md`); asked in msg-566.

## Acceptance criteria

- A1 A test founds a group from a capture and checks by value: hard state (term, vote, commit), epoch 0, base checkpoint at `through`, the artifact's bytes, and the configuration from options; a Start then campaigns at term + 1 and the group commits a new entry.
- A2 Crash at every durable step of `create_from_capture` (each fsync or rename cut, ended as the journal's crash model allows): reopen finds the group absent or whole, never partial. A test that fails without the ordering (a mutant that writes hard state before the artifact is durable).
- A3 Refusals: a group id that exists, a term below the capture's, and a cancelled token each fail with a named error and leave nothing on disk.
- A4 [artifact] consensus `docs/DRIVER.md` documents the call, its durability order and its crash outcomes; CHANGELOG line.
- A5 The suite, TSan and ASan pass, and CI is green.

## Contracts

Provides `consensus:create_from_capture` as above; Xapiand's strata build quest consumes it (strata passes T_b + 2^32 as term). Consumes journal's Identity and its durable-write order.

## Decisions

Lead, 2026-12-01 (D182): Detent builds it under D177, ordered on Xapiand's X1 path right after consensus-links-boot-tiebreak, as its file set allows.

## May land early

None: public API with a durability contract.

## Tasks

One contributor: implementation, strong tier, high effort; durability review.

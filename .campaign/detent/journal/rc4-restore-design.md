# rc4-restore-design: journal

State: ready for review
Quest: .campaign/detent/quests/rc4-restore-design.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 1 (design): `docs/design/restore.md` and `docs/design/restore-model.py` written from a
  survey of today's code (authority, delivery, relay, reader, system tests) at Detent `66a0f143`.
  The model passes (2,637 runs, no failure) and each of its 13 ablations fails.

## Next

1. Lead: launch the `design` reviewer (A4: `.campaign/detent/reviews/rc4-restoration-design.md`).
2. Owner: rule Q1-Q4 in `docs/design/restore.md` (A5, PLAN.md rows). Recommendations: Q1 new
   `cluster`; Q2 `"restore": true` credential field plus `restore` stanza plus the store marker;
   Q3 `detent-authority export|restore ...` subcommands; Q4 the `cluster` change is the
   authorization, relays take a fresh mirror directory.

## Blocked on

Owner: Q1-Q4 (A5). Nothing else.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | [artifact] `docs/design/restore.md`: cites RESTORE_ARCHITECTURE.md and STAGE6 component 3 (status header), "What changed since the blueprint and STAGE6" table |
| A2 | [artifact] `docs/design/restore.md`, "Gate rows for rc4-restoration": A1-A4 each with procedure and job |
| A3 | `model` 261229-192855-b42e5c at `0b7a18a0`: exit 0, RESULT pass, 2,637 runs no failure, 0 UNEXPECTED (all 13 ablations fail); `doc` 261229-192854-bd66f3 exit 0 |
| A4 | review pending |
| A5 | [decision] pending owner rulings Q1-Q4 |

## Result

Design only, no product code. Findings that change earlier documents:

1. Keeping `cluster` does not work on today's code: a same-cluster agent store above the new head
   gets `Ahead` and no frame (`src/detent_distribution/session_frames.cc:35-38`), and a relay
   refuses the new group's lower seal (`src/detent_relay/namespace_relay.cc:263-264`). This
   corrects post-release-compat.md's rc4 assumption.
2. The blueprint's restore-only barrier route is unnecessary: health guides, per-voter offline
   comparison proves (D6).
3. The blueprint's stanza bypass is closed by a store-bound marker (D5).

## Rulings I made

- Fresh triple (cluster, group, epoch) as founding draws it, pending Q1.
- No new HTTP route (barrier dropped); ordinary credentials may be configured from the start.
- Marker in `directory.history` carries the store identity; a voter never recreates a store it
  had (vote amnesia), modeled as I7.
- The document is about 2,700 words with tables, over the design-doc 2,000 ceiling: A1-A2 require
  the what-changed, gate-row and build-step tables, and the model's ablation table is its evidence.
- Live empty namespaces are recreated by a set and a delete (D4); T3 tests it.

# rc4-restore-design: journal

State: ready for review
Quest: .campaign/detent/quests/rc4-restore-design.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Rounds 1-3 (design): CHANGES each; round 3 at `3c6510a6` (F17-F24). Converge ruling (lead,
  2026-12-29, quest file Decisions) ends the class by D8's rule; this is round 4.
- Round 4: D8 (the rule), D9 rederived from the formats (S1-S8 stored, W1-W9 wire/memory), the model
  loads D9's table and generates the clients' held state from it; local run 70,233 runs at `none`,
  0 failures; 31 ablations each fail with the invariants the doc names (61 s, `nice -n 19`).

## Next

1. Done: model 261229-230033-3a5791 at `a020040b` (RESULT pass; D9 17 rows, 17 keys, 34 removals
   caught; 70,233 runs at `none`, 0 failures; 31 ablations each fail, 0 UNEXPECTED, 0 D9 CHECK;
   log read whole); doc 261229-230033-fc43bb exit 0.
2. Lead: `design` re-review of round 4 (the ruling's six items, below).
3. Owner: rule Q1-Q6 in `docs/design/restore.md` (A5, PLAN.md rows).

## Blocked on

Owner: Q1-Q6 (A5). Recommendations:
1. Q1: (a) a new `cluster`; the design is written for it. (b) is offered with its cost: D8 never
   fires, so S1, S3, S6-S7 each need their own fence (directory head at F; `Dropped` for a lacked
   name below F; a mirror key that changes); none is modelled, and `keep-cluster` fails I1, I6, I8.
2. Q2: `"restore": true` credential field; the job in D5's marker; no stanza.
3. Q3: `detent-authority export` and `restore found|bootstrap|verify|activate|install`.
4. Q4: (a) D8: a `cluster` change authorizes the reset; a discarded namespace is unserved until its
   full copy lands (new user-visible gap, Limits 3); (c) keep-until-directory-omits is the no-gap
   alternative, at the cost of serving old values (I1).
5. Q5: a new CA per restore, and (d) the upstream certificate's cluster check in T0 (F22).
6. Q6: two format changes: F in the enabling entry and image, and the mirror table's cluster.

## Round 4: the converge ruling, item by item

| Item | Done | Where | Model |
| --- | --- | --- | --- |
| 1 the rule | D8: agent entries/directory (cluster recorded today), producer file by name, relay table by Q6's field; discard at load before serving or following; reconfiguration is a restart | D8 | `reset_clients`: agent load, relay load, producer open, each a crash point |
| 2 D9 from the formats | S1-S8 from `cursor.hh`, `store_table.hh:24-60`, `layout.hh:44-50`/`layout.cc:122-153`, `producer.cc:108-120,156`; W1-W9 wire and memory; refusal per row is rule, triple fence, CA, F or none | D9 | `HANDLERS` |
| 3 model from the list | `d9_rows` parses D9; `check_d9` fails a row without a key, a key without a row, a refusal mismatch, an unknown ablation; each of 34 removals is caught; an ablation missing a named invariant is UNEXPECTED. S1 (F17 cursor) and S3 (F18 lost namespace) are seeded; V2's state passes at `none` | model | `cluster-blind` (I1 I6 I8), `dropped-only` (I1 I8), `cursor-kept` (I6 I8) fail |
| 4 Q1 (a), (b) costed | written for (a); (b)'s four per-row fences named, "not modelled" | Q1 | `keep-cluster` fails I1 I6 I8 |
| 5 F21, F22 prerequisites | D8's last paragraph, T0 | D8, Build | n/a |
| 6 nits, length | F19: R8 is now S2, refused by the rule and F; `incarnation-kept` dropped. F20: group revision is W7 none; file names fold into S7. F23: CA digest named in Q1 (b) item 3. F24: F rides the enabling entry (one entry). Note 1: What-changed table to the status line, Model table into each D-section, Q2-Q6 one table, D8 rewritten, gates and pressure tables cut | doc | n/a |

Class (lead's ruling): state an agent, relay or producer holds across a restore that the new group
renumbers or never names. Invariant: once loaded, a reset client stores nothing another cluster
recorded (I8). Sites, each a D9 S row with its seeded value and ablation: S1 directory cursor
(`cursor-kept`), S2 entry cursor (`cluster-blind`), S3 lost namespace (`dropped-only`), S4 derived
files (`cluster-blind`, I8), S6-S7 mirror (`mirror-unlabelled`, `cluster-blind`), S8 producer
state (`cluster-blind`, I8); S5 is never compared.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | [artifact] `docs/design/restore.md`: cites RESTORE_ARCHITECTURE.md and STAGE6 component 3 and says what changed (status header) |
| A2 | [artifact] `docs/design/restore.md`, "Gate rows for rc4-restoration": A1-A4 each with procedure and job; A3 per-kind table |
| A3 | 261229-230033-3a5791 (model, pass), 261229-230033-fc43bb (doc) at `a020040b` |
| A4 | round 3 CHANGES; round 4 review pending |
| A5 | [decision] pending owner rulings Q1-Q6 |

Review probes at round 3: 261229-220455-4b6bd2 (failed = F17/F18 found on today's binaries, its
intended exit 1; F21 is main's), 261229-221356-de4a72 (V0-V5; its textual edits target the round-3
model and no longer apply: V2's held state is now the model's own S1/S3 seeding, and `none` holds).

## Result

Design only, no product code. Findings that change earlier documents:

1. One rule resets clients: each stored state records its cluster, discarded at load when it
   differs (D8); it is also main's fix for F21 and F22 (T0).
2. Keeping `cluster` (Q1 b) disables that rule and needs a fence per stored field, none modelled.
3. The blueprint's barrier route is unnecessary (D6); a marker `found` writes replaces the stanza
   (D5).
4. Renumbered revisions, positions and generations held by applications are refused by the floor F,
   a standing rule carried in the enabling entry (D4, D9).

## Rulings I made

- Wire values held by applications (W3-W6) ride the new triple, so neither the rule nor the triple
  fence reaches them; F does. The ruling's "rule or R1" holds for stored state (S rows).
- The agent discards per entry (each cursor records its cluster); the relay discards the whole table
  (one cluster field per table, Q6); the producer by file name. Granularity follows where the
  cluster is recorded today, so the only new field is the mirror table's.
- A discarded namespace is unserved until its full copy lands: a user-visible gap, named in Limits 3
  and offered in Q4 with the no-gap alternative.
- The model keeps Q5 (d) out: the reset relay's fence there is the CA, so `old-ca` still fails; (d)
  is T0's fix for main, not credit the model takes.
- I8 (discard) states the rule as an invariant; S4 and S8 have no harm beyond it (F and the triple
  fence refuse their values), so their ablation fails I8 only, as D9 says.
- `incarnation-kept` is dropped (F19): with S2 discarded under (a) and F above every old position,
  no delta is reachable; the 31 ablations add `cluster-blind`, `dropped-only`, `cursor-kept`.
- Length: 2,756 words by `wc`, against the 2,500 target; the excess is the D5 and D9 tables, and D9
  is the machine-readable list the ruling requires. No sibling file: it would leave the file set.
- No new file: the list lives in D9 itself, which the model parses (one place).
- `restore found` generates every node key on the restore host (Limits 6).
- Iterated with local `nice -n 19` one-core runs; the evidence is the queued jobs.
- Session: ran as a subagent, not a session titled `detent · contributor rc4-restore-design`.

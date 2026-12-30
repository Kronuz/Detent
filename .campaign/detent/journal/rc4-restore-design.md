# rc4-restore-design: journal

State: ready for review
Quest: .campaign/detent/quests/rc4-restore-design.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 1 (design) at `0b7a18a0`: CHANGES, F1-F6 (closed in round 2).
- Round 2 at `39efd0fa`/`b50fc58e`: model 261229-204204-2d309b passed; review CHANGES: F7-F9
  blocking, F10-F16 nits.
- Round 3 (last fix round) at `471f1d1e`: identifier table first (`2b968ddb`), then the fixes.
  Local `nice` run: 61,369 runs, no failure; each of 29 ablations fails (47 s).

## Next

1. Done: model 261229-213637-fb531d at `35838e0e` (RESULT pass; 61,369 runs at `none`, 0
   failures; 29 ablations each fail, 0 UNEXPECTED; log read whole); doc 261229-213636-486e59
   exit 0; F9 probe 261229-213638-7d27cf: with every relay on a fresh directory, `none`,
   `keep-cluster` and `mirror-unlabelled` hold (61,368 runs each), `old-ca` fails (I1, I6).
2. Lead: `design` re-review of round 3 (F7-F16 below).
3. Owner: rule Q1-Q6 in `docs/design/restore.md` (A5, PLAN.md rows).

## Blocked on

Owner: Q1-Q6 (A5). Recommendations:
1. Q1: a new `cluster` (what (b) gives up: R9's enforced discard, the agents' second fence, fresh
   producer state).
2. Q2: `"restore": true` credential field; the marker `found` writes; no stanza.
3. Q3: `detent-authority export` and `restore found|bootstrap|verify|activate|install`.
4. Q4: the `cluster` change authorizes the reset; a relay discards a mirror of another cluster.
5. Q5: a new CA per restore; (d) SPIFFE check on relay upstreams as a hunt for main's gap.
6. Q6: two format changes: the counter floor (entry and image field) and the mirror table's
   cluster.

## Findings folded in (round 3)

| ID | Fix | Where | Model |
| --- | --- | --- | --- |
| F7 | `found` writes the marker into each root; no marker = today's first start (founding's voters, later members); no stanza | D1, D5, Q2 | `start` no-marker branch creates an ordinary store; `marker-at-start` (the row-2-as-today without marker-at-root case) fails I2 |
| F8 | D9 table R1-R12 (table-first, `2b968ddb`); the floor is a standing state rule (unseen names answer F, first write F + 1, group revision and last generation start at F) | D4, D9, Q6 | `stale_identifiers` offers R3-R8; `floor-bootstrap-only` fails I1 after a namespace first written after activation (`late`); `absent-zero`, `generations-restart`, `incarnation-kept` fail I1 |
| F8 class | a relay mirror is a site: it is labelled with the configured cluster (`namespace_relay.cc:189`), so a kept mirror serves old data under the new name; the mirror records its cluster (format change, Q6) | D8, D9 R9, Q4, Q6 | the relay keeps its mirror in every run; `mirror-unlabelled` fails I1, I6 |
| F9 | Q1 (b) restated: with every relay on a fresh directory keep-cluster holds; what (b) gives up is R9's enforced discard, the agents' second fence (and Q5 d), fresh producer state | Q1 | agent checks follow the CA and the floor (`probe_q1.py`'s edits); keep-cluster fails only at the kept relay mirror (I1, I6); F9 probe job below |
| F10 | the resume activates from attestations on disk first | D7 | `checkpoint-after-attest` now an ablation, fails I6 |
| F11 | the marker is in the root, published whole; the created update is written as the format stamp, before the worker runs | D5 | `marker-unsynced` fails I2 |
| F12 | the "another store" row kept; marker records voter id and a store identity drawn before the store exists; I7 over every running voter; swap recovery | D5, Limits 4 | `store-unnamed`, `no-voter-id`, `no-store-mismatch` fail I7 |
| F13 | the quarantined leader proposes the floor entry (as EnablePositions, `service_runtime.cc:1442-1452`) before the restore `/open`; R from the marker; the entry names the restore producer; the 2^48 bound | D4, D9 | n/a (doc) |
| F14 | Q5 (d) | Q5 | n/a |
| F15 | pressure jobs 25 minutes; A4 checks RC-4 row 5 by `grep`; row 7 needs its own quest | gate rows | n/a |
| F16 | catch-up starts are crash points; status line present tense; new attempt needs new directories | D4, model | `catch_up` crash points |
| notes | cuts: Model prose, three What-changed rows, CA-only-fence once (Q5), "What review should check", status history | doc | n/a |

Class F8 (F2's): an identifier a restore renumbers that a stale client expectation can match.
Sites, each a D9 row with a value check in `stale_identifiers` or `reset_clients`: key revision
(R3), first positions after the restore (R4), absence revisions (R5), group revision (R6),
generations and sequences (R7), incarnations (R8), relay mirror seals and layouts (R9), file
names (R10). Rows R1, R2, R11 refuse on today's code (`no-fence`, `old-ca`); R12 holds no state.

Class F7/F12 (start-up table covers every voter): sites: ordinary first start, a member added
later, target before first start, crash between store and marker, copied data directory, swapped
journal, wiped journal, rolled-back store; each a row of D5 and a recovery in the model.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | [artifact] `docs/design/restore.md`: cites RESTORE_ARCHITECTURE.md and STAGE6 component 3 (status header), "What changed since the blueprint and STAGE6" table |
| A2 | [artifact] `docs/design/restore.md`, "Gate rows for rc4-restoration": A1-A4 each with procedure and job; A3 per-kind table |
| A3 | 261229-213637-fb531d (model, pass), 261229-213636-486e59 (doc) at `35838e0e`; F9 probe 261229-213638-7d27cf |
| A4 | round 2 CHANGES; round 3 review pending |
| A5 | [decision] pending owner rulings Q1-Q6 |

## Result

Design only, no product code. Findings that change earlier documents:

1. Keeping `cluster` works on today's code only with the floor and fresh relay directories; it
   gives up R9's enforced discard and the agents' second fence (Q1).
2. The blueprint's restore-only barrier route is unnecessary (D6).
3. The blueprint's stanza bypass is closed by a marker `found` writes (D5); no stanza remains.
4. A reset relay adopts layouts with no identity check (`namespace_relay.cc:280`), and a kept
   mirror is served under the new cluster (`namespace_relay.cc:189`): the CA and the mirror's
   recorded cluster fence it (Q5, Q6).
5. Renumbered revisions, positions and generations let stale preconditions succeed silently; the
   floor is a standing rule (Q6).

## Rulings I made

- Fresh triple as founding draws it, pending Q1; the model follows Q1 (a), Q5 (a), Q6 (a).
- No new HTTP route (barrier dropped); ordinary credentials may be configured from the start.
- No restore stanza: the marker `found` writes holds job, digest, R, voter id and the store
  identity; the stanza carried nothing more (F7's question).
- The store identity is drawn by `found` (the runtime already passes it to `node.create(id)`),
  so the job-only window that adopted any store is gone (F12).
- A copied whole root, configuration and node key included, is impersonation, a privileged bypass
  like removing the marker (Limits 4); a copied data directory is refused by the voter id.
- The relay keeps its mirror directory in every model run: the design must refuse a kept mirror,
  not rely on the procedure. That makes the round-2 `relay-mirror` ablation obsolete; it becomes
  `mirror-unlabelled`.
- Length: the review's listed cuts are made (about 500 words); D9 and F7-F16 add about 1,200, so
  the document is about 3,800 words by `wc`. The tables are what A1-A2 and D9 require.
- I3 after the receipt is a quorum rule (round 2, unchanged).
- `restore found` generates every node key on the restore host (Limits 5).
- Iterated with short local `nice -n 19` one-core runs; the evidence is the queued jobs.
- Session: ran as a subagent, not a session titled `detent · contributor rc4-restore-design`.

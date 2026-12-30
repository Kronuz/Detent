# rc4-restore-design: journal

State: waiting on jobs 261229-204204-2d309b (model, A3), 261229-204204-bd91b2 (doc), 261229-204143-f790da (probe)
Quest: .campaign/detent/quests/rc4-restore-design.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 1 (design) at `0b7a18a0`: model 261229-192855-b42e5c passed (2,637 runs, 13 ablations
  fail). Design review CHANGES (`.campaign/detent/reviews/rc4-restore-design-design.md`): F1-F4
  blocking, F5 blocking per lead, F6 nit.
- Round 2 (fix F1-F6): doc revision 2 (about 3,050 words) and a rewritten model: 55,337 runs, no
  failure, 21 ablations each fail (local `nice` run, 28 s).

## Next

1. Jobs: round-2 model and doc checks (`campaign verify --for A3`) and the retargeted probe (see
   Evidence). When they end: paste the probe's verdicts here; SURVIVES lines other than the two
   explained below are next-round work.
2. Lead: re-run the `design` review on round 2; confirm F1-F6 with the round's model job.
3. Owner: rule Q1-Q6 in `docs/design/restore.md` (A5, PLAN.md rows).

## Blocked on

Owner: Q1-Q6 (A5). Recommendations:
1. Q1: a new `cluster`.
2. Q2: `"restore": true` credential field, `restore` stanza, store-bound marker.
3. Q3: `detent-authority export` and `restore found|bootstrap|verify|activate|install`.
4. Q4: the `cluster` change authorizes the reset; relays take a fresh mirror directory.
5. Q5: a new CA per restore (the relay's only fence against an old voter it lists).
6. Q6: a revision floor entry at the next era, so stale preconditions fail closed (a format change).

## Findings folded in (round 2)

| ID | Fix | Where | Model |
| --- | --- | --- | --- |
| F1 | `restore found` founds the triple, a new CA, three node certificates, voter configs; T1 builds it; Q5 (CA); a reset relay is fenced only by the CA | D1, D8, Q3, Q5, T1, T6 | relay offered an old voter's layouts (`reset_clients`); ablation `old-ca` fails I1, I6 |
| F2 | Q6 with options; recommended floor entry at `((R >> 48) + 1) << 48`; A1 negative | D4, Q6, gate A1 | `stale_match` in `probe`; ablation `revisions-restart` fails I1 |
| F3 | receipt: temporary, sync, `link` (never replaces), directory sync, SHA-256 trailer; install and attestations by rename; artifact by link; `test_restore_power_cut` named | D3, D7, gate A4 | each file write is 4 crash points; `drop` loses unsynced names; `receipt-in-place`, `install-in-place` fail I6 |
| F4 | A3 per-kind table (bound, stimulus, pass), selection check, census, resource return measured outside the process; A4 power-cut test and RELEASE_MAP check named | gate rows | n/a |
| F5 | the checkpoint is the floor's durable base (`checkpoint.h:103`); start-up reads it | D5 last row, D6 | `receipt_valid` reads `v.checkpoint`; `no-checkpoint` and `checkpoint-after-receipt` (activation before checkpoint) fail I6 |
| F6 | `network.py:120`; `test_system_restore_leader_death` named | gate A2 | n/a |
| note 1 | export from the most advanced survivor; `export` prints its applied index | D2 | n/a |
| note 3 | the seal closes the one restore session; the state refuses its reopen | D4 | I3 quorum rule; `no-seal` fails I3; the resume is crashed again, liveness after resume asserted |
| probe | receipt keyed by voter id (store, checkpoint); job check dropped (stores are fresh); clone recovery | D5, D7 | `same-stores` fails I7; `receipt-unbound` fails I2, I7 |

Class (F3): every file the restore writes is its primitives; sites: artifact, marker, attestation,
receipt, install copy. The model covers attestation, receipt and install as four-step writes; the
marker stays an atomic replace (as `format` today); the artifact's trailer catches a torn file.

Reviewer probe 261229-195247-1a4bc5 was cancelled before it ran (head moved). I ran its script
locally on the round-1 model (`.scratch/rc4/model-r1.py`): SURVIVES for no-checkpoint,
no-store-mismatch, no-job-check, no-distinct-stores, no-store-binding; detected for peer-unfenced,
no-floor, start-before-install, restore-after-receipt, mixed-group; double-crash and rerun-liveness
had no failure. Retargeted at round 2 (`.scratch/rc4/probe_model_r2.py`, local run): detected
no-checkpoint, peer-unfenced, no-distinct-stores, no-store-binding, start-before-install,
restore-after-receipt; no-floor detected after the rollback change (to be confirmed by the job).
Still SURVIVES, explained:
1. checkpoint-after-attest: harmless; verification reruns whole while no receipt exists. The
   ordering that matters, activation before checkpoint, is the `checkpoint-after-receipt` ablation.
2. no-store-mismatch (D5's "another store" refusal): covered by the receipt's per-voter store
   binding and distinct stores; kept as an early operator diagnostic. Open for the reviewer: make
   it load-bearing (marker records the voter id; I7 over every live voter) or drop the row.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | [artifact] `docs/design/restore.md`: cites RESTORE_ARCHITECTURE.md and STAGE6 component 3 (status header), "What changed since the blueprint and STAGE6" table |
| A2 | [artifact] `docs/design/restore.md`, "Gate rows for rc4-restoration": A1-A4 each with procedure and job; A3 per-kind table |
| A3 | model 261229-204204-2d309b, doc 261229-204204-bd91b2 at `d7d9f48c` (pending); probe 261229-204143-f790da (retargeted review probe) at `ad470181` |
| A4 | round 1 CHANGES; round 2 review pending |
| A5 | [decision] pending owner rulings Q1-Q6 |

## Result

Design only, no product code. Findings that change earlier documents:

1. Keeping `cluster` does not work on today's code (`session_frames.cc:35-38`,
   `namespace_relay.cc:263-264`); corrects post-release-compat.md's rc4 assumption.
2. The blueprint's restore-only barrier route is unnecessary (D6).
3. The blueprint's stanza bypass is closed by a store-bound marker (D5).
4. A reset relay adopts layouts with no identity check (`namespace_relay.cc:280`): the CA is its
   only fence (Q5).
5. Renumbered revisions let stale compare-and-sets succeed silently (Q6).

## Rulings I made

- Fresh triple as founding draws it, pending Q1; the model follows Q1 (a), Q5 (a), Q6 (a).
- No new HTTP route (barrier dropped); ordinary credentials may be configured from the start.
- Marker in `directory.history` carries the store identity; a voter never recreates a store it
  had (I7).
- The document is about 3,050 words, over the design-doc ceiling: A1-A2 and F1-F4 need the
  what-changed, gate-row, pressure, ablation and build-step tables; prose was cut first.
- I3 after the receipt is a quorum rule: a voter rolled back past the seal still admits a restore
  request but cannot commit it, since its peers hold the seal and the state refuses the reopen.
- `restore found` generates every node key on the restore host (Limits 5), as founding does today.
- Receipt job check dropped: fresh storage identities make the per-voter store binding cover it.
- Iterated the model and probes with short `nice -n 19` one-core runs (28 s, 2 min) instead of
  queued jobs; the evidence is the queued jobs.
- Session: ran as a subagent, not a session titled `detent · contributor rc4-restore-design`.

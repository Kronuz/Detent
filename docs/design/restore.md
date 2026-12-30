# Restoring an authority into a fresh three-voter group

- Status: revision 4, 2026-12-29, for review (lens `design`). Nothing is built. Read at Detent
  `66a0f143` and its pins; citations without a repository are Detent's.
- Supersedes `docs/RESTORE_ARCHITECTURE.md` and implements the restore half of
  `docs/STAGE6_ARCHITECTURE.md` component 3. Changed since them: the admin tool is gone
  (`CHANGELOG.md:293-295`), so `detent-authority` gains `export` and `restore` (Q3); no barrier
  route (D6); a marker, not a stanza, binds quarantine (D5); D8 replaces the retired `reset_from`
  (`tests/detent_delivery/test_managed_config.cc:215-221`); D9 is new.
- Model: `docs/design/restore-model.py`, which loads D9's table.

## Abstract

A restore rebuilds an authority's definitions from one voter's exported committed state into a new
three-voter group with a new `cluster`, `group`, `epoch` and CA. A restore host replays the export
into the quarantined group as ordinary transactions and seals the session; each voter is compared
offline with the export, checkpointed, and attests. One receipt of three equal attestations is the
commit point. Clients reset by one rule (D8): a client discards every stored state of another
cluster before it serves or follows anything.

## Why

RC-4's gate needs a restore under a new epoch (`docs/RELEASE_PLAN.md:18`); nothing under `src/`
exports, restores or quarantines. A copied directory makes three copies of one store, ballots
included, and an image of another identity is refused (`src/detent_authority/state_image.cc:176`;
incarnations digest the identity, `src/detent_authority/state.cc:132-147`). Replay as transactions
is the only path.

## Design

```
source voter (stopped)        restore host                         new voters v1..v3
  export ──artifact──▶ found: validate, triple, CA, roots ─▶ bootstrap (txns, seal) ─▶ quarantined
                                                stop ─▶ compare, checkpoint, attest on each host
                       receipt ◀── three equal attestations
                       install ─────────────────────────────────────────────▶ active
```

**D1. A restore founds fresh roots.** `restore found` validates the artifact (D3), draws the
triple, a CA (Q5) and three node certificates under `spiffe://<cluster>/detent/node/` as founding
does (`src/detent_authority/founding.cc:310-314`; consensus
`include/consensus/transport/admission.h:49-58`), and publishes each root exclusively
(`founding.cc:316-329`) with its pinned `voters` (`service_options.cc:269`), TLS files, D5's marker
and the restore credential: founding's `stage()` (`founding.cc:306-331`) for three. Ablation:
`validate-late` (I5).

**D2. Export is offline.** `detent-authority export` opens a stopped voter's directory under its
owner lock, recovers the committed log with no network, and streams the `ImageEncoder`
(`state_image.cc:121-142`); T1 moves the test-only offline runtime
(`tests/detent_authority/offline_runtime.hh:8-64`) into `src/`. It prints the applied index, so the
operator picks the most advanced survivor.

**D3. The artifact** is written to a temporary name, synced, linked (`link` never replaces,
completion `include/completion/io.h:259-261`), and its directory synced:

| Part | Content |
| --- | --- |
| Header | magic `DTRSTR01`, source triple, semantic limits, applied index and term, revision, image length |
| Body | the `DTAIMG04` image (`state_image.cc:36-108`) in chunks of at most 64 KiB |
| Trailer | SHA-256 of every preceding byte |

Validation reads it once, checks the trailer, and decodes an owned `State` bounded by `Limits`
(`src/detent_authority/state.hh:41-50`). Credentials never enter it.

**D4. Bootstrap is ordinary transactions in one sealed session.** The quarantined leader's enabling
entry (`service_runtime.cc:1438-1452`) carries F = `((R >> 48) + 1) << 48`, R the header's revision
from the marker, and names the restore producer; the restore `/open` waits for it. A
`RestoreBatchCursor` walks `namespace_records` (`state.hh:259-261`) into transactions of at most
128 operations and 256 KiB (`service.cc:336-337`), one outstanding, identical bytes on retry
(`tests/detent_system/writers.py:100-105`). Tombstones are not restored
(`state_administrative.cc:159`). The last entry closes the session (the seal), and the state refuses
the named producer a second open (T2; `state.cc:256-268` reopens today). An interrupted bootstrap
never resumes; a new attempt founds new roots. Ablations: `no-seal` (I3), `new-bytes` (I4).

**D5. Quarantine is bound to the store.** `found` writes a marker `restore` into each root's
`directory.history` (`service_runtime.cc:917-918`): job, artifact digest, R, voter id and a storage
identity it draws. At first start the voter creates its store under that identity
(`service_runtime.cc:1007-1019`) and marks the marker created before its worker runs, written as the
format stamp is (`service_runtime.cc:250-265`). Start-up decides by files, the voter id being the
configured `node` (`service_options.cc:257`):

| Marker | Store | Start |
| --- | --- | --- |
| absent | any | ordinary voter, as today |
| names another voter | any | refused: another voter's directory |
| names X | another | refused: a swapped journal |
| names X, created | absent | refused: a recreated store forgets its votes |
| names X, not created | absent or X | creates X if absent, marks it created, then as below |
| names X, created | X | active if its intact receipt copy names, for this voter id, X and a checkpoint at most its own; else quarantined |

Quarantined, a voter takes only the restore credential, on producer routes, serves no session or
`/history/*`, and `/health` says `"quarantined":true`; active, it refuses the restore credential. Ablations: `marker-at-start` (I2), `marker-unsynced`
(I2), `store-unnamed` (I7), `no-voter-id` (I7), `no-store-mismatch` (I7), `create-missing` (I7),
`restore-active` (I3), `sessions-quarantine` (I3).

**D6. Verification is offline and per voter.** Once each voter's `/health` `applied`
(`service_runtime.cc:838-848`) reaches the leader's `committed`, the host stops all three. On each
host `restore verify` compares every definition, override, live empty namespace and the seal with
the artifact, writes a consensus checkpoint at that index (consensus
`include/consensus/checkpoint.h:103`), then the attestation: job, digest, voter id, storage
identity, checkpoint index, result. A store rolled back past its checkpoint stays quarantined; a
lagging voter attests unequal and is verified again. Ablations: `quorum-proof` (I2),
`no-checkpoint` (I6), `checkpoint-after-attest` (I6), `checkpoint-after-receipt` (I6).

**D7. One receipt is the commit point.** `restore activate` builds it from three equal attestations
of one job, distinct storage identities and the configured voter ids, mapping each voter to its
store and checkpoint, under a SHA-256 trailer. Written to a temporary name, synced, linked to
`receipt`, directory synced: the link is the activation. `restore install` writes each voter's copy
the same way, renaming over a torn one. Before the link, activation reruns from the attestations on
disk. Ablations: `receipt-two` (I2, I6), `receipt-unbound` (I2), `same-stores` (I2),
`receipt-in-place` (I6), `install-in-place` (I6).

**D8. A client discards every stored state of another cluster.** Each state a client stores records
its cluster: an agent's directory and entry cursors (`include/detent/cursor.hh:19-31`,
`include/detent_local/store_table.hh:26,58`), a producer's state file by its name
(`src/detent_agent/producer.cc:156,500`), a relay's mirror table by a field Q6 adds. At load, before
it opens a session, answers a reader or follows an upstream, a client discards what another
cluster recorded:

1. The agent publishes one table without those entries, files and slots, its directory cursor at
   the configured cluster and 0 (`src/detent_local/agent_store.cc:332,465-466`).
2. The relay refuses the table as it refuses another layout, and rebuilds from upstream
   (`src/detent_relay/mirror.cc:136-143`).
3. The producer opens only the file its cluster names.

Reconfiguration is a restart, so load is the one point; a crash before the publish discards again.
Changing `cluster` and `ca` is the reset and its authorization (Q4). Under Q1 (a) nothing of the
old group survives: not an entry no frame names (`src/detent_authority/frames_export.cc:41-43`),
nor a directory position the new group reuses (`frames_export.cc:53`, `state.cc:172`). Ablations:
`cluster-blind` (I1, I8), no client compares; `dropped-only` (I1, I8), the agent drops an entry only
on a `Dropped` frame, as today (`src/detent_delivery/coordinator.cc:725-734`); `cursor-kept` (I6,
I8), the directory position survives, relabelled.

Prerequisites: main has the gaps without a restore (`.campaign/detent/hunt.md`, review round 3
F21 and F22), so T0 lands the rule there: item 1 for an agent reconfigured to another cluster
(F21, probe 261229-220455-4b6bd2), item 2 for a relay's kept mirror, and for layouts a relay adopts
before its only cluster check (`src/detent_relay/namespace_relay.cc:231,280`) the cluster its
upstream's certificate names (F22, Q5 d).

**D9. Every field a client stores or sends.** S rows are stored, W rows sent or held in memory. The
model loads this table: a row it lacks, a key no row names, a refusal modelled otherwise, or an
ablation missing an invariant named here fails its run. Refusals: the rule (D8), the triple fence
(`service.cc:302-308`, `peers.hh:10-18`, `coordinator.cc:455-456`), the CA (Q5), F, or none.

| # | Field | Where | Model | Refused by | Ablation (invariants) |
| --- | --- | --- | --- | --- | --- |
| S1 | agent directory cursor | `store_table.hh:58`, `cursor.hh:28-31` | `agent.directory` | rule | cursor-kept (I6, I8) |
| S2 | agent entry cursor, a name the new group holds | `store_table.hh:26`, `cursor.hh:19-26` | `agent.entry` | rule; F rules out `Ahead` (`session_frames.cc:38`) | cluster-blind (I1, I8) |
| S3 | agent entry cursor, a name the new group lacks | `frames_export.cc:41-43` | `agent.lost` | rule | dropped-only (I1, I8) |
| S4 | entry slot, generation, ordinal, root, digests, files | `store_table.hh:27-31`, `derived_ids.cc:41-52` | `agent.derived` | rule, with its entry | cluster-blind (I8) |
| S5 | table sequence, profile, `change` store word | `store_table.hh:57,59`, `change_file.hh:10-11` | `agent.local` | none: never compared | none |
| S6 | mirror seal (a log index), sequence | `layout.hh:44-50`, `layout.cc:122-130` | `relay.seal` | rule, on Q6's cluster | mirror-unlabelled (I1, I6) |
| S7 | mirror entries, history files, rings | `layout.cc:131-153`, `namespace_relay.cc:146-151` | `relay.entries` | rule, with the table | cluster-blind (I1, I8) |
| S8 | producer generation, sequence, requests in flight | `producer.cc:108-120` | `producer.state` | rule; W1 and F behind it | cluster-blind (I8) |
| W1 | triple in requests, frames, peer messages | `service.cc:302-308` | `wire.triple` | triple fence | no-fence (I1) |
| W2 | CA, certificates, pins | `founding.cc:310-314` | `wire.ca` | CA | old-ca (I1, I6) |
| W3 | `expected_revision` | `state.cc:367` | `wire.revision` | F | revisions-restart (I1) |
| W4 | `expected_namespace`, a name first written later | `state.cc:164,313` | `wire.late` | F, standing | floor-bootstrap-only (I1) |
| W5 | `absent_namespace_revision` | `state.cc:128-131,318` | `wire.absent` | F, standing | absent-zero (I1) |
| W6 | an application's generation | `state.cc:274` | `wire.generation` | F | generations-restart (I1) |
| W7 | group revision in results | `state.cc:380-382` | `wire.group-revision` | none: no request takes it | none |
| W8 | an old voter's term, index, votes, voter id | `peers.hh:10-18` | `voter.consensus` | triple fence, then CA | no-fence (I1) |
| W9 | session ids, leases, local generation ids | `namespace_sessions.cc:24-45`, `agent_store.cc:580-611` | `memory.session` | none: one process's memory | none |

F is a standing rule: an unseen name answers F, its first write takes F + 1, and the group revision
and generations start at F, above every old value; a group never restored has F = 0, and an era's
end answers `exhausted`. W3-W6 ride the new triple, so only F refuses them.

## Contracts

Frozen when rc4 ships, none read by release 1: D3's artifact, D5's marker, start-up table and
routes, D6-D7's attestation and receipt, F in the enabling entry and image, and the mirror table's
cluster. Voters gain the restore credential (Q2); clients gain no key.

## Model

`/usr/local/bin/python3 -I docs/design/restore-model.py` checks D9 against itself, then crashes a
run after each of its 58 primitives, recovers seven ways, crashes the resume again, and offers every
live component every row of D9. Under Q1 (a), Q5 (a) and Q6 (a) nothing fails, and each of the 31
ablations named here breaks its invariants (I1-I8, in its docstring).

## Gate rows for rc4-restoration

| Criterion | Procedure | Job (level) |
| --- | --- | --- |
| A1 restore under a new epoch | `tests/detent_system/run_restore.py`: seed `mixed.py`, export, found, bootstrap, activate; old-triple requests refused; reset agents full-copy, `mixed_oracle` checks every value. Negatives: each refusing row of D5 and D9, bad artifacts, a lagging voter, `/open` after the seal | `test_system_restore`, `test_system_restore_negatives` (light) |
| A2 fixed-voter failures | the writer-failover, partition, all-down, no-quorum, `run_writers.py` and snapshot catch-up tests; new: delayed peers (`tests/detent_system/network.py:120`), leader death in bootstrap | `suite`, `test_system_managed_delayed_peers`, `test_system_restore_leader_death` (light) |
| A3 conservation under pressure | `tests/detent_system/run_pressure.py --kind K`, each kind below, then all | `pressure-<kind>`, `pressure-all` (strict, 25 minutes) |
| A4 complete-state recovery | A1-A3 end with the complete-state oracle; `tests/detent_authority/test_restore_power_cut.cc` cuts power after each file event of export, found, marker, attestation, receipt, install and D8; RC-4 row 5 of `.campaign/detent/RELEASE_MAP.md` reads ✔ (`grep`) | `suite`, `test_restore_power_cut`, `campaign verify` |

A3's census reads nothing from the process under test: after each stimulus settles, every
configured namespace is served complete or refused naming its bound, an `all:0` session and the
store's files equal the producer receipts (`writers.py:216-240`), and RSS (within max(8 MiB, 10%)),
mappings, descriptors, connections and files return to the baseline.

| Kind | Stimulus past its bound | Pass |
| --- | --- | --- |
| heap | one namespace past `heap_bytes` | refused naming the bound; others advance |
| mapping | readers open more than `mapping_bytes` | admission refuses; no partial read |
| disk | generations past `disk_bytes`, `disk_entries` | under the bound; nothing served lost |
| session | N+4 agents against `subscription_limits` | 4 refused at `/open` |
| connection | `max_clients` + 16 idle connections | excess refused; writes continue |
| history | writes past small carry and `log_entries` while a relay and an agent lag | both catch up, no gap |
| pinned-reader | 16 generations under leases over 8 | pinned kept as debt, the rest reclaimed |

## Build steps

Each lands alone on its tests; T5 waits for operator-input-doors.

| Step | What | After |
| --- | --- | --- |
| T0 | D8 on main (F21, F22); the W7 test gains a namespace the new cluster lacks (`tests/detent_delivery/test_managed_process.sh:184-206`) | Q4-Q6 |
| T1 | offline runtime in `src/`, artifact writer and validator, `found` | Q1-Q3 |
| T2 | D4-D5 and F in the authority | Q2, Q6 |
| T3 | `RestoreBatchCursor`, bootstrap client | T1, T2 |
| T4 | D6-D7, `run_restore.py`, `test_restore_power_cut` | T0, T3 |
| T5 | subcommands and their reference page | T4, Q3 |
| T6-T8 | gate rows A2-A4; refusals name their remedy | T4 |

## Limits

1. Commits after the export's cut are lost; unknown outcomes stay unknown.
2. The restore cannot fence the old group; the operator stops it. **Silent:** a client still on the
   old `cluster` and CA serves old data, and readers read an agent's last table until its load.
3. A discarded namespace is unserved until its full copy lands (Q4).
4. Validation holds the decoded state in memory, up to the 128 MiB state limit.
5. Removing the marker, or copying a whole root with its node key, is a privileged bypass.
6. `found` generates every node key on the restore host.
7. Two local VMs are not three failure domains; no device power loss is qualified.

## Owner questions

**Q1. Does a restore keep `cluster`?** (a) A new `cluster` (D1); this design is written for it. (b)
Keep it, saving one field per client. D8's rule then never fires, so each S row needs its own
fence, and the model covers none: its `keep-cluster` (I1, I6, I8) fails.

1. S1: the directory head starts at F, else a reused position hides new names.
2. S3: a voter answers `Dropped` for a followed name it lacks below F, a protocol change.
3. S6-S7: the mirror records the group (a wire change) or its `ca` digest (a CA rotation discards).
4. S2, S8, W8: F and the CA alone refuse them; a CA bundle or Q5 (b) admits an old voter.

Recommend (a).

| Question | Options | Recommend |
| --- | --- | --- |
| Q2 credential | (a) `"restore": true` beside `publish` (`service_options.cc:339`), the job in D5's marker; (b) a restore secrets file; (c) a stanza naming the job, a second copy | (a) |
| Q3 commands | (a) `detent-authority export` and `restore found`, `bootstrap`, `verify`, `activate`, `install`; (b) a `detent-restore` program; (c) `detent restore`, which owns no voter directory | (a) |
| Q4 client reset | (a) D8: a `cluster` change authorizes it, with a gap until each full copy; (b) a reset flag per client; (c) keep entries until a full directory omits them: no gap, but old values served (I1) | (a) |
| Q5 CA | (a) new per restore: TLS is a reset relay's only fence, since layouts carry no identity (`src/detent_relay/http_upstream.cc:241-256`); (b) the old CA: nothing fences that relay; (c) a cluster on layouts, a wire change; (d) a relay checks its upstream certificate's cluster (`src/detent_relay/configuration.cc:85`), F22's fix | (a), and (d) in T0 |
| Q6 formats | (a) F in the enabling entry and image (`service_runtime.cc:96-98`), the cluster in the mirror table; (b) F only: S6-S7 unrefused; (c) no F: W3-W6 unrefused; (d) restore-only revisions: W4-W5 still need F | (a) |

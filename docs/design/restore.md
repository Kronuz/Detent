# Restoring an authority into a fresh three-voter group

- Status: revision 5, 2027-01-01, for review (lens `design`). Nothing is built. Read at Detent
  `587a05ea` and its pins; citations without a repository are Detent's.
- Supersedes `docs/RESTORE_ARCHITECTURE.md` and implements the restore half of
  `docs/STAGE6_ARCHITECTURE.md` component 3. Changed since them: the admin tool is gone
  (`CHANGELOG.md:293-295`), so `detent-authority` gains `export` and `restore` (Q3); no barrier
  route (D6); a marker, not a stanza, binds quarantine (D5); the new group's answer (D8) replaces
  the retired `reset_from` (`tests/detent_delivery/test_managed_config.cc:215-221`); D9 is new.
- The owner's accepted choices (D283, `.campaign/detent/PLAN.md:556`): O1, a reset agent serves its
  last values until the new group's first answer; O2, a relay runs rc4 at its reset; O3, a restored
  group never runs release 1.
- Model: `docs/design/restore-model.py`, which loads D9's table.

## Abstract

A restore rebuilds an authority's definitions from one voter's exported committed state into a new
three-voter group with a new `cluster`, `group`, `epoch` and CA. A restore host replays the export
into the quarantined group as ordinary transactions and closes the session; each voter is compared
offline with the export, checkpointed, and attests. One receipt of three equal attestations is the
commit point. Clients reset by the new group's answer (D8): it answers another cluster's cursor in
full, so every agent and every open reader handle since v1.0.0 converges through a publish it
already applies.

## Why

RC-4's gate needs a restore under a new epoch (`docs/RELEASE_PLAN.md:18`); nothing under `src/`
exports, restores or quarantines. A copied directory makes three copies of one store, ballots
included, and an image of another identity is refused (`src/detent_authority/state_image.cc:176`;
incarnations digest the identity, `src/detent_authority/state.cc:132-147`). Replay as transactions
is the only path.

## Design

```
source voter (stopped)        restore host                         new voters v1..v3
  export ──artifact──▶ found: validate, triple, CA, roots ─▶ bootstrap (txns, close) ─▶ quarantined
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

**D4. Bootstrap is ordinary transactions in one closed session.** The quarantined leader's enabling
entry (`service_runtime.cc:1439-1453`) carries F = `((R >> 48) + 1) << 48`, R the header's revision
from the marker, and names the restore producer; the image carries both, which no field holds today
(`state_image.cc:84-96`), so a voter loaded from a checkpoint refuses that producer too. The
restore `/open` waits for the entry. A
`RestoreBatchCursor` walks `namespace_records` (`state.hh:259-261`) into transactions of at most
128 operations and 256 KiB (`service.cc:355-356`), one outstanding, identical bytes on retry
(`tests/detent_system/writers.py:100-105`). Tombstones are not restored
(`state_administrative.cc:159`). The last entry closes the session, and the state refuses
the named producer a second open (T2; `state.cc:256-268` reopens today). An interrupted bootstrap
never resumes; a new attempt founds new roots. Ablations: `no-close` (I3), `new-bytes` (I4).

**D5. Quarantine is bound to the store.** `found` writes a marker `restore` into each root's
`directory.history` (`service_runtime.cc:918-919`): job, artifact digest, R, voter id and a storage
identity it draws. At first start the voter creates its store under that identity
(`service_runtime.cc:1008-1020`) and marks the marker created before its worker runs, written as the
format stamp is (`service_runtime.cc:251-266`). Start-up decides by files, the voter id being the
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

**D6. Verification is offline and per voter, at a history seal.** A checkpoint captures the newest
durable history seal (`src/detent_authority/node.cc:122-128`), and a relay's layouts list the names
live at it (`src/detent_authority/layout_export.cc:41-43`). So the host waits for the seal entry
the leader proposes after the close (`service_runtime.cc:1454-1470`; `seal_after`, 1 s by default)
and for each voter's `/health` `applied` (`service_runtime.cc:839-849`) to reach the leader's
`committed`, then stops all three. On each host `restore verify` compares every definition,
override, live empty namespace and the close with the artifact at the newest seal, which must be
the log's end, writes a consensus checkpoint there (consensus
`include/consensus/checkpoint.h:103`), then the attestation: job, digest, voter id, storage
identity, checkpoint index, result. A store rolled back past its checkpoint stays quarantined; a
lagging voter, or one sealed below the close, attests unequal and is verified again. Ablations:
`quorum-proof` (I2), `no-checkpoint` (I6), `checkpoint-after-attest` (I6),
`checkpoint-after-receipt` (I6), `seal-uncovered` (I10).

**D7. One receipt is the commit point.** `restore activate` builds it from three equal attestations
of one job, distinct storage identities and the configured voter ids, mapping each voter to its
store and checkpoint, under a SHA-256 trailer. Written to a temporary name, synced, linked to
`receipt`, directory synced: the link is the activation. `restore install` writes each voter's copy
the same way, renaming over a torn one. Before the link, activation reruns from the attestations on
disk. Ablations: `receipt-two` (I2, I6), `receipt-unbound` (I2), `same-stores` (I2),
`receipt-in-place` (I6), `install-in-place` (I6).

**D8. Clients reset by the new group's answer.** Changing a client's `cluster` and `ca` is the
reset and its authorization (Q4). No client compares a cluster and nothing is dropped: the new
group answers through the one transition every release applies. An agent publishes a full copy of
another identity in the entry's own slot (`src/detent_local/agent_store.cc:507-514`), and a handle
follows a listed entry whatever its identity (`src/detent_reader/core.cc:540,597-599`) but keeps
for its life a name that leaves the table (`core.cc:591-596`;
`docs/design/client-local-source.md:117`).

1. **Total answer.** For a followed name whose cursor names another cluster, a voter sends a full
   copy of a name it holds live, as today (`src/detent_distribution/session_frames.cc:39-40`), and
   otherwise a full copy of the empty namespace: no records, head {its cluster, a placeholder
   incarnation, position 0}. Today it sends nothing for a name it lacks and `Dropped` for a dropped
   one (`src/detent_authority/frames_export.cc:41-47`). Another cluster's directory cursor restarts
   at 0, as today (`frames_export.cc:53`). A cursor of its own cluster keeps today's answers.
2. **Relays.** A ready rc4 relay answers the same way for a configured name its table holds no
   layout of; a layout it cannot serve gets no frame, as today
   (`src/detent_relay/namespace_relay.cc:156-159,389`). Its table speaks for absence because it
   came from a ready source at a seal that holds every restored name: an rc4 relay serves
   `/history/layouts` and files only once ready (today it serves them before,
   `src/detent_relay/mirror_service.cc:238-249`, so a fresh downstream adopts an empty table and
   turns ready), D6 seals the close, and before its first sync a session gets `source_behind`
   (`mirror_service.cc:223-224`).
3. **Stamp.** A relay's mirror is private to it. An rc4 relay keeps a file beside the table,
   outside the codec `/history/layouts` shares (`src/detent_relay/layout.cc:122-200`), naming the
   cluster the mirror came from. At start a stamp of another cluster makes it discard the mirror
   durably, then write the stamp; a crash between discards again. An unstamped mirror, release 1's,
   is adopted as the configured cluster's, so the procedure removes the mirror of a relay that ran
   release 1 (O2). Release 1 removes the stamp as a leftover
   (`src/detent_relay/mirror.cc:151-157`).
4. **Producers** open the state file their cluster names, as release 1 does
   (`src/detent_agent/producer.cc:156,500`); the old file stays, unused.

The placeholder incarnation is a domain-separated digest of (cluster, name), which no
`derive_incarnation` yields (`src/detent_authority/state.cc:132`) and a relay can compute
(`namespace_relay.cc:316-318`). Position 0 is below every creation, so a later creation is a full
copy of another incarnation, never `Ahead` (`session_frames.cc:37-38`). `check_shape` reads as
accepting it (`session_frames.cc:15-29`), untested: T0's first test decides 0 or 1.

Until a name's first answer a holder answers its last values (O1), as through any outage (D155,
`.campaign/detent/PLAN.md:428`): up to 15.2 s at 100K records and 754 s at 5M for one relay and one
agent (`docs/perf/cold-bootstrap-5m.md:18-20`; one run each, the 5M run on binaries of 2026-10-25;
a fleet rebuilding at once is unmeasured). Then every handle, attached or new, answers the new
group's value, or `missing` and the caller's default for a name the group lacks. One case costs a
default: a name the old group held and the new one creates after the restore is empty until its
source holds it.

Main has the class without a restore (`.campaign/detent/hunt.md`, F21 and F22), and T0 fixes it on
the servers: no agent, reader or producer code changes. Ablations beyond D9's: `replace-at-load`
(I10), `stamp-first` (I8), `mirror-kept` (I6, I8), `layouts-ungated` (I10).

**D9. Every holder of the old group's state.** Rows go by holder: S rows are stored, W rows sent or
held in memory, another process's and another release's included. The model generates its holders
from this table and fails on a row it lacks, a key no row names, a refusal whose mechanism does not
own the row's ablation, or an ablation that does not break its invariants at the row's key. The
parse checks agreement; the sweep by holder (design review, round 4, "What I checked myself") makes
the list complete. Refused by: the answer (D8 1-2), the stamp (D8 3), the file (D8 4), the
procedure (O2), the triple fence (`service.cc:321-327`, `peers.hh:10-18`,
`coordinator.cc:477-478`), the CA (Q5), F, or none.

| # | Holder and state | Where | Model | Refused by | Ablation (invariants) |
| --- | --- | --- | --- | --- | --- |
| S1 | agent store: directory cursor | `store_table.hh:58`, `cursor.hh:28-31` | `agent.directory` | answer: from 0 | directory-continues (I6, I8) |
| S2 | agent store: entry of a name the new group holds | `store_table.hh:26`, `cursor.hh:19-26` | `agent.entry` | answer: a full copy; its incarnation and F also rule out a delta and `Ahead` | cursor-refused (I6, I8) |
| S3 | agent store: entry of a name the new group lacks | `frames_export.cc:41-42` | `agent.lacked` | answer: the empty copy | answer-today (I8) |
| S9 | agent store: entry of a name the new group holds dropped | `frames_export.cc:43-47` | `agent.dropped` | answer: the empty copy, then `Dropped` | cursor-refused (I8) |
| S4 | agent store: slot, generation, ordinal, root, digests, files | `store_table.hh:27-31`, `derived_ids.cc:41-52` | `agent.derived` | answer, with its entry; collected once no handle leases them (`agent_store.cc:588-611`) | answer-today (I8) |
| S5 | agent store: table sequence, profile, `change` words | `store_table.hh:57,59`, `change_file.hh:10-11` | `agent.local` | none: never compared | none |
| S6 | relay mirror: seal (a log index), sequence | `layout.hh:44-50`, `layout.cc:122-130` | `relay.seal` | stamp | no-stamp (I6) |
| S7 | relay mirror: layouts, files, rings | `layout.cc:131-153`, `namespace_relay.cc:146-151` | `relay.entries` | stamp, with the table | no-stamp (I8) |
| S8 | producer: generation, sequence, requests in flight | `producer.cc:108-120` | `producer.state` | file; W1 and F behind it | producer-one-file (I8) |
| W1 | triple in requests, frames, peer messages | `service.cc:321-327` | `wire.triple` | triple fence | no-fence (I1) |
| W2 | CA, certificates, pins | `founding.cc:310-314` | `wire.ca` | CA | old-ca (I1, I6) |
| W3 | `expected_revision` | `state.cc:367` | `wire.revision` | F | revisions-restart (I1) |
| W4 | `expected_namespace`, a name first written later | `state.cc:164,313` | `wire.late` | F, standing | floor-bootstrap-only (I1) |
| W5 | `absent_namespace_revision` | `state.cc:128-131,318` | `wire.absent` | F, standing | absent-zero (I1) |
| W6 | an application's generation | `state.cc:274` | `wire.generation` | F | generations-restart (I1) |
| W7 | group revision in results | `state.cc:380-382` | `wire.group-revision` | none: no request takes it | none |
| W8 | an old voter's term, index, votes, voter id | `peers.hh:10-18` | `voter.consensus` | triple fence, then CA | no-fence (I1) |
| W9 | agent and relay memory: sessions, followed set, rings, readiness | `namespace_sessions.cc:24-45`, `managed_host.cc:328` | `memory.session` | none: a reconfiguration is a restart | none |
| W10 | every open reader handle, at v1.0.0 and rc4: attached generations and their `.lease` locks | `core.cc:591-599`, `agent_store.cc:588-611` | `reader.attached` | answer: the publish in its entry's slot | answer-today (I8, I9), answer-dropped (I8, I9), drop-at-load (I8, I9), store-removed (I6, I9) |
| W11 | a client's release: its code since v1.0.0 is this head's (architecture review, "Read") | `agent_store.cc:507-514`, `core.cc:597-599` | `client.release` | procedure: a relay runs rc4 at its reset (O2); agents, readers and producers need no code | relay-release1 (I8) |

F is a standing rule: an unseen name answers F, its first write takes F + 1, and the group revision
and generations start at F, above every old value; a group never restored has F = 0, and an era's
end answers `exhausted`. W3-W6 ride the new triple, so only F refuses them.

## Contracts

Frozen when rc4 ships: D3's artifact, D5's marker, start-up table and routes, D6-D7's attestation
and receipt, and the relay's stamp. Release 1 reads none of them. F and the restore producer ride
the enabling entry and the image of a restored group only, under magics release 1 refuses
(`state_administrative.cc:63,75`, `state_image.cc:176`); a group never restored writes release 1's
bytes, so X1's rollback stays for it, and a restored group never runs release 1 (O3). No wire
format changes: the empty copy is a frame every client since v1.0.0 applies. Voters gain the
restore credential (Q2); clients gain no key. `docs/design/post-release-compat.md:142,158,167-168`
assumed no replicated command and release 1 unchanged; O2 and O3 reopen that row by its own rule
(`:27-28`).

## Model

`/usr/local/bin/python3 -I docs/design/restore-model.py` checks D9 against itself, then crashes a
run after each primitive, the relays' and the agent's included, recovers seven ways, and crashes
the resume again. Clients run in 32 combinations: the agent at v1.0.0 or rc4, the relays at either
before their reset, four topologies (a listed agent on the voters, through one relay, through two,
an `all` agent) and both orders of the reset and the first ordinary writes; reader handles at both
releases stay open across every crash. Under Q1 (a), Q5 (a), Q6 (a) and O1-O3 nothing fails, and
each of the 41 ablations named here breaks its invariants (I1-I10, in its docstring).

## Gate rows for rc4-restoration

| Criterion | Procedure | Job (level) |
| --- | --- | --- |
| A1 restore under a new epoch | `tests/detent_system/run_restore.py`: seed `mixed.py`, export, found, bootstrap, activate; old-triple requests refused; reset agents at v1.0.0 and rc4, each with a reader handle held open across the reset, converge: `mixed_oracle` checks every value and a lacked name answers `missing`. Negatives: each refusing row of D5 and D9, bad artifacts, a lagging voter, `/open` after the close, a relay left on release 1 | `test_system_restore`, `test_system_restore_negatives` (light) |
| A2 fixed-voter failures | the writer-failover, partition, all-down, no-quorum, `run_writers.py` and snapshot catch-up tests; new: delayed peers (`tests/detent_system/network.py:120`), leader death in bootstrap | `suite`, `test_system_managed_delayed_peers`, `test_system_restore_leader_death` (light) |
| A3 conservation under pressure | `tests/detent_system/run_pressure.py --kind K`, each kind below, then all | `pressure-<kind>`, `pressure-all` (strict, 25 minutes) |
| A4 complete-state recovery | A1-A3 end with the complete-state oracle; `tests/detent_authority/test_restore_power_cut.cc` cuts power after each file event of export, found, marker, attestation, receipt, install and the relay's stamp; RC-4 row 5 of `.campaign/detent/RELEASE_MAP.md` reads ✔ (`grep`) | `suite`, `test_restore_power_cut`, `campaign verify` |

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
| T0 | on main, servers only (F21, F22): D8's total answer at voters and relays, layouts served once ready, the stamp, Q5 (d); tests below | Q4-Q6 |
| T1 | offline runtime in `src/`, artifact writer and validator, `found` | Q1-Q3 |
| T2 | D4-D5, F and D6's seal in the authority | Q2, Q6 |
| T3 | `RestoreBatchCursor`, bootstrap client | T1, T2 |
| T4 | D6-D7, `run_restore.py`, `test_restore_power_cut` | T0, T3 |
| T5 | subcommands and their reference page | T4, Q3 |
| T6-T8 | gate rows A2-A4; refusals name their remedy | T4 |

T0's tests, each with a `--fails-without` at the mutant that reverts its change:

1. `test_namespace_coordinator`: an empty full copy at position 0 from another cluster replaces a
   held entry in its slot, and an open handle answers `missing`.
2. W7's test (`tests/detent_delivery/test_managed_process.sh:184-206`) gains a name the new cluster
   lacks, one it holds empty and a handle open across the reset.
3. A relay discards a mirror stamped for another cluster, again after a crash before the stamp, and
   adopts an unstamped one; ready, it answers a lacked name's cursor with the empty copy; not
   ready, it answers `source_behind` and serves no layouts.

## Limits

1. Commits after the export's cut are lost; unknown outcomes stay unknown.
2. The restore cannot fence the old group; the operator stops it. **Silent:** a client still on the
   old `cluster` and CA serves old data.
3. A reset agent serves the old group's last values until each name's first answer (O1; D8 gives
   the times). It keeps an empty entry for each name the new group lacks, which an `all` agent goes
   on following, until the group creates or drops the name.
4. The reset keeps each agent's namespace list and its credential's grants. A narrower list drops
   the name (`coordinator.cc:190-201,753-755`), which an open handle never follows
   (`client-local-source.md:117`; a hunt row, as for any drop in the new group), and a narrower
   grant refuses every session (`service.cc:506-510`).
5. A relay runs rc4 at its reset, and a mirror release 1 wrote is removed first (O2): a relay left
   on release 1 keeps lacked names behind it. A restored group never runs release 1 (O3).
6. Validation holds the decoded state in memory, up to the 128 MiB state limit.
7. Removing the marker, or copying a whole root with its node key, is a privileged bypass.
8. `found` generates every node key on the restore host.
9. Two local VMs are not three failure domains; no device power loss is qualified.

## Owner questions

O1-O3 are accepted (D283). Q1-Q6 stay the owner's after the review.

**Q1. Does a restore keep `cluster`?** (a) A new `cluster` (D1); this design is written for it. (b)
Keep it, saving one field per client. The total answer and the stamp key on another cluster, so
each needs another key, and the model covers none: its `keep-cluster` (I6, I8) fails.

1. S1: the directory head starts at F, else a reused position hides new names.
2. S3, S9, W10: the total answer keys on a position below F, not on the cluster.
3. S6-S7: the stamp cannot see the change. It records the `ca` digest instead (a CA rotation then
   discards the mirror), or the operator removes every mirror.
4. S2, S8, W8: F and the CA alone refuse them; the agent's frame check (`coordinator.cc:477-478`)
   no longer tells the groups apart, and a CA bundle or Q5 (b) admits an old voter.

Recommend (a).

| Question | Options | Recommend |
| --- | --- | --- |
| Q2 credential | (a) `"restore": true` beside `publish` (`service_options.cc:339`), the job in D5's marker; (b) a restore secrets file; (c) a stanza naming the job, a second copy | (a) |
| Q3 commands | (a) `detent-authority export` and `restore found`, `bootstrap`, `verify`, `activate`, `install`; (b) a `detent-restore` program; (c) `detent restore`, which owns no voter directory | (a) |
| Q4 client reset | (a) D8: changing `cluster` and `ca` authorizes it, and the agent serves its last values meanwhile (O1, accepted); (b) a reset flag per client, the retired `reset_from`; (c) rc4 agents empty every entry of another cluster at load: the default for the whole rebuild, and two behaviours in one fleet; (d) remove the store and restart every application | (a) |
| Q5 CA | (a) new per restore: TLS is a reset relay's only fence, since layouts carry no identity (`src/detent_relay/http_upstream.cc:241-256`); (b) the old CA: nothing fences that relay; (c) a cluster on layouts, a wire change; (d) a relay checks its upstream certificate's cluster (`src/detent_relay/configuration.cc:85`), F22's first path | (a), and (d) in T0 |
| Q6 formats | (a) F and the restore producer in the enabling entry and image of a restored group (`service_runtime.cc:97-99`; O3, accepted), and the relay's stamp file; (b) no stamp: S6-S7 unrefused, every mirror removed by hand; (c) no F: W3-W6 unrefused; (d) restore-only revisions: W4-W5 still need F | (a) |

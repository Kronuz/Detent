# Restoring an authority into a fresh three-voter group

- Status: revision 2, 2026-12-29, for review (lens `design`), folding in the design review's
  F1-F6. Nothing is built. Read at Detent `66a0f143`, consensus `7c51134`, journal `9e507b4` and
  completion `c4d6fabd` (Detent's pins, `cmake/dependencies.json:158-191`). Citations without a
  repository are Detent's.
- Supersedes `docs/RESTORE_ARCHITECTURE.md` (2026-10-16) and implements the restore half of
  `docs/STAGE6_ARCHITECTURE.md` component 3. "What changed" lists every difference.
- Model: `docs/design/restore-model.py` ("Model" below).
- Owner questions: Q1 to Q6. Each has a recommendation; no build step starts before they are ruled.

## Abstract

A restore rebuilds an authority's definitions from one voter's exported committed state into a new
three-voter group with a fresh identity: new `cluster`, `group`, `epoch` and CA. The group starts
quarantined, taking only a restore credential on producer routes. A restore host replays the export
through ordinary bounded transactions and seals the restore session; each voter is then stopped,
compared offline with the export, checkpointed, and attests. One receipt, built from three equal
attestations and written atomically, is the single commit point; a voter serves ordinary
credentials only with that receipt, bound to its own store and checkpoint.

Keeping `cluster` fails on today's code: an agent stored above the new head gets `Ahead` and no
frame (`src/detent_distribution/session_frames.cc:35-38`), and a relay refuses the lower seal
(`src/detent_relay/namespace_relay.cc:263-264`). That corrects `docs/design/post-release-compat.md`.

## Why

RC-4's gate needs a restore under a new epoch (`docs/RELEASE_PLAN.md:18`), and none exists: the
blueprint's `detent-authority-admin` and `admin_runtime` were removed (`CHANGELOG.md:293-295`), and
nothing under `src/` exports, restores or quarantines. Majority loss leaves directories and no
supported way back.

Copying a survivor's directory makes three copies of one store, ballots included. Loading the state image across identities is refused ("foreign
application image", `src/detent_authority/state_image.cc:176`), and each incarnation digests the
identity (`src/detent_authority/state.cc:132-147`). Replay as transactions is the only path.

## Design

```
source voter (stopped)        restore host                         new voters v1..v3
  export ──artifact──▶ found: validate, triple, CA, roots ─▶ bootstrap (txns, seal) ─▶ quarantined
                                                stop ─▶ compare, checkpoint, attest on each host
                       receipt ◀── three equal attestations
                       install ─────────────────────────────────────────────▶ active
```

**D1. A restore founds fresh roots.** `restore found` (Q3) validates the artifact (D3), then draws
the triple as founding does (`src/detent_authority/founding.cc:310`), a CA for the new cluster
(`founding.cc:311`; Q5) and three node certificates under `spiffe://<cluster>/detent/node/`, which
peer admission requires (`founding.cc:313-314`; consensus
`include/consensus/transport/admission.h:49-58`). It publishes each root exclusively
(`founding.cc:316-329`): configuration (the triple, `voters` with `spki_sha256` pins,
`src/detent_authority/service_options.cc:269`, the `restore` stanza) and TLS files, plus the host's
restore credential and client files. It is founding's one-voter `stage()` (`founding.cc:306-331`)
generalized to three. The producer fence refuses another triple
(`src/detent_authority/service.cc:302-308`), as peers do (`src/detent_authority/peers.hh:10-18`).

**D2. Export is offline, from a stopped voter.** `detent-authority export` opens a voter directory
under its owner lock, recovers the committed log with no network, and streams the `ImageEncoder`
(64 KiB chunks, `state_image.cc:121-142`); T1 moves the test-only offline runtime
(`tests/detent_authority/offline_runtime.hh:8-64`) into `src/`. It prints the applied index:
the operator exports from the most advanced survivor, and `restore found` shows the index again.
A live export route loses: restore follows majority loss, when no leader serves.

**D3. The artifact.** Written to a temporary name, synced, linked to its name (`link` never
replaces, `include/completion/io.h:259-261` at `c4d6fabd`), and the directory synced (`:273`):

| Part | Content |
| --- | --- |
| Header | magic `DTRSTR01`, source triple, semantic limits, applied index and term, revision, image length |
| Body | the `DTAIMG04` image (`state_image.cc:36-108`), length-framed chunks of at most 64 KiB |
| Trailer | SHA-256 of every preceding byte |

Validation reads the file once through one descriptor, checks the trailer, and decodes into an owned
`State` under the source triple, bounded by `Limits` (`src/detent_authority/state.hh:41-50`).
Credentials never enter the artifact.

**D4. Bootstrap is ordinary transactions in one sealed session.** A `RestoreBatchCursor` walks the
state per namespace through `namespace_records` (`state.hh:259-261`), never `State::snapshot()`
(`state.hh:300`). Each transaction holds at most 128 operations and 256 KiB (`service.cc:336-337`;
`main.cc:443`), in one producer session with one outstanding command and identical bytes on retry
(`tests/detent_system/writers.py:100-105`). Tombstones are not restored
(`src/detent_authority/state_administrative.cc:159`); a live empty namespace is a set and a delete.
The last entry closes the session (the seal), and the state refuses the restore principal a second
open (a closed producer reopens today, `state.cc:256-268`; T2), so no restore write commits after
the seal. Under Q6 (a) the first entry sets a revision floor. Bootstrap does not resume: an
interrupted job's targets stay quarantined, and a new attempt founds fresh roots.

**D5. Quarantine is bound to the store.** With a `restore` stanza (Q2) and no store, the runtime
writes a marker `restore` into `directory.history` (`src/detent_authority/service_runtime.cc:917-918`):
the job id, then, once the journal exists (`service_runtime.cc:1007-1019`), the store's identity,
each by an atomic replace. Start-up decides by files:

| Marker | Store | Start |
| --- | --- | --- |
| absent | present | ordinary voter, as today |
| absent | absent | with the stanza: marker, store, then quarantined; without it, refused |
| job only | absent | with the stanza, creates the store as above; without it, refused |
| job only | present | records the store's identity (a crash fell between), then as below |
| names a store | absent, or another | refused: a store this voter had is never recreated (its votes would be forgotten) |
| names this store | present | active if its receipt copy is intact and names, for this voter id, this store and a checkpoint at most its own; else quarantined, with or without the stanza |

Quarantined, a voter takes only the restore credential, on `/open`, `/close`, `/transactions`,
`/read` and `/result`, refuses sessions and `/history/*`, and `/health` reports
`"quarantined":true`; active, it refuses the restore credential. Ordinary credentials may be
configured from the start. Stanza-only quarantine loses: removing the stanza activated the group.

**D6. Verification is offline and per voter.** The host waits on each voter's `/health` `applied`
(`service_runtime.cc:838-848`) to reach the leader's `committed`, then stops all three. On each
host, `restore verify` recovers the store offline, compares every definition, override and live
empty namespace, and the seal, with the artifact, writes a consensus checkpoint at the compared
index, then the attestation: job, artifact digest, voter id, storage identity, checkpoint index,
result. The checkpoint makes the compared cut the store's durable base: D5's floor reads its index
from the checkpoint bundle (consensus `include/consensus/checkpoint.h:103`), not a log replay, and a
store rolled back past it stays quarantined. A lagging voter attests unequal; the host restarts the
group quarantined and verifies again. This replaces the blueprint's barrier route.

**D7. One receipt is the commit point.** `restore activate` builds the receipt from three
attestations of one job and digest, distinct storage identities, the configured voter ids, all
equal, with a SHA-256 trailer; it maps each voter id to its store and checkpoint. Stores are drawn
fresh, so a receipt of another job names no store of this one. It writes a temporary name, syncs it, links it to `receipt` and syncs
the directory: the link is the activation, and a torn temporary is never read. `restore install`
writes each voter's copy the same way, renaming over a torn or absent copy. Attestations are
written the same way. Verification and activation rerun while no `receipt` exists; installation
reruns after.

**D8. Clients reset by changing `cluster` and `ca`.** A producer takes the new triple and opens a
fresh session. An agent's configured `cluster` (`src/detent_delivery/configuration.cc:100`) is the
authorization (Q4): its session sends the stored old cluster
(`src/detent_delivery/namespace_session.cc:62-69`), the authority answers a full copy
(`state.cc:152-156`), and new frames pass its check (`src/detent_delivery/coordinator.cc:455-456`).
SDK leases stay readable (`src/detent_local/agent_store.cc:587-611`). A relay's mirror records no
cluster (`src/detent_relay/layout.cc:122-155`) and refuses a lower seal, so it takes a fresh mirror
directory. Layouts carry no identity (`src/detent_relay/http_upstream.cc:241-256`) and are adopted
(`namespace_relay.cc:280`) before the only cluster check, on frames (`:231`): the new CA is a reset
relay's only fence against an old voter it still lists (Q5).

**D9. Every identifier the old group issued is refused.** A client or relay may hold any of
them across the restore. Every row refuses, and each has a model ablation that fails:

| # | Identifier, and who holds it | Renumbered? | A stale value is refused by | Ablation (invariant) |
| --- | --- | --- | --- | --- |
| R1 | triple `cluster`, `group`, `epoch`: every request body, peer message, producer state file name (`src/detent_agent/producer.cc:500`) | drawn fresh (D1) | producer fence (`service.cc:302-308`), peer check (`peers.hh:10-18`), agent frame check (`coordinator.cc:455-456`) | no-fence (I1) |
| R2 | CA and node certificates: every `ca`, every peer pin | new CA (Q5) | TLS | old-ca (I1, I6) |
| R3 | key revision, `expected_revision`: under positions, the namespace position (`state.cc:367`) | restarts at 1 | the floor F (Q6): every position the group issues is above F, and F is above every old value | revisions-restart (I1) |
| R4 | position of a namespace first written after the restore, `expected_namespace` (`state.cc:313`): one dropped before the cut (tombstones are not restored) or created after it | starts at 1 from `Namespace{}` (`state.cc:164`) | the floor as a standing rule: an unseen name's next position is F + 1 | floor-bootstrap-only (I1) |
| R5 | `absent_namespace_revision` of a name the group has not written (`state.cc:318`) | answers 0 (`state.cc:128-131`) | the same rule: an unseen name answers F | absent-zero (I1) |
| R6 | group revision in results (`writers.py:216-240`) | restarts | no request takes it (`service.cc:313-349`); it starts at F, so it only moves forward | revisions-restart (I1) |
| R7 | producer generation, sequence, open nonce and `/result` key: the SDK's state file (`producer.cc:105-120`) | restarts at 1 (`state.cc:274`) | the floor: the last generation starts at F, so no old generation names a session, nor its sequences; under Q1 (a) the state file is per cluster and none is sent | generations-restart (I1) |
| R8 | namespace incarnation in an agent cursor or relay ring (`state.cc:132-147`) | derived from the new context and seed | full copy (`state.cc:157`), relay frame check (`namespace_relay.cc:231`); `Ahead` (`session_frames.cc:38`) needs a stored position above the new head, which F rules out | incarnation-kept (I1) |
| R9 | relay mirror: seal, a log index (`layout_export.cc:44`), layouts and rings, served under the relay's configured cluster (`namespace_relay.cc:189`) | log indexes restart | the mirror table records the cluster it mirrors, and a relay discards a mirror of another (Q6); otherwise a kept mirror serves old data under the new name | mirror-unlabelled (I1, I6) |
| R10 | history file names `seal-<index>/...` (`layout_export.cc:9-14`) | repeat | each file's size and SHA-256 in its layout (`src/detent_relay/mirror.cc:94`); R9's discard | mirror-unlabelled (I1) |
| R11 | consensus term, index and votes of an old voter | restart | peer check and pins (R1, R2) | no-fence (I1) |
| R12 | subscription session id (agent-chosen, `namespace_sessions.cc:24-45`) and agent-local generation ids and leases (`agent_store.cc:580-611`) | not carried | held in one process's memory, or never sent to the authority: no state carries them across | none: no state to ablate |

## Contracts

Frozen when rc4 ships, none read by release 1: D3's artifact, D5's start-up table and quarantine's
route set, D6-D7's attestation and receipt. Voters gain the `restore` stanza and credential (Q2);
producers, agents and relays gain no key.

## Model

`/usr/local/bin/python3 -I docs/design/restore-model.py` runs the 53 primitives of a lag-free run,
a file write being four. It crashes after each, tearing unsynced files and keeping or losing
unsynced names, for every lagging voter and lost acknowledgement, then recovers six ways (one
copies a voter's whole directory over another's); the
documented resume is crashed again at each of its primitives. Every live component is offered every
old-identity request, an old-group revision and an old voter's layouts. Its docstring states I1-I7:
fence, proof, restore credential, once, untouched, liveness after resumes, no store recreated. It
follows Q1 (a), Q5 (a) and Q6 (a). On this commit: 55,337 runs, no failure; each of 21 ablations
fails:

| Ablation (choice removed) | Invariant broken |
| --- | --- |
| no fence on the triple (D1); keep `cluster` (Q1 b) | I1; I1 and I6 (agent `Ahead`) |
| old CA (Q5 b); relay keeps its mirror (D8) | I1 (relay adopts old layouts) and I6; I6 |
| revisions restart (Q6 b) | I1 (an old revision matches: a lost update) |
| stanza-only quarantine; marker after the store; recreate a missing store (D5) | I2; I2; I7 |
| no seal (D4) | I3 (a quorum takes restore writes after a partial install) |
| quorum proof; no checkpoint; checkpoint after the receipt (D6) | I2; I6 (no floor to read); I6 |
| two attestations; receipt unbound; stores not distinct (D7) | I2; I2 and I7 after a copied directory; I7 |
| receipt in place; install in place (D7) | I6 (a torn receipt or copy, never repaired) |
| restore credential when active; sessions in quarantine (D5) | I3; I3 |
| retry with a new sequence (D4); roots before validation (D3) | I4; I5 |

## What changed since the blueprint and STAGE6

| Blueprint or STAGE6 | Now |
| --- | --- |
| `admin backup` in `detent-authority-admin` | that tool is gone; `detent-authority export` and `restore` subcommands (Q3) |
| offline runtime in `admin_runtime` | test-only helper; T1 moves it to `src/` |
| restore-only barrier route on `Node::read()` | dropped: health waits, offline comparison proves (D6) |
| stanza binds quarantine; removing it is a bypass | the store's marker binds it (D5) |
| normal credentials configured after the receipt | present from the start, refused by quarantine |
| agents reset with `reset_from` | key retired (`tests/detent_delivery/test_managed_config.cc:215-221`); `cluster` change (D8) |
| keep or change `cluster` undecided | new `cluster` and CA recommended (Q1, Q5) |
| one completion receipt | three attestations, one atomic receipt, per-voter copies (D7) |
| pins `35d8e2a`, `57e6250`, `b7073bb` | today's pins; consensus's `Worker::found` is unused, each voter creates its store (`service_runtime.cc:1007-1019`) |

## Gate rows for rc4-restoration

| Quest criterion | Procedure | Job (check, level) |
| --- | --- | --- |
| A1 restore under a new epoch | `tests/detent_system/run_restore.py`: seed `mixed.py`, export from the most advanced stopped survivor, found, bootstrap, activate; old-triple producer and peer requests refused; reset agents full-copy and `mixed_oracle` checks every value. Negatives: malformed, truncated and swapped artifacts; premature active start; removed stanza; missing store; lagging voter; restore-token session; restore `/open` after the seal; a reset relay listing an old voter refuses it at TLS; a compare-and-set with an old revision answers `conflict`; a torn receipt temporary is ignored | `test_system_restore`, `test_system_restore_negatives` (light) |
| A2 fixed-voter failures | leader death with pending writes (`test_system_authority_writer_failover`), minority isolation (`test_system_managed_partition`), majority loss (`test_system_managed_all-down`, `_no-quorum`), restart (`run_writers.py`), snapshot catch-up (`test_authority_snapshot_catchup`); new: delayed peers (`PeerMesh` gains delay, `tests/detent_system/network.py:120`) and `run_restore.py --kill-leader txn` (leader death during bootstrap, then the job completes) | `suite`, `test_system_managed_delayed_peers`, `test_system_restore_leader_death` (light) |
| A3 conservation under pressure | the table below, each kind alone, then all at once | `pressure-<kind>`, `pressure-all` (strict, 30 min each) |
| A4 complete-state recovery | every A1-A3 run ends with the complete-state oracle; `tests/detent_authority/test_restore_power_cut.cc` cuts power (`tests/support/power_cut.hh`) after each file event of export, found, marker, attestation, receipt and install, and asserts D5's row and D7's rerun at each; damaged-pack repair (namespace-s3b); every RC-4 row of `.campaign/detent/RELEASE_MAP.md` reads `landed` | `suite`, `test_restore_power_cut`, `campaign verify` (sanitizers, Linux in CI) |

A3's runs (`tests/detent_system/run_pressure.py --kind K`) take a baseline at a settled boundary
with the retained owners (pinned leases) in place, apply one stimulus, remove it, and settle. At each
boundary they check three things, none read from the process under test. Selection: each configured
namespace, read through the SDK, is served complete at a receipted position or refused naming its
bound. Census: the namespaces of an `all:0` session and the store's files (as
`tests/detent_local/test_disk_store.cc:76-77`) equal the producer receipts (`writers.py:216-240`).
Return: RSS, mapping count and descriptor count (`ps`, `vmmap` or `/proc/PID/maps`, `lsof` or
`/proc/PID/fd`), established TCP connections, and a directory walk of each store equal the baseline,
RSS within max(8 MiB, 10%), disk within the named retained debt.

| Kind | Bound | Stimulus | Pass |
| --- | --- | --- | --- |
| heap | agent `heap_bytes` (`configuration.cc:163`) at twice the largest image | one namespace grows past it | its build is refused naming the bound; it keeps its last generation; others advance |
| mapping | agent `mapping_bytes` (`configuration.cc:164-165`) below the selection | readers open every namespace | admission refuses (`src/detent_local/segment_mapping.cc:27`); no partial read |
| disk | agent `disk_bytes`, `disk_entries` | generations past both | compaction keeps under the bound; nothing served is lost |
| session | `subscription_limits.sessions`, `per_principal` (`service_options.cc:176-177`) | N+4 agents open | 4 refused at `/open`; N served |
| connection | `max_clients` (`src/detent_authority/main.cc:132`) | max+16 idle TCP connections | excess refused; writes on open connections continue |
| history | layout `carry_bytes`, `carry_count` and `consensus_limits.log_entries` (`service_options.cc:113-122,216-223`) small | writes past them while a relay and an agent lag | both catch up from packs or a full copy, never a gap |
| pinned-reader | SDK leases held over 8 generations | publish 16 | pinned generations kept as debt, the rest reclaimed; release returns to baseline |

## Build steps

Each lands alone on its own tests; T5 waits for operator-input-doors (`main.cc`, `src/detent_cli/**`).

| Step | What | Files | After |
| --- | --- | --- | --- |
| T1 | offline runtime in `src/`; artifact writer and validator; `found` for three voters | `src/detent_authority/{offline,restore_artifact,founding}.*`, their tests | Q1-Q6 |
| T2 | D5 and D4's rules: stanza, credential kind, marker, start-up table, quarantine routes, sealed session, floor (Q6) | `service_options.cc`, `service.cc`, `service_runtime.cc`, `state.cc`, their tests | Q2, Q6 |
| T3 | D4: `RestoreBatchCursor` and bootstrap client | `src/detent_authority/restore_bootstrap.*`, tests | T1, T2 |
| T4 | D6-D7: verify, checkpoint, attestation, receipt, install; `run_restore.py`; `test_restore_power_cut` | `src/detent_authority/restore_activation.*`, tests | T3 |
| T5 | subcommands and their reference page | `src/detent_authority/main.cc`, docs | T4, operator-input-doors, Q3 |
| T6 | D8 qualification: agent reset, relay fresh mirror, refusals naming the remedy | `tests/detent_system/`, `src/detent_relay/namespace_relay.cc` | T4, Q4, Q5 |
| T7-T9 | gate rows A2, A3, A4 | `tests/detent_system/` | T4 |

## Limits

1. Commits after the export's cut are lost; unknown outcomes stay unknown (`result_unavailable`).
2. The restore cannot fence the old group; the operator stops it. **Silent:** a client still
   configured with the old `cluster` and CA keeps serving old data, correctly by its own rules.
3. Validation holds the decoded state in memory: up to the 128 MiB state limit.
4. Removing the marker file is a privileged bypass; D5 closes the configuration bypass only.
5. `found` generates every node key on the restore host; root i carries its key to host i.
6. Two local VMs are not three failure domains, and no device power loss is qualified here.

## Owner questions

**Q1. Does a restore keep `cluster`?** (a) New `cluster` (D1). (b) Keep it: needs positions above
the old head and an endpoint-only reset, which today stalls agents and blocks relays. Recommend (a).

**Q2. The restore credential and stanza.** (a) A credential field `"restore": true`, beside
`publish` (`service_options.cc:339`), and a stanza `"restore": {"job": HEX, "artifact_sha256": HEX}`,
with D5's marker. (b) A separate restore secrets file. (c) The stanza alone. Recommend (a).

**Q3. The commands.** (a) `detent-authority export`, `restore found`, `restore bootstrap`,
`restore verify`, `restore activate`, `restore install`: the installed program that owns the voter
directory and its lock. (b) A new `detent-restore` program. (c) `detent restore` in the user CLI,
which owns no voter directory. Recommend (a).

**Q4. Agent and relay reset.** (a) Changing `cluster` is the authorization; a relay takes a fresh
mirror directory, and T6 makes its refusal say so. (b) Relays record `cluster` in the mirror and
discard on a change: a storage format change. (c) A reset flag on each client. Recommend (a).

**Q5. The restored group's CA.** Every producer, agent and relay `ca` follows it. (a) A new CA per
restore, as founding draws one per cluster: TLS refuses old voters to every reset client. (b) The
old CA with reissued node certificates: nothing fences a reset relay from an old voter, and the old
CA key may be lost with the majority. (c) Relays check `cluster` on layouts: a wire change. Recommend
(a): clients change `cluster` anyway, and the CA is the relay's only fence.

**Q6. Revisions and namespace positions after a restore.** A producer's `expected_revision` and
`expected_namespace` (`service.cc:333,339-342`) are plain numbers; renumbered from zero, one read in
the old group can equal a new one, and the compare-and-set succeeds against another value: a silent
lost update. (a) The first bootstrap entry sets the group revision and every namespace's first
position to the next era, `((R >> 48) + 1) << 48` for the header's revision R, above anything the
old group issued past the cut; a new entry kind and an image field, under the format rule
(`service_runtime.cc:96-98`). (b) Document that revisions die with the `cluster` change and clients
reread before any compare-and-set. (c) Preserve revisions: a restore-only write that sets them.
Recommend (a): a stale precondition fails closed.

## What review should check

1. D5's table and D7's rerun rules against every crash, torn file and lost name in the model.
2. Whether D4's seal and Q6's floor close the restore credential and stale preconditions.

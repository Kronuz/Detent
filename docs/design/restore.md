# Restoring an authority into a fresh three-voter group

- Status: revision 3, 2026-12-29, for review (lens `design`). Nothing is built. Read at Detent
  `66a0f143`, consensus `7c51134`, journal `9e507b4` and completion `c4d6fabd` (Detent's pins,
  `cmake/dependencies.json:158-191`). Citations without a repository are Detent's.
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

Every identifier of the old group that a client or relay may hold is refused (D9); two rows need
format changes (Q6): a counter floor and the relay mirror's cluster.

## Why

RC-4's gate needs a restore under a new epoch (`docs/RELEASE_PLAN.md:18`), and none exists: the
blueprint's `detent-authority-admin` and `admin_runtime` were removed (`CHANGELOG.md:293-295`), and
nothing under `src/` exports, restores or quarantines. Majority loss leaves directories and no
supported way back.

Copying a survivor's directory makes three copies of one store, ballots included. Loading the
state image across identities is refused ("foreign application image",
`src/detent_authority/state_image.cc:176`), and each incarnation digests the identity
(`src/detent_authority/state.cc:132-147`). Replay as transactions is the only path.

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
`src/detent_authority/service_options.cc:269`), TLS files and D5's marker, plus the host's restore
credential and client files. It is founding's one-voter `stage()` (`founding.cc:306-331`)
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

**D4. Bootstrap is ordinary transactions in one sealed session.** A quarantined leader whose state
is empty first proposes the floor entry (Q6), as a leader proposes the enabling entry today
(`service_runtime.cc:1442-1452`), and admits the restore `/open` only after it applies. The entry
carries F = `((R >> 48) + 1) << 48` for the header's revision R, from the marker, and names the
restore producer. A `RestoreBatchCursor` then walks the state per namespace through
`namespace_records` (`state.hh:259-261`), never `State::snapshot()` (`state.hh:300`). Each
transaction holds at most 128 operations and 256 KiB (`service.cc:336-337`; `main.cc:443`), in one
producer session with one outstanding command and identical bytes on retry
(`tests/detent_system/writers.py:100-105`). Tombstones are not restored
(`src/detent_authority/state_administrative.cc:159`); a live empty namespace is a set and a delete.
The last entry closes the session (the seal), and the state refuses the named producer a second
open (a closed producer reopens today, `state.cc:256-268`; T2), so no restore write commits after
the seal. Bootstrap does not resume: an interrupted job's targets stay quarantined, and a new
attempt founds fresh roots in new voter directories, since the old ones refuse under D5.

**D5. Quarantine is bound to the store.** `found` writes a marker `restore` into each root's
`directory.history` (`src/detent_authority/service_runtime.cc:917-918`), inside the root it
publishes whole: the job, the artifact digest, R, the voter id and a storage identity it draws.
At first start the voter creates its store under that identity (`node.create(id)`,
`service_runtime.cc:1007-1019`), then marks the marker created before its worker runs, written as
the format stamp is (`service_runtime.cc:250-265`: temporary, sync, rename, directory sync). A
voter that has voted therefore has a created marker. Start-up decides by files, the voter id
being the configured `node` (`service_options.cc:257`):

| Marker | Store | Start |
| --- | --- | --- |
| absent | any | ordinary voter, as today: founding's voters, members added later |
| names another voter | any | refused: another voter's data directory |
| names X | another | refused: a swapped journal |
| names X, created | absent | refused: a store this voter had is never recreated (its votes would be forgotten) |
| names X, not created | absent or X | creates X if absent, marks it created, then as below |
| names X, created | X | active if its receipt copy is intact and names, for this voter id, X and a checkpoint at most its own; else quarantined |

Quarantined, a voter takes only the restore credential, on `/open`, `/close`, `/transactions`,
`/read` and `/result`, refuses sessions and `/history/*`, and `/health` reports
`"quarantined":true`; active, it refuses the restore credential. Ordinary credentials may be
configured from the start. The configuration names no restore (Q2): a marker written at first
start would let a target started without its stanza serve as an ordinary voter.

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
fresh, so a receipt of another job names no store of this one. It writes a temporary name, syncs
it, links it to `receipt` and syncs the directory: the link is the activation, and a torn temporary
is never read. `restore install` writes each voter's copy the same way, renaming over a torn or
absent copy. Attestations are written the same way. While no `receipt` exists, activation reruns
on the attestations on disk, which is why each follows its checkpoint (D6), and verification
reruns whole when they are unequal; installation reruns after.

**D8. Clients reset by changing `cluster` and `ca`.** A producer takes the new triple and opens a
fresh session; its state file is per cluster (`src/detent_agent/producer.cc:500`). An agent's
configured `cluster` (`src/detent_delivery/configuration.cc:100`) is the authorization (Q4): its
session sends the stored old cluster (`src/detent_delivery/namespace_session.cc:62-69`), the
authority answers a full copy (`state.cc:157`), and new frames pass its check
(`src/detent_delivery/coordinator.cc:455-456`). SDK leases stay readable
(`src/detent_local/agent_store.cc:587-611`). A relay refuses a lower seal
(`src/detent_relay/namespace_relay.cc:263-264`) and labels its mirror with its configured cluster
(`namespace_relay.cc:189`), so its mirror table records the cluster it mirrors and a relay
configured with another discards the mirror (Q6); a fresh mirror directory does the same.

**D9. Every identifier the old group issued is refused.** A client or relay may hold any of
them; each row refuses, and its ablation fails in the model:

| # | Identifier, and who holds it | Renumbered? | A stale value is refused by | Ablation (invariant) |
| --- | --- | --- | --- | --- |
| R1 | triple `cluster`, `group`, `epoch`: request bodies, peer messages, producer state file names (`producer.cc:500`) | drawn fresh (D1) | producer fence (`service.cc:302-308`), peer check (`peers.hh:10-18`), agent frame check (`coordinator.cc:455-456`) | no-fence (I1) |
| R2 | CA and node certificates: every `ca`, every peer pin | new CA (Q5) | TLS | old-ca (I1, I6) |
| R3 | key revision, `expected_revision`: under positions, the namespace position (`state.cc:367`) | restarts at 1 | the floor F (Q6): every new position is above F, and F above every old value | revisions-restart (I1) |
| R4 | position of a namespace first written after the restore, `expected_namespace` (`state.cc:313`): one dropped before the cut (tombstones are not restored) or created after it | starts at 1 from `Namespace{}` (`state.cc:164`) | the floor as a standing rule: an unseen name's next position is F + 1 | floor-bootstrap-only (I1) |
| R5 | `absent_namespace_revision` of a name the group has not written (`state.cc:318`) | answers 0 (`state.cc:128-131`) | the same rule: an unseen name answers F | absent-zero (I1) |
| R6 | group revision in results (`writers.py:216-240`) | restarts | no request takes it (`service.cc:313-349`); it starts at F, so it only moves forward | revisions-restart (I1) |
| R7 | producer generation, sequence, open nonce, `/result` key: the SDK's state file (`producer.cc:105-120`) | restarts at 1 (`state.cc:274`) | the floor: generations start above F, so no old one names a session or its sequences; under Q1 (a) the file is per cluster, never sent | generations-restart (I1) |
| R8 | namespace incarnation in an agent cursor or relay ring (`state.cc:132-147`) | derived from the new context and seed | full copy (`state.cc:157`), relay frame check (`namespace_relay.cc:231`); `Ahead` (`session_frames.cc:38`) needs a stored position above the new head, which F rules out | incarnation-kept (I1) |
| R9 | relay mirror: seal (a log index, `layout_export.cc:44`), layouts, rings, served under the configured cluster (`namespace_relay.cc:189`) | log indexes restart | the mirror table records its cluster; a relay discards a mirror of another (Q6) | mirror-unlabelled (I1, I6) |
| R10 | history file names `seal-<index>/...` (`layout_export.cc:9-14`) | repeat | each file's size and SHA-256 in its layout (`src/detent_relay/mirror.cc:94`); R9's discard | mirror-unlabelled (I1) |
| R11 | consensus term, index and votes of an old voter | restart | peer check and pins (R1, R2) | no-fence (I1) |
| R12 | subscription session ids (`namespace_sessions.cc:24-45`), agent-local generation ids and leases (`agent_store.cc:580-611`) | not carried | one process's memory, or never sent to the authority | none: no state carries them |

F is a standing rule of the state: an unseen name answers F and its first write takes F + 1; the
group revision and the last generation start at F. A group never restored has F = 0. A group
never issues 2^48 of any counter; the state answers `exhausted` at the era's end, as at `maximum`.

## Contracts

Frozen when rc4 ships, none read by release 1: D3's artifact, D5's marker, start-up table and
quarantine's route set, D6-D7's attestation and receipt, and Q6's floor entry, image field and
mirror-table cluster. Voters gain the restore credential (Q2); producers, agents and relays gain no
key.

## Model

`/usr/local/bin/python3 -I docs/design/restore-model.py` crashes a run after each of its 54
primitives (a file write is four), with and without losing unsynced names, recovers seven ways,
crashes the resume again, and offers every live component every identifier of D9; its docstring
states I1-I7. It follows Q1 (a), Q5 (a) and Q6 (a): 61,369 runs, no failure; each of 29 ablations
fails:

| Ablation (choice removed) | Invariant broken |
| --- | --- |
| D9's eight ablations, R1-R11 | as D9 lists |
| keep `cluster` (Q1 b) | I1 and I6 (a kept relay mirror is not discarded) |
| marker at first start; marker not durable in the root (D5) | I2 (a target started without restore configuration serves); I2 |
| store unnamed until created; no voter id; no store-mismatch row; recreate a missing store (D5) | I7 (swapped journal); I7 (copied directory); I7 (swap); I7 |
| no seal (D4) | I3 (a quorum takes restore writes after a partial install) |
| quorum proof; no checkpoint; checkpoint after the attestation; after the receipt (D6) | I2; I6 (no floor to read); I6; I6 |
| two attestations; receipt unbound; stores not distinct (D7) | I2 and I6; I2; I2 after a copied directory |
| receipt in place; install in place (D7) | I6 (a torn receipt or copy, never repaired) |
| restore credential when active; sessions in quarantine (D5) | I3; I3 |
| retry with a new sequence (D4); roots before validation (D3) | I4; I5 |

## What changed since the blueprint and STAGE6

| Blueprint or STAGE6 | Now |
| --- | --- |
| `admin backup` in `detent-authority-admin` | that tool is gone; `detent-authority export` and `restore` subcommands (Q3) |
| offline runtime in `admin_runtime` | test-only helper; T1 moves it to `src/` |
| restore-only barrier route on `Node::read()` | dropped: health waits, offline comparison proves (D6) |
| stanza binds quarantine; removing it is a bypass | the marker `found` writes binds it; no stanza (D5) |
| agents reset with `reset_from` | key retired (`tests/detent_delivery/test_managed_config.cc:215-221`); `cluster` change (D8) |
| revisions and relay mirrors not addressed | D9: the floor and the mirror's cluster (Q6) |
| pins `35d8e2a`, `57e6250`, `b7073bb` | today's pins; consensus's `Worker::found` is unused, each voter creates its store (`service_runtime.cc:1007-1019`) |

## Gate rows for rc4-restoration

| Quest criterion | Procedure | Job (check, level) |
| --- | --- | --- |
| A1 restore under a new epoch | `tests/detent_system/run_restore.py`: seed `mixed.py`, export from the most advanced stopped survivor, found, bootstrap, activate; old-triple producer and peer requests refused; reset agents full-copy and `mixed_oracle` checks every value. Negatives: one per refusing row of D5's and D9's tables; malformed, truncated and swapped artifacts; premature active start; lagging voter; restore-token session; restore `/open` after the seal; a torn receipt temporary is ignored | `test_system_restore`, `test_system_restore_negatives` (light) |
| A2 fixed-voter failures | leader death with pending writes (`test_system_authority_writer_failover`), minority isolation (`test_system_managed_partition`), majority loss (`test_system_managed_all-down`, `_no-quorum`), restart (`run_writers.py`), snapshot catch-up (`test_authority_snapshot_catchup`); new: delayed peers (`PeerMesh` gains delay, `tests/detent_system/network.py:120`) and `run_restore.py --kill-leader txn` (leader death during bootstrap, then the job completes) | `suite`, `test_system_managed_delayed_peers`, `test_system_restore_leader_death` (light) |
| A3 conservation under pressure | the table below, each kind alone, then all at once | `pressure-<kind>`, `pressure-all` (strict, 25 minutes each, under the 30-minute cap) |
| A4 complete-state recovery | every A1-A3 run ends with the complete-state oracle; `tests/detent_authority/test_restore_power_cut.cc` cuts power (`tests/support/power_cut.hh`) after each file event of export, found, marker update, attestation, receipt and install, and asserts D5's row and D7's rerun at each; damaged-pack repair (namespace-s3b); RC-4 row 5 of `.campaign/detent/RELEASE_MAP.md` reads ✔, checked by `grep` in the job. Row 7 (membership change by export/import) is outside this design and needs its own quest | `suite`, `test_restore_power_cut`, `campaign verify` (sanitizers, Linux in CI) |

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
| T1 | offline runtime in `src/`; artifact writer and validator; `found` for three voters, with markers | `src/detent_authority/{offline,restore_artifact,founding}.*`, their tests | Q1-Q6 |
| T2 | D4, D5 and D9's rules: credential kind, marker, start-up table, quarantine routes, sealed session, floor entry and standing rule | `service_options.cc`, `service.cc`, `service_runtime.cc`, `state*.cc`, their tests | Q2, Q6 |
| T3 | D4: `RestoreBatchCursor` and bootstrap client | `src/detent_authority/restore_bootstrap.*`, tests | T1, T2 |
| T4 | D6-D7: verify, checkpoint, attestation, receipt, install; `run_restore.py`; `test_restore_power_cut` | `src/detent_authority/restore_activation.*`, tests | T3 |
| T5 | subcommands and their reference page | `src/detent_authority/main.cc`, docs | T4, operator-input-doors, Q3 |
| T6 | D8 and R9: the mirror table's cluster, agent reset, refusals naming the remedy | `src/detent_relay/{layout,namespace_relay}.cc`, `tests/detent_system/` | T4, Q4-Q6 |
| T7-T9 | gate rows A2, A3, A4 | `tests/detent_system/` | T4 |

## Limits

1. Commits after the export's cut are lost; unknown outcomes stay unknown (`result_unavailable`).
2. The restore cannot fence the old group; the operator stops it. **Silent:** a client still
   configured with the old `cluster` and CA keeps serving old data, correctly by its own rules.
3. Validation holds the decoded state in memory: up to the 128 MiB state limit.
4. Removing the marker file, or copying a whole root with its configuration and node key, is a
   privileged bypass; D5 refuses copied data directories and swapped journals only.
5. `found` generates every node key on the restore host; root i carries its key to host i.
6. Two local VMs are not three failure domains, and no device power loss is qualified here.

## Owner questions

**Q1. Does a restore keep `cluster`?** (a) New `cluster` (D1). (b) Keep it. Under Q5 (a) and Q6
(a) the model passes with (b) once every relay takes a fresh directory: the floor keeps agents out
of `Ahead`, and TLS refuses old voters. (b) saves one configuration field per client and gives up:
1. R9's discard: a mirror records only the relay's configured cluster, so the fresh directory
   becomes an unenforced step (the model's keep-cluster fails there, I1 and I6), or layouts carry
   the group, a wire change.
2. A second fence for agents: only the CA remains, so a CA bundle or Q5 (b) admits an old voter,
   and Q5 (d) cannot tell old voters from new.
3. Fresh producer state: the per-cluster state file is reused (R7), refused by the floor alone.

Recommend (a).

**Q2. The restore credential.** (a) A credential field `"restore": true`, beside `publish`
(`service_options.cc:339`), and D5's marker, written by `found`, holding the job, the artifact
digest, R and the voter id; no configuration stanza, since it would hold nothing the marker does
not. (b) A separate restore secrets file. (c) A stanza that also names the job: a second copy that
can disagree with the marker. Recommend (a).

**Q3. The commands.** (a) `detent-authority export`, `restore found`, `restore bootstrap`,
`restore verify`, `restore activate`, `restore install`: the installed program that owns the voter
directory and its lock. (b) A new `detent-restore` program. (c) `detent restore` in the user CLI,
which owns no voter directory. Recommend (a).

**Q4. Agent and relay reset.** (a) Changing `cluster` is the authorization; a relay discards a
mirror of another cluster (Q6), and T6 makes each refusal name its remedy. (b) A reset flag on each
client. Recommend (a).

**Q5. The restored group's CA.** Every producer, agent and relay `ca` follows it. (a) A new CA per
restore, as founding draws one per cluster: TLS refuses old voters to every reset client. It is a
reset relay's only fence against an old voter it still lists: layouts carry no identity
(`src/detent_relay/http_upstream.cc:241-256`) and are adopted (`namespace_relay.cc:280`) before the
only cluster check, on frames (`:231`). (b) The old CA with reissued node certificates: nothing
fences that relay, and the old CA key may be lost with the majority. (c) Relays check `cluster` on
layouts: a wire change. (d) A relay checks the upstream certificate's SPIFFE URI against its
configured `cluster` (`src/detent_relay/configuration.cc:85`, `founding.cc:313-314`): no wire
change, works with the old CA, and closes the identity-free layouts path, a gap on main too.
Recommend (a), and (d) as a hunt for main's gap.

**Q6. Identifiers after a restore (D9).** On today's code R3-R7 restart and R9 is kept: a stale
compare-and-set succeeds against another value, or a relay serves old data under the new cluster.
(a) Two format changes: the floor entry and an image field (`service_runtime.cc:96-98`), and the
cluster in the relay mirror table (`src/detent_relay/layout.cc:122-155`). (b) The floor only:
relays take a fresh directory by procedure, and R9 does not refuse. (c) No floor: clients reread
before any compare-and-set, and R3-R7 do not refuse. (d) Preserve revisions by a restore-only
write; R4 and R5 still need the standing rule. Recommend (a): every row of D9 refuses.

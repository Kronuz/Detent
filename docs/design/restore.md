# Restoring an authority into a fresh three-voter group

- Status: revision 1, 2026-12-29, for review (lens `design`). Nothing is built. Read at Detent
  `66a0f143`, consensus `7c51134`, journal `9e507b4` and completion `c4d6fabd` (Detent's pins,
  `cmake/dependencies.json:158-191`). Citations without a repository are Detent's.
- Supersedes `docs/RESTORE_ARCHITECTURE.md` (2026-10-16) and implements the restore half of
  `docs/STAGE6_ARCHITECTURE.md` component 3. "What changed" lists every difference.
- Model: `docs/design/restore-model.py` ("Model" below).
- Owner questions: Q1 to Q4. Each has a recommendation; no build step starts before they are ruled.

## Abstract

A restore rebuilds an authority's definitions from one voter's exported committed state into a new
three-voter group with a fresh identity: new `cluster`, `group` and `epoch`. The new group starts
quarantined: it accepts only a restore credential, on producer routes only. A restore host replays
the export through ordinary bounded transactions, then each voter is stopped, recovered offline,
compared with the export and checkpointed, and writes an attestation. One receipt, written only
from three equal attestations, is the activation's single commit point; a voter serves ordinary
credentials only with that receipt, bound to its own store.

The recommendation for Q1 is a new `cluster`. Keeping it does not work on today's code: an agent
whose stored position is above the new group's head gets `Ahead` and no frame, silently idle
(`src/detent_distribution/session_frames.cc:35-38`), and a relay refuses the lower seal forever
(`src/detent_relay/namespace_relay.cc:263-264`). That corrects `docs/design/post-release-compat.md`
(rc4), which assumed agents reset as soon as they are re-pointed.

## Why

RC-4's gate needs a restore under a new epoch (`docs/RELEASE_PLAN.md:18`), and none exists: the
blueprint's `detent-authority-admin` and `admin_runtime` were removed (`CHANGELOG.md:293-295`), and
no code path exports, restores or quarantines (no hits for `backup`, `quarantine` or `admin_runtime`
under `src/`). Majority loss today leaves an operator with directories and no supported way back.

## Why not copy the directories or load the image

**Copying a surviving voter's directory** carries its consensus hard state, storage identity and
ballots into the new group; three copies of one store are one failure domain with three names.
**Loading the state image** is impossible across identities: the decoder refuses any other context
("foreign application image", `src/detent_authority/state_image.cc:176`), and every namespace's
incarnation digests that context (`src/detent_authority/state.cc:132-147`). Replaying definitions
as transactions is the only path that gives each voter its own durable state and the new identity.

## Design

```
source voter (stopped)            restore host                       new voters v1..v3
  export ──artifact──▶ validate ─▶ found roots ─▶ bootstrap (txns) ─▶ quarantined
                                                    stop ─▶ verify on each host ─▶ attestation
                                   receipt ◀── three equal attestations
                                   install ──────────────────────────▶ active
```

**D1. A restore takes a fresh identity triple.** `cluster`, `group` and `epoch` are each a fresh
`transport::fresh_identity()`, as founding draws them (`src/detent_authority/founding.cc:310`). The
producer fence refuses any request whose triple differs (`src/detent_authority/service.cc:302-308`),
and peers bind the same triple (`src/detent_authority/peers.hh:10-18`), so old voters cannot join.
Alternative (Q1 b): keep `cluster`; loses for the two reasons in the abstract.

**D2. Export is offline, from a stopped voter.** `detent-authority export` (Q3) opens a voter's
directory under its owner lock, recovers the committed log with no election and no network, and
streams the `ImageEncoder` (64 KiB chunks, `state_image.cc:121-142`). The offline runtime exists
only as a test helper (`tests/detent_authority/offline_runtime.hh:8-64`); T1 moves it into `src/`.
The export is one voter's durable committed cut and can lag the lost group's last commit.
A live export route loses: restore follows majority loss, when no leader serves.

**D3. The artifact.** One file, written with `create_exclusive`, `write_at`, `sync` and
`sync_directory` from completion (`include/completion/io.h:99-101,257,273` at `c4d6fabd`):

| Part | Content |
| --- | --- |
| Header | magic `DTRSTR01`, source triple, semantic limits, applied index and term, revision, image length |
| Body | the `DTAIMG04` image (`state_image.cc:36-108`), length-framed chunks of at most 64 KiB |
| Trailer | SHA-256 of every preceding byte |

The image has no checksum of its own; the trailer supplies it. Validation reads the file once
through one held descriptor, checks the trailer, and decodes into an owned `State` under the source
triple, bounded by `Limits` (128 MiB state, 256 MiB image; `src/detent_authority/state.hh:41-50`),
before any target root exists. Credentials never enter the artifact.

**D4. Bootstrap is ordinary transactions.** A `RestoreBatchCursor` walks the validated state per
namespace through `namespace_records` (`state.hh:259-261`), never `State::snapshot()`, which
materializes every knob (`state.hh:300`). Each transaction holds one namespace's next records, at
most 128 operations and 256 KiB (`service.cc:336-337`; `main.cc:443`). One producer session, one
outstanding command, identical bytes on retry across leader changes, as the writers fixture does
(`tests/detent_system/writers.py:100-105`). A conflict or capacity refusal fails the job. Revisions,
positions, producer sessions and receipts are the new group's; tombstones (`live=false`,
`src/detent_authority/state_administrative.cc:159`) are history and are not restored. A live
namespace with no records, which a write makes live (`state.cc:170-175`), is recreated by two
transactions, a set and a delete of one key; T3 tests it. Bootstrap does not resume: an
interrupted job leaves its targets quarantined, and a new attempt takes fresh roots.

**D5. Quarantine is bound to the store, not only to configuration.** On a voter whose
configuration has a `restore` stanza (Q2) and no store yet, the runtime writes a durable marker
`restore` into `directory.history`, where the format stamp lives
(`src/detent_authority/service_runtime.cc:99-101,917-918`): the job id first, then, once the
journal exists (`service_runtime.cc:1007-1019`), the store's identity, each by an atomic replace.
Start-up then decides by files:

| Marker | Store | Start |
| --- | --- | --- |
| absent | present | ordinary voter, as today |
| absent | absent | with the stanza: marker, store, then quarantined; without it, refused |
| job only | absent | with the stanza, creates the store as above; without it, refused |
| job only | present | records the store's identity (a crash fell between), then as below |
| names a store | absent, or another | refused: a store this voter had is never recreated (its votes would be forgotten) |
| names this store | present | active if the receipt names this store and its recovered applied index is at least the attested one; else quarantined, with or without the stanza |

Quarantined, the voter accepts only the restore credential, on `/open`, `/close`, `/transactions`,
`/read` and `/result`; it refuses every other credential, every distribution session and
`/history/*` route, and `/health` reports `"quarantined":true`. Active, it refuses the restore
credential. Ordinary credentials may sit in the secrets file from the start: quarantine refuses
them. The blueprint's stanza-only policy loses: removing the stanza activated an unproven group, a
bypass it conceded.

**D6. Verification is offline and per voter.** After bootstrap the host waits on each voter's
`/health` `applied` (`service_runtime.cc:838-848`) to reach the leader's `committed`, then stops all
three. On each voter's host, `detent-authority restore verify` recovers the store offline, compares
every definition, override and live empty namespace with the artifact, checkpoints, and writes an
attestation: job, artifact digest, voter id, storage identity, recovered applied index, checkpoint
index, and the comparison's result. A lagging voter attests unequal; the host restarts the group
quarantined, waits and verifies again. This replaces the blueprint's restore-only barrier route:
health guides the wait, the offline comparison is the proof, and no new route is needed.

**D7. One receipt is the commit point.** `restore activate` writes the receipt only from three
attestations of one job and digest, distinct storage identities, the configured voter ids, and all
equal. It writes it exclusively into the job directory and syncs; that write is the activation.
`restore install` copies the same bytes into each voter's `directory.history`, and D5's last row
reads them. Installation is idempotent and rerunnable after a crash; verification and
activation are rerunnable while no receipt exists.

**D8. Clients reset by changing `cluster`.** A producer is reconfigured with the new triple and
opens a fresh session. An agent's configured `cluster` (`src/detent_delivery/configuration.cc:100`)
is the authorization (Q4): with the new value, its session still sends the stored old cluster
(`src/detent_delivery/namespace_session.cc:62-69`), the authority answers a full copy for another
cluster (`state.cc:152-156`), and frames of the new cluster pass the agent's check
(`src/detent_delivery/coordinator.cc:455-456`). An agent not reconfigured refuses every new frame,
fatally. Existing SDK leases stay readable (`src/detent_local/agent_store.cc:587-611`). A relay's
mirror records no cluster (`src/detent_relay/layout.cc:122-155`) and refuses a lower seal, so a
relay resets with a fresh mirror directory and the new `cluster`.

## Contracts

Frozen when rc4 ships, none read by release 1: D3's artifact layout, D5's start-up table and
quarantine's route set, and D6-D7's attestation and receipt fields. Configuration grows on voters
only, optional under X1 (the `restore` stanza and credential, Q2); producers, agents and relays
gain no key.

## Model

`/usr/local/bin/python3 -I docs/design/restore-model.py` runs the 28 primitives of a lag-free run
(the export validation, three roots, three first starts of three primitives each, three bootstrap
transactions, stop, three verifications, the receipt, three installs, three active starts, the
client reset), plus a retry for each lost acknowledgement. It crashes after each, under every
choice of lagging voter (4) and lost acknowledgement (4), then recovers five ways: restart with
the stanza, restart without it, resume, wipe one voter's journal, roll one voter's store back.
At every state every live component receives old- and new-identity producer requests with both
credentials, a session, an old peer message and old frames. Seven invariants: I1 nothing of the
old identity accepted, I2 ordinary credentials only on a proven active voter, I3 the restore
credential only in quarantine and no session there, I4 each transaction once, I5 a refused
artifact leaves no root, I6 the run ends active with clients on the new group, I7 no store
recreated. On this commit: 2,637 runs, no failure. Each of 13 ablations fails, as it must:

| Ablation (choice removed) | Invariant broken |
| --- | --- |
| no fence on the identity triple (D1) | I1 |
| keep `cluster` (Q1 b) | I1 (agent takes old frames), I6 (agent `Ahead`, idle) |
| quarantine from the stanza alone (D5) | I2, after the stanza is removed |
| marker written after the store (D5) | I2, a crash between leaves an ordinary voter |
| recreate a missing store (D5) | I7 |
| quorum read instead of per-voter comparison (D6) | I2, a lagging voter activates incomplete |
| receipt from two attestations (D7) | I2 |
| receipt bound to neither store nor floor (D7) | I2, after a rollback |
| active voter takes the restore credential | I3 |
| quarantined voter serves sessions | I3 |
| retry with a new sequence (D4) | I4 |
| roots created before validation (D3) | I5 |
| relay keeps its mirror (D8) | I6 |

## What changed since the blueprint and STAGE6

| Blueprint or STAGE6 | Now |
| --- | --- |
| `admin backup` in `detent-authority-admin` | that tool is gone; `detent-authority export` and `restore` subcommands (Q3) |
| offline runtime in `admin_runtime` | test-only helper; T1 moves it to `src/` |
| restore-only barrier route on `Node::read()` | dropped: health waits, offline comparison proves (D6) |
| stanza binds quarantine; removing it is a bypass | the store's marker binds it (D5) |
| normal credentials configured after the receipt | present from the start, refused by quarantine |
| agents reset with `reset_from` | key retired (`tests/detent_delivery/test_managed_config.cc:215-221`); `cluster` change (D8) |
| keep or change `cluster` undecided | new `cluster` recommended (Q1) |
| one completion receipt | three attestations, one receipt, per-voter copies (D7) |
| pins `35d8e2a`, `57e6250`, `b7073bb` | today's pins; consensus's `Worker::found` is unused, each voter creates its store as today (`service_runtime.cc:1007-1019`) |
| host layout (detent-on-drivers) | not built; files go in `directory.history` and move with the voter directory |

## Gate rows for rc4-restoration

| Quest criterion | Procedure | Job (check name, level) |
| --- | --- | --- |
| A1 restore under a new epoch | `tests/detent_system/run_restore.py`: seed the mixed corpus (`mixed.py`), export from a stopped follower, restore into three fresh roots, activate; old-triple producer and peer requests refused; reset agents full-copy and `mixed_oracle` checks every value; negatives: malformed, truncated and swapped artifacts, premature active start, removed stanza, missing store, lagging voter, restore-token session, restart after post-activation writes | `test_system_restore`, `test_system_restore_negatives` (`restore`, light) |
| A2 fixed-voter failures | leader death with pending writes (`test_system_authority_writer_failover`), minority isolation (`test_system_managed_partition`), majority loss (`test_system_managed_all-down`, `_no-quorum`), restart (`run_writers.py`), nonempty snapshot catch-up (`test_authority_snapshot_catchup`); new: delayed peers (`PeerMesh` gains delay, `network.py:103`) and leader death during bootstrap | `suite` plus `test_system_managed_delayed_peers` (light) |
| A3 conservation under pressure | `run_pressure.py --kind` heap, mapping, disk, session, connection, history, pinned-reader, then `all`; at settled boundaries an independent census enumerates namespaces through an `all:0` session and the store's files (as `tests/detent_local/test_disk_store.cc:76-77`), compares them with producer receipts (`writers.py:216-240`) and returns to the recorded baseline (`run_writers.drained`) | `pressure-<kind>`, `pressure-all` (strict, 30 min each) |
| A4 complete-state recovery | every A1-A3 run ends with the complete-state oracle; a power cut (`tests/support/power_cut.hh`) at every restore file write; damaged-pack repair (namespace-s3b); no open release-blocking row in `.campaign/detent/RELEASE_MAP.md` | `suite`, `campaign verify` (sanitizers, Linux in CI) |

## Build steps

Each lands alone on its own tests; T5 waits for operator-input-doors (it holds `main.cc` and
`src/detent_cli/**`).

| Step | What | Files | After |
| --- | --- | --- | --- |
| T1 | offline runtime in `src/`; artifact writer and validator | `src/detent_authority/{offline,restore_artifact}.*`, `tests/detent_authority/test_restore_artifact.cc` | Q1-Q4 |
| T2 | D5: stanza, credential kind, marker, start-up table, quarantine routes | `service_options.cc`, `service.cc`, `service_runtime.cc`, their tests | Q2 |
| T3 | D4: `RestoreBatchCursor` and bootstrap client | `src/detent_authority/restore_bootstrap.*`, tests | T1, T2 |
| T4 | D6-D7: verify, attestation, receipt, install; `run_restore.py` | `src/detent_authority/restore_activation.*`, `tests/detent_system/run_restore.py` | T3 |
| T5 | subcommands and their reference page | `src/detent_authority/main.cc`, docs | T4, operator-input-doors, Q3 |
| T6 | D8 qualification: agent cluster change, relay fresh mirror, its refusal naming the remedy | `tests/detent_system/`, `src/detent_relay/namespace_relay.cc` | T4, Q4 |
| T7-T9 | gate rows A2, A3, A4 | `tests/detent_system/` | T4 |

## Limits

1. Commits after the export's cut are lost, and producers' unknown outcomes from the lost group
   stay unknown (`result_unavailable`). The gate checks receipts only up to the cut.
2. The restore cannot fence the old group itself. If its voters still run, its own clients keep
   using it; D1 fences only what talks to the new group. The operator must stop them. **Silent:**
   a relay or agent still configured with the old `cluster` and pointed at a surviving old voter
   keeps serving old data, correctly by its own rules.
3. Validation holds the decoded state in memory: up to the 128 MiB state limit, plus bounded buffers.
4. Removing the marker file from `directory.history` is still a privileged bypass; D5 closes the
   configuration bypass, not file-level tampering by the voter's own account.
5. Two local VMs are not three failure domains, and no device power loss is qualified here.

## Owner questions

**Q1. Does a restore keep `cluster`?** (a) New `cluster` (D1). (b) Keep it: needs positions that
continue above the old head and an endpoint-only reset, which today stalls agents silently and
blocks relays. Recommend (a).

**Q2. The restore credential and stanza.** (a) A credential field `"restore": true`, beside
`publish` (`src/detent_authority/service_options.cc:339`), and a voter stanza
`"restore": {"job": HEX, "artifact_sha256": HEX}`, with D5's marker. (b) A separate restore secrets
file. (c) The stanza alone, as the blueprint. Recommend (a): one credential shape, and the marker
closes (c)'s bypass.

**Q3. The commands.** (a) `detent-authority export`, `restore verify`, `restore activate`,
`restore install`, plus the bootstrap driver `restore bootstrap`: one installed program that already
owns the voter directory and its lock. (b) A new `detent-restore` program. (c) `detent restore` in
the user CLI, which owns no voter directory. Recommend (a).

**Q4. Agent and relay reset.** (a) Changing `cluster` is the authorization; agents take full copies
by themselves; a relay needs a fresh mirror directory, and T6 makes its refusal say so. (b) Relays
record `cluster` in the mirror table and discard on a change: a relay storage format change. (c)
An explicit reset flag on each client. Recommend (a): no client code, no format change.

## What review should check

1. D5's start-up table against every crash and recovery in the model.
2. Whether D6's offline comparison may replace the barrier route.

> Status: CURRENT (2026-11-03) Reference for Detent's runtime actors, checked against the source on `main`.

# Detent's actors

Five actors move a knob change from the service that writes it to the process that reads it: the **producer**, the **authority**, the optional **relay**, the **agent** and the **client**. This page says what each one does, how it talks and stores data, when it acts, and where it runs.

![Producer, authority, relay, agent and client](diagrams/actors-overview.png)

Detent delivers knobs through the managed topology: producer, authority, relay, agent and client, as drawn above. The [production operating contract](PRODUCTION_CONTRACT.md) targets it: one regional authority of three voters, durable relays and one agent per host.

## Terms

Each role has one name in this page, and the names match the code.

| Term | Means | Binary |
| --- | --- | --- |
| Producer | A service that writes knob changes to the authority | Yours; any HTTPS client |
| Authority | The replicated source of truth, made of voters | `detent-authority --config` |
| Voter | One member of the authority, on its own machine and disk | `detent-authority --config` |
| Relay | Optional fan-out between the authority and agents | `detent-relay` |
| Agent | The per-host process that writes local generations | `detent-agent` |
| Client | An application process reading knobs in memory | Your app, through `detent::Reader` or a binding |

A **generation** is one immutable, complete copy of the knob state on disk. An agent or relay *publishes* a generation by writing it and then atomically replacing a small descriptor file named `selected`. "Daemon" names no role: voters, relays and agents are all daemons. The configuration keys `publisher_tls`, `publisher_bind` and `publisher_name` belong to the authority's producer listener, and `publisher_user` names the account trusted to publish generations; neither is a separate actor.

## Where each actor runs

![Where each actor runs and keeps its state](diagrams/actors-where.png)

| Actor | Runs on | Binary | CMake option | Configuration | Durable state | Source |
| --- | --- | --- | --- | --- | --- | --- |
| Producer | Anywhere that reaches the authority | Yours | None | Yours | Its unacknowledged requests | None |
| Authority | Three machines, one voter each | `detent-authority` | `DETENT_BUILD_AUTHORITY=ON` (the default) | `detent-authority.json` and its private secrets file | The `directory` named in `detent-authority.json` | `src/detent_authority/`, `src/detent_authority/main.cc` |
| Relay | Between the authority and agent hosts | `detent-relay` | `DETENT_BUILD_RELAY=ON` | `detent-relay.json` | One directory per bundle | `src/detent_relay/` |
| Agent | Every application host | `detent-agent` | Always built; managed delivery needs `DETENT_BUILD_MANAGED_AGENT=ON` | `detent-agent.json` (public), `managed.json` (private) | `generation_dir` | `src/detent_agent/`, `src/detent_delivery/`, `src/detent_local/` |
| Client | Every application host, beside the agent | Your app; `detent` for `detent get` | Always built | The store directory and publisher uid in code; `detent-agent.json` for `detent get` | None | `src/detent_reader/`, `src/detent_local/` |

## Producer

**What.** A producer writes knob changes. Detent ships no producer binary: it is your service, a deployment tool or `curl`, holding a bearer token from the authority's secrets file (`credentials`).

**How.** Every request is an HTTPS `POST` with `Authorization: Bearer TOKEN` and the authority identity (`cluster`, `group`, `epoch`) in its JSON body. The producer opens a session with `POST /v2/open`, writes with `POST /v2/transactions` and ends with `POST /v2/close`. A transaction changes keys in one namespace atomically; it carries the session `generation`, a contiguous `sequence` and its `operations`. `POST /v2/read` and `POST /v2/result` give quorum reads and look up a past outcome. A credential with `"publish": false` gets `403` from the three write endpoints. The [authority API](../site/src/content/docs/reference/http-api/authority.md) lists the fields.

**What it stores.** The authority keeps the last 256 results of a session, so the producer keeps the exact request until it learns the outcome. On an unknown outcome it retries with the same generation, sequence and contents; a new sequence can apply the change twice.

**When.** It opens a session before its first write and reopens one after a restart. Each open fences the previous generation of that producer.

**Where.** Anywhere with network access to the authority's producer listener, port `8317` unless `--port` says otherwise. A listener on a non-loopback address requires `publisher_tls`.

## Authority

**What.** The authority is the source of truth. It orders transactions, assigns revisions, keeps the state durable on a majority of voters, and serves snapshots and deltas to relays and agents.

**How.** One `detent-authority --config detent-authority.json` process per voter. Each voter has two listeners:

1. The producer listener, on `publisher_bind` (loopback by default) and `--port` (8317 by default). It serves `/v2/open`, `/v2/close`, `/v2/transactions`, `/v2/read`, `/v2/result`, `POST /v2/distribution` (one-shot poll), `POST /v2/distribution/session/open`, `/next` and `/close` (long-poll subscription), and `GET /v1/health`.
2. The peer listener, on this voter's `host` and `port` from the `voters` list. Voters replicate over mutually authenticated TLS (`peer_tls`), and each voter pins every peer's certificate by its SHA-256 fingerprint.

The configuration either omits `voters` (a single voter, for development) or lists a fixed, odd set of 3, 5 or 7 voters with `node` naming the local one. Membership does not change in place. Only the leader commits: it groups up to 64 producers' transactions per log entry, waits up to 5 ms to fill a group, and answers a producer once a majority has the entry on disk and the leader has applied it. Followers do not forward producer requests.

**What it stores.** The `directory` from `detent-authority.json`, resolved relative to that file, holds a `manifest`, the journal and checkpoints. The authority creates the directory; its parent must exist. `detent-authority.json` and the `secrets` file it names, which holds the producer credentials, take the owner and mode [file permissions](../site/src/content/docs/reference/configuration.md#file-permissions) gives them.

**When.**

1. First start, empty directory: there is no `manifest`, so the voter creates a new store.
2. Restart: the `manifest` exists, so the voter recovers the journal and checkpoint, replays every committed entry, and only then admits requests.
3. Steady state: the leader commits groups of transactions; checkpoints start once the retained log reaches half its configured limits, and old journal segments go after a checkpoint is published.
4. A voter that falls behind catches up from the leader's log, or from a snapshot when the log has been compacted.

**Where.** The authority tier: one machine per voter, each with its own disk. `DETENT_BUILD_AUTHORITY` (on by default) builds `detent-authority`. `detent-authority.json` is looked up in the platform configuration directory; `--config PATH` selects another file. The PID file is `detent-authority-<port>.pid` in the runtime directory. See [authority architecture](AUTHORITY_ARCHITECTURE.md) and [authority transport](AUTHORITY_TRANSPORT.md).

## Relay

**What.** The relay is optional fan-out. It takes one subscription per configured bundle from the authority and serves many agents from its own durable copy, so the authority sees one subscriber per bundle instead of one per host.

**How.** Upstream, each bundle's `source` file uses the [managed delivery configuration](USAGE.md#managed-authority-delivery). Relay sources always subscribe (`/v2/distribution/session/*`); an explicit `"delivery_mode": "poll"` is rejected. Downstream, the relay listens with TLS on `127.0.0.1:8318` by default and serves only `POST /v2/distribution/session/open`, `/next` and `/close`, plus `GET /v1/health`. A downstream bearer token in `credentials` grants a list of bundle indices. Each request gets either a delta from the relay's cache of recent updates (64 edges and 64 MiB per bundle by default) or a full snapshot.

**What it stores.** Each bundle has its own `directory`, holding durable generations in the same format as an agent's, private to the service account ([file permissions](../site/src/content/docs/reference/configuration.md#file-permissions)).

**When.**

1. First start: a bundle with `"mode": "fresh"` provisions an empty store. Change it to `"existing"` (or remove it) before the next restart.
2. Startup: the relay recovers every bundle store and authenticates every upstream source. Only then does health report ready.
3. Steady state: each upstream update becomes a new durable generation and a cache entry. A cache miss or gap produces a snapshot for the agent.
4. Restart: the relay resumes from each bundle's last durable selection.

**Where.** Between the authority and the agent hosts. Build with `-DDETENT_BUILD_RELAY=ON` (off by default; requires OpenSSL 3.0). The configuration is `detent-relay.json` in the user configuration directory, or the system one with `--system`; unlike `detent-agent.json` and `detent-authority.json`, there is no fallback from the user directory to the system directory. System bundle directories go under `/var/lib/detent-relay` (Linux) or `/var/db/detent-relay` (macOS, FreeBSD). The PID file is `relay.pid` in the runtime directory. See [the relay guide](RELAY.md).

## Agent

**What.** One agent per host receives snapshots and deltas and publishes immutable local generations, so every process on the host reads the same state without its own network connection.

**How.** `detent-agent --managed managed.json` connects to one authority endpoint, a pool of up to eight authority endpoints (`authority_endpoints`), or one relay, always over verified TLS with a bearer token. `delivery_mode` selects how it asks:

1. `poll` (the default): `POST /v2/distribution` every `poll_interval_ms` (200 ms by default).
2. `subscription`: `POST /v2/distribution/session/open`, then long-polls `/next`. An agent behind a relay must set this explicitly.

Each update carries a cursor (authority identity, scope and revision). The agent validates it against the generation it already has, builds the next generation, syncs it, and atomically replaces `selected`. A failed update leaves the previous selection in place.

**What it stores.** The `generation_dir` holds:

| File | Content |
| --- | --- |
| `selected` | The 176-byte `DTSELECT` descriptor naming the active generation, its length, SHA-256 and cursor |
| `generation-<id>.image` | The generation's root, which references packs |
| `generation-<id>.descriptor` | That generation's own descriptor |
| `generation-<id>.lease` | The lock file readers hold so cleanup cannot delete a generation in use |
| `generation-<id>.read` | Prepared metadata: a 192-byte record that lets clients attach without a full scan |
| `segment-<id>.pack`, `segment-<id>.owner` | Page packs and their ownership records |

See [the local image format](LOCAL_IMAGE_FORMAT.md).

**When.**

1. First start: run once with `--initialize-managed` on an empty directory. The first update is a full snapshot.
2. Startup: the agent opens the existing store, recovers the selected generation and its prepared metadata, then reports ready. Recovery has 180 seconds.
3. Steady state: it asks for updates, publishes each one, and compacts packs every 60 seconds (`compaction_interval_ms`).
4. Restart: it resumes from the cursor of its selected generation. The upstream sends a delta when its retained history covers that cursor, and a full snapshot otherwise.
5. Upstream down: it keeps the last selection and retries with backoff.

**Where.** Every application host. `detent-agent` is always built; `--managed` needs `DETENT_BUILD_MANAGED_AGENT=ON`, which is the default. The public `detent-agent.json` (in `~/.config/detent` on Linux and FreeBSD, `~/Library/Application Support/Detent` on macOS, or the system directory with `--system`) can name `managed_path` and `generation_dir`. The private `managed.json` holds the token and has no default path. `generation_dir` defaults to `agent` under the user state directory, or `/var/lib/detent-agent` (Linux) and `/var/db/detent-agent` (macOS, FreeBSD) for system services. `agent.pid` and `agent.log` live in the runtime directory.

Without `--managed` (or `managed_path`), `detent-agent` exits with `no source configured`.

## Client

**What.** The client is the application process. It reads knobs in memory: no network, disk or lock on a read.

**How.** An application opens `detent::Reader(generation_dir, publisher_uid)` from `detent::reader` (`libdetent_reader`; Python and Rust bind the same C ABI). The reader checks that the generation comes from `publisher_uid` in a directory whose ancestry only trusted accounts can change, takes a shared lock on the selected generation's `.lease`, maps the image read-only and reads from the mapping. Each lookup loads one sequence from the mapped `change` file; when it moves, that lookup attaches the newer generation, and lookups already in flight finish on the old one. The reader starts no thread. Every lookup takes the caller's fallback and returns it for a key the generation lacks or any other error; `lookup()` reports why ([reader core](mechanisms/reader-core.md)).

`detent get NAME` is the command-line client. With `--generation-dir` or a configured `generation_dir`, it reads the selected generation directly, even while the agent is stopped. A user-mode read starts a missing agent when a managed configuration is present; `--system` never starts one.

**What it stores.** Nothing. The generations belong to the agent.

**When.**

1. Startup: open the store; the first lookup in a namespace attaches the selected generation. With none yet, lookups return their fallbacks with `DETENT_UNAVAILABLE`.
2. Steady state: reads are memory lookups; a lookup that sees the `change` sequence move attaches the new generation, and `refresh()` does it from a thread the application picks.
3. Agent restart: the client keeps its mapped generation and picks up the next one when the agent publishes.

**Where.** The same host as its agent. Link `detent::reader`; it is always built. The `detent` binary is the CMake target `detent-reader`.

## From a write to a read

![The path of one change from producer to client](diagrams/actors-write-to-read.png)

1. The producer sends `POST /v2/transactions` to the leader voter.
2. The leader appends the entry to its journal and replicates it to the followers.
3. Once a majority has the entry on disk, the leader applies it, assigns the revision and answers the producer.
4. The relay, subscribed to the leader, receives a delta and publishes its own durable generation.
5. The agent receives the delta from the relay (or straight from the leader without a relay), writes a new generation and replaces `selected`.
6. The client's next lookup sees the `change` sequence move, maps the new generation and serves reads from it.

## Restart and first contact

| Actor | Empty store | Restart |
| --- | --- | --- |
| Authority voter | No `manifest`: creates a new store | Recovers the journal and checkpoint, replays committed entries, then admits requests |
| Relay bundle | `"mode": "fresh"` provisions it | Recovers the last durable selection; ready after every bundle authenticates upstream |
| Agent | `--initialize-managed` once; first update is a snapshot | Recovers `selected`; asks for a delta from its cursor |
| Client | Returns each call's fallback with `DETENT_UNAVAILABLE` | Re-attaches to `selected` |

Agents keep their last durable generation while anything upstream is down, and clients keep reading it. The data gets older; reads keep working.

## Build options

| Option | Default | Builds |
| --- | --- | --- |
| `DETENT_BUILD_AUTHORITY` | `ON` | `detent-authority`, the durable authority daemon |
| `DETENT_BUILD_RELAY` | `OFF` | `detent-relay`; needs OpenSSL 3.0 |
| `DETENT_BUILD_MANAGED_AGENT` | `ON` | `--managed` support in `detent-agent` |
| `DETENT_BUILD_TESTS`, `DETENT_BUILD_EXAMPLES`, `DETENT_BUILD_BENCHMARKS` | `ON` | Tests, examples, benchmarks |
| `DETENT_BUILD_PYTHON`, `DETENT_BUILD_RUST` | `OFF` | Language bindings |

`detent-agent`, `detent`, `detent::detent` and `detent::reader` have no option; they are always built. A build with every actor:

```sh
cmake -B build -DDETENT_BUILD_AUTHORITY=ON -DDETENT_BUILD_RELAY=ON
cmake --build build -j
```

## Default locations

| Directory | User (Linux, FreeBSD) | User (macOS) | `--system` |
| --- | --- | --- | --- |
| Configuration | `$XDG_CONFIG_HOME/detent`, else `~/.config/detent` | `~/Library/Application Support/Detent` | `/etc/detent`; FreeBSD `/usr/local/etc/detent`; macOS `/Library/Application Support/Detent` |
| State | `$XDG_STATE_HOME/detent`, else `~/.local/state/detent` | `~/Library/Application Support/Detent/state` | `/var/lib/detent`; macOS and FreeBSD `/var/db/detent` |
| Runtime (PID, log) | `$XDG_RUNTIME_DIR/detent`, else `detent-<uid>` in the temporary directory | Same | `/run/detent`; macOS and FreeBSD `/var/run/detent` |

`detent-agent.json` and `detent-authority.json` are looked up in the user configuration directory first and in the system one when the user file is absent. Keep durable directories out of the runtime directory, which is cleared at boot. [System services](SERVICES.md) covers service accounts and the systemd, launchd and rc.d templates.

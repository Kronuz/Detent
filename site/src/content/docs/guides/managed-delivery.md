---
title: "Managed Delivery"
---

Managed delivery connects `detent-agent` to the
[durable authority](/Detent/guides/durable-authority/). The agent receives a
compact binary frames per namespace over authenticated TLS, and publishes them as a
durable, **immutable generation** on local disk. Readers map a generation and
evaluate against it directly.

```d2 alt="The authority delivers authenticated session frames to the managed agent, which publishes immutable generations to a local directory; detent get and readers read the selected generation"
direction: right
authority: "detent-authority --config\n(/v2/distribution/session/*)"
agent: "detent-agent --managed\n(private credential)"
dir: "generation directory\n(selected + immutable\ngeneration images)" {shape: cylinder}
readers: "detent get / detent::Reader\n(public, read-only)"
authority -> agent: "TLS, bearer token,\nW5 session frames"
agent -> dir: "publish new generation,\nthen atomically select it"
readers -> dir: "map + read"
```

Generations survive agent and host restarts, so a host can serve its last
known good configuration even before the agent reconnects.

---

## 1. Provision a Reader Credential

On the authority, add a credential for the agent: give it a `principal`, list
the namespaces it may read, and set `"publish": false` so a leaked agent token
can't write.
The principal and its policy epoch (default `1`) bind the sessions the agent
opens, and every namespace the agent follows must match the credential's
`namespaces`.

---

## 2. Write the Private Agent Configuration

```json title="managed.json"
{
  "cluster": "63636363636363636363636363636363",
  "namespaces": ["payments"],
  "token": "replace-with-the-authority-reader-token",
  "ca": "ca.pem"
}
```

Give it the owner and mode its row in [File Permissions](/Detent/reference/configuration/#file-permissions) gives: the agent
refuses any other. Optional fields `address`,
`port` and `hostname` default to `127.0.0.1`, `8317` and `localhost`; the
address must be an IP literal. Certificate verification is always on.

---

## 3. Initialize and Run

Initialize an empty generation directory once:

```sh
detent-agent --managed managed.json --generation-dir ./agent-state --initialize-managed
```

Later starts omit `--initialize-managed` and require an existing store:

```sh
detent-agent --managed managed.json --generation-dir ./agent-state
```

A start never silently discards unreadable state.

---

## 4. Read

```sh
detent get payments:new_processor --hash user-42 --generation-dir ./agent-state
detent-agent --status --generation-dir ./agent-state
```

Reads work even while the agent is stopped: they read the selected durable
generation. Readers only need the public generation directory; they never open
the private credential file.

A shell read attaches to its knob's namespace entry (`ns` for `ns:feature`).

---

## 5. Read from C++

The C++ reader reads the same generations with no network code at all. Link
`detent::reader` and open the generation directory with the uid the agent runs
as:

```cpp
#include "detent/reader.hh"

detent::Reader reader(generation_directory, agent_uid);

std::int64_t maximum = reader.get("search:max_results", 25);
bool enabled = reader.get_as<bool>("checkout:new_path", false, "host-42", "beta");
```

The reader starts no thread: a lookup sees a new generation on its own, and a
warm lookup allocates nothing. Every lookup returns its fallback on any error,
and a failed attach keeps the previous generation. See
[Reader](/Detent/reference/cpp-api/reader/).

---

## Resource Bounds

The managed agent accounts for its own memory, mappings and disk:

| Setting | Default |
| --- | --- |
| `heap_bytes` | 256 MiB managed heap |
| `mapping_bytes` | 512 MiB mapped virtual space |
| `disk_bytes` | 1 GiB named disk space |
| `disk_entries` | 4,096 entries |
| `disk_generations` | 1,024 generations |
| `residency_bytes` | 256 MiB of readers' files kept resident; a file past it pages in on demand; 0 wires nothing |
| `residency_files` | 16,000 resident files, one mapping each, under a quarter of Linux's `vm.max_map_count` |
| `retry_interval_ms` | 200 |
| `reconnect_maximum_ms` | 30,000, or the retry interval when larger |
| `timeout_ms` | 60,000 |
| `compaction_interval_ms` | 60,000; zero disables; enabled range 1,000–86,400,000 |
| `compression` | `true` |
| `artifact_mode` | The user or system mode [File Permissions](/Detent/reference/configuration/#file-permissions) gives |

Session reconnects use independently seeded exponential equal jitter. Authenticated idle responses and durable publication reset backoff; successful long polls and disk waits retain their existing timing. `reconnect_maximum_ms` must cover `retry_interval_ms` and cannot exceed 86,400,000.

`artifact_mode` takes the decimal value of a mode [File Permissions](/Detent/reference/configuration/#file-permissions) lists
for managed generation artifacts. Unknown or duplicate fields are rejected.

### Changing Authorities

A new cluster or a new incarnation of a namespace arrives as a full copy of
that namespace; no configured identity transition exists.

## Session Delivery

The agent follows the configured `namespaces` (every granted namespace when the list is absent) over one W5 session: it opens with each namespace's durable cursor, and each `next` long-polls for the frames past them. A response's frames publish as one local cycle before the next request. Session expiry reopens from the durable cursors. Lost history answers a full copy; changed identity or revoked authorization fences the agent until trusted configuration is corrected.

`retry_interval_ms` is the first retry after a failure. The authority negotiates the maximum long-poll wait, and each network operation remains bounded by `timeout_ms`. Shutdown drains accepted network work before a bounded best-effort session close.

## Paged local publication

The agent and relay bundle sources publish incremental immutable pages. New deltas replace changed pages and their index paths, while progress updates replace only the root; readers holding an older generation remain valid.

Compaction runs between upstream exchanges and skips admission pressure. Disk limits must cover physical coexistence with pinned predecessors. A stopped agent's selected generation remains readable through the current SDK. A store written in an earlier layout is refused once and the agent bootstraps a fresh copy.

## Managed authority endpoint pools

A managed source can set `authority_endpoints` to an array of up to eight objects such as `[{"address":"127.0.0.1","port":8317},{"address":"127.0.0.2","port":8317}]`, replacing the top-level `address` and `port`. Destinations must be distinct IP addresses with nonzero ports. All entries share the configured TLS hostname, CA, credential, authority identity and namespace scope.

The coordinator tries members serially and stays on a successful member. Transport failures, unavailable authorities and follower read rejection permit rotation. Admission pressure and local storage failures retain the route. Authentication, authorization, TLS verification and unexpected identity or profile fail closed, including denials received while closing a session. Sessions and publication feedback remain bound to their opening endpoint.

For pooled sessions, `quorum_refresh_ms` defaults to 30000 and accepts 1000 through 86400000. Refresh uses bounded jitter of ±20%; idle responses do not postpone it. A fresh Open revalidates authority quorum after accepted local publication and recovery settle: a member answers a version 2 Open or Next only while it holds a read lease from its leader, so a member cut off from the majority refuses it within about 1 second (976 ms) of its last contact and the agent moves to the next endpoint. The leader's answers are current; a follower's are bounded-stale, holding every write acknowledged more than about 1 second (988 ms) before the answer, and a session never moves backwards. Discovery time includes refresh, per-member request deadlines, retry backoff and accepted local work; the default 60-second request timeout provides no short failover guarantee.

Pools contain authority endpoints. Relay Open does not establish current authority quorum. An agent consuming a relay uses a single relay endpoint.

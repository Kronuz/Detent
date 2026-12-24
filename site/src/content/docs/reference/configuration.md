---
title: "Configuration"
---

Every Detent setting has a built-in default, so nothing needs configuring for a
local setup. This page collects every file, directory and environment variable.

---

## Precedence

```text
command-line flag  >  environment variable  >  configuration file  >  built-in default
```

User configuration takes precedence over system configuration; `--config PATH`
selects a file explicitly. Relative paths inside a configuration file are
resolved against the file's own directory. Unknown fields are rejected.

---

## Directories

### Configuration

| Platform | User | System (`--system`) |
| --- | --- | --- |
| Linux | `$XDG_CONFIG_HOME/detent`, else `~/.config/detent` | `/etc/detent` |
| FreeBSD | `$XDG_CONFIG_HOME/detent`, else `~/.config/detent` | `/usr/local/etc/detent` |
| macOS | `~/Library/Application Support/Detent` | `/Library/Application Support/Detent` |

### Service State

| Platform | User | System |
| --- | --- | --- |
| Linux | `$XDG_STATE_HOME/detent`, else `~/.local/state/detent` | `/var/lib/detent` |
| FreeBSD | `$XDG_STATE_HOME/detent`, else `~/.local/state/detent` | `/var/db/detent` |
| macOS | `~/Library/Application Support/Detent/state` | `/var/db/detent` |

### Agent Runtime

| Platform | User | System |
| --- | --- | --- |
| All | `$XDG_RUNTIME_DIR/detent`, else `$TMPDIR/detent-<uid>` ([private](#file-permissions)) | Linux `/run/detent`, BSD/macOS `/var/run/detent` |

### Managed Agent State

| Platform | System |
| --- | --- |
| Linux | `/var/lib/detent-agent` |
| FreeBSD, macOS | `/var/db/detent-agent` |

On macOS, an absolute `XDG_*` variable overrides the native location too.

---

## `detent-agent.json`

```json
{
  "managed_path": "managed.json",
  "generation_dir": "agent-state",
  "runtime_dir": "/run/detent",
  "log_level": "info",
  "verbosity": 0,
  "color": "auto"
}
```

| Field | Meaning |
| --- | --- |
| `runtime_dir` | Runtime directory |
| `managed_path` | Private managed credential file |
| `producer_path` | Private producer credential file `detent set` publishes with, before the state directory's `founded/producer.json`; `DETENT_PRODUCER_CONFIG` overrides it. `detent set` reads it from `--config`, the user file, or the system file under `--system`, never the system file otherwise |
| `generation_dir` | Managed generation directory |
| `log_level`, `verbosity`, `color` | [Logging](/Detent/operations/logging/) |

## `detent-authority.json`

| Field | Default | Meaning |
| --- | --- | --- |
| `port` | `8317` | HTTP port |
| `secrets` | required | The one private file that holds the producer `credentials` ([permissions](#file-permissions)) |
| `reactors` | `4` | Network reactor threads |
| `max_clients` | `1024` | Open connections; raising it needs the same descriptor capacity |
| `max_in_flight` | `1024` | Admitted requests per reactor |
| `idle_timeout_ms` | `75000` | Close an idle connection after this long (`0` = never) |
| `shutdown_timeout_ms` | `35000` | Bound on finishing in-flight requests after SIGTERM |
| `upstream_ca` | the publisher's CA | CA the `--status` probe verifies against |
| `runtime_dir` | runtime directory | PID and log files |
| `log_level`, `verbosity`, `color` | | [Logging](/Detent/operations/logging/) |

## `managed.json`

The managed agent's private credential file. See
[Managed Delivery](/Detent/guides/managed-delivery/) for every field and its
resource bounds.

`compaction_interval_ms` defaults to 60,000. Zero disables periodic compaction; enabled values range from 1,000 to 86,400,000. Checks run between upstream exchanges, and admission pressure skips an optional attempt. Reader leases and durable collection determine when old storage can be reclaimed.

The same file holds the authority's role settings (`cluster`, `directory`,
`voters`, the TLS and limit objects). See
[Operations: Durable Authority](/Detent/operations/authority/#configuration-reference).

---

## Authority Subscription Limits

The private authority configuration accepts an optional `subscription_limits` object. Unknown fields are rejected. Session controls use separate admission from publishers.

| Field | Default | Maximum |
| --- | --- | --- |
| `sessions` | 1,024 | 65,536 |
| `per_principal` | 256 | 65,536 |
| `idle_ms` | 60,000 | 86,400,000 |
| `maximum_ms` | 600,000 | 86,400,000 |
| `opens` | 16 | 128 |
| `polls` | 256 | 512 |
| `closes` | 16 | 128 |
| `per_principal_controls` | 8 | 65,536 |
| `per_principal_polls` | 256 | 65,536 |
| `open_bytes` | 262,144 | 1,048,576 |
| `control_bytes` | 4,096 | 16,384 |
| `wait_ms` | 30,000 | 60,000 |

Counts and byte bounds must be positive. `wait_ms` may be zero. Maximum lifetime must cover idle lifetime. Actual storage admission also depends on the delivery ledger; raising logical limits does not reserve unlimited memory.

`application_limits.layout` sets the history layout policy that the enabling entry proposes. It is validated the same way as an administrative layout change. The consensus log limits always come from `consensus_limits`.

| Field | Default | Meaning |
| --- | --- | --- |
| `seal_transactions` | 2,048 | Positioned changes per seal |
| `seal_bytes` | 8,388,608 | Positioned bytes per seal |
| `period` | 64 | Seals between a namespace's roll-ups |
| `carry_bytes`, `carry_count` | 4,096 and 2 | A roll-up this small stays a section |
| `ratio` | 4 | Squash ratio between adjacent blocks |
| `alpha_num`, `alpha_den` | 1 and 8 | The block limit, as a fraction of a namespace's live bytes |
| `cap` | 2 | Disk cap, in units of the block limit |

The private managed agent configuration names the followed `namespaces` (every granted namespace when absent) and follows them over one W5 session; the server negotiates long-poll duration. Failed exchanges use exponential reconnect backoff with equal jitter, starting at `retry_interval_ms` (default 200) and capped by `reconnect_maximum_ms` (default 30,000, or the retry interval when larger). The cap must cover the retry interval and cannot exceed 86,400,000 ms. Each coordinator seeds its schedule independently; authenticated idle responses and durable publication reset backoff. Successful long polls and disk completion waits are unchanged.

## Raising authority capacity

`application_limits.keys`, `state_bytes` and `image_bytes` rise at a coordinated restart: stop every voter, set the same larger values in each one's configuration, then start them all. Recorded entries keep the limits they were written under, and relays and agents keep serving throughout; publication resumes once a quorum runs the new values. The other limits never change and no limit falls: a voter configured below what its store records refuses to start and names the field. History block files grow with `state_bytes`, so a voter whose group's layout policy would then write files above a peer fetch also refuses to start, naming `image_bytes`; raise it with `state_bytes`.

---

## Environment Variables

| Variable | Used by | Meaning |
| --- | --- | --- |
| `DETENT_MANAGED_CONFIG` | agent, `detent` | Private managed configuration |
| `DETENT_GENERATION_DIR` | agent, `detent` | Durable generation directory |
| `DETENT_RUNTIME_DIR` | agent, `detent` | Runtime directory |
| `DETENT_PRODUCER_CONFIG` | `detent set` | Private producer credential file |
| `DETENT_AUTHORITY_PORT` | `detent-authority` | Port |
| `DETENT_AUTHORITY_REACTORS` | `detent-authority` | Reactor threads |
| `NO_COLOR` | daemons | Disable automatic color |
| `XDG_CONFIG_HOME`, `XDG_STATE_HOME`, `XDG_RUNTIME_DIR`, `TMPDIR` | all | Base directories |

---

## File Permissions

This table is the one place the docs state a file's owner and mode; other pages
link here. The rows with a reader rule are the files Detent checks at startup,
and the rule is the mode bits it refuses.

| File | Owner | Mode | Reader refuses |
| --- | --- | --- | --- |
| `detent-authority.json`, `detent-relay.json` | root with the service account's group, or the service account | `0644` or `0640` owned by root, or `0600` owned by the service account | `main_file`: `022`, group or other write |
| `detent-agent.json` | root | `0644`: every local reader reads it | `main_file`: `022`, group or other write |
| `managed.json`, `producer.json`, the authority's `secrets` file, the relay's `secrets` file | service account | `0600` | `secret_file`: `077`, any group or other access |
| TLS private key of the peers, the publisher and the relay's listener (`private_key`), and `ca.key` | service account | `0600` | `secret_file`: `077`, any group or other access |
| Authority state directory, and the relay's mirror `directory` | service account | `0700`, with `0600` files | none |
| Founded directory `S/founded` and its `tls/` (system: `/var/lib/detent/founded`), with the certificates `ca.pem` and `node.pem` | service account, or the user | `0700`, with `0600` files | none |
| `detent set`'s `producer` directory in the state directory | the user, or the service account | `0700`, with `0600` files | none |
| User agent runtime directory | the user | `0700` | none |
| System agent runtime directory | service account | `0755`, with `0644` pid and snapshot: every local user reads them | none |
| Managed generation artifacts (`artifact_mode`) | service account | `0600` (`384`) for users; `0644` (`420`) by default for system agents, or `0640` (`416`) | none |
| Store `owner.lock` | the store's owner | `0600` | none |
| macOS `/var/run/detent`, `/var/db/detent`, `/var/db/detent-agent`, `/var/log/detent` | `_detent` | `0755`, `0700`, `0755`, `0750` | none |
| launchd `.plist` | root | `0644` | none |
| rc.d script | root | `0755` | none |

Detent reads each file with a reader rule as a regular, single-link file owned
by root or the user it runs as, with none of the refused bits and no extended
ACL on any platform, an entry that only denies included; it refuses any other,
and checks every field of a main file alike. The packaged services run as the
service account, which cannot open a root-owned `0600` file. `--status` reads
only the main file, never the secrets file or a TLS key: run it as an account
that can read the main file.

## Relay admission

The relay configuration accepts `max_clients` (default 1,024) and `service_limits` with the requests in flight per lane: `opens` (16; the history routes share it), `polls` (640) and `closes` (16), each 1 to 65,536. See the [relay guide](https://github.com/Kronuz/Detent/blob/main/docs/RELAY.md#capacity) for the heap budget and a complete example.

## Relay secrets

`detent-relay.json` holds no secret. Its `secrets` field names the one private file ([permissions](#file-permissions)) that holds the relay's secrets: `upstream_token`, the relay's credential at its upstream, and `credentials`, the downstream credentials, each with a `token`, a `principal`, an optional `policy_epoch` and `namespaces` patterns. The process settings (`log_level`, `verbosity`, `color`, `runtime_dir`, `max_clients`, `max_in_flight`, `idle_timeout_ms`, `shutdown_timeout_ms`) share the file with the role's.

## Relay namespace mirror

A relay configuration requires a `mirror` object: the relay mirrors namespace history from the authority's voters, or from another relay, and serves it to sessions and to downstream relays. Each of its credentials grants `namespaces` patterns.

| Field | Default | Meaning |
| --- | --- | --- |
| `directory` | required | The mirror's own directory ([permissions](#file-permissions)) |
| `cluster` | required | The authority's cluster identity, 32 hex digits |
| `namespaces` | required | The names mirrored, in increasing order, at most 4,096 |
| `upstreams` | required | Up to 64 `{"address", "port"}` objects, read in turn: a failure, or an answer older than the mirror, moves to the next |
| `hostname`, `ca` | `localhost`, the relay's `ca` | How the relay verifies its upstream |
| `interval_ms` | 250 | Time between syncs, 1 to 60,000; a failed sync doubles it, up to `reconnect_maximum_ms` |
| `reconnect_maximum_ms` | 30,000, or the interval when larger | The longest wait after failed syncs, from the interval to 86,400,000 |
| `timeout_ms` | 10,000 | Deadline for each upstream request |
| `compression` | `false` | Read W6 answers in zstd |
| `sessions` | 1,024 | Sessions the relay holds |
| `answer_bytes` | 67,108,864 | Memory for answers in flight, 1 MiB to 4 GiB |

## Managed authority endpoint pools

A managed source can set `authority_endpoints` to an array of up to eight objects such as `[{"address":"127.0.0.1","port":8317},{"address":"127.0.0.2","port":8317}]`, replacing the top-level `address` and `port`. Destinations must be distinct IP addresses with nonzero ports. All entries share the configured TLS hostname, CA, credential, authority identity and namespace scope.

The coordinator tries members serially and stays on a successful member. Transport failures, unavailable authorities and follower read rejection permit rotation. Admission pressure and local storage failures retain the route. Authentication, authorization, TLS verification and unexpected identity or profile fail closed, including denials received while closing a session. Sessions and publication feedback remain bound to their opening endpoint.

For pooled subscriptions, `quorum_refresh_ms` defaults to 30000 and accepts 1000 through 86400000. Refresh uses bounded jitter of ±20%; idle responses do not postpone it. A fresh Open revalidates authority quorum after accepted local publication and recovery settle: a member answers an Open or Next only while it holds a read lease from its leader, so a member cut off from the majority refuses it within about 1 second (976 ms) of its last contact and the agent moves to the next endpoint. The leader's answers are current; a follower's are bounded-stale, holding every write acknowledged more than about 1 second (988 ms) before the answer, and a session never moves backwards. A session's nexts already hold a read lease. Discovery time includes refresh, per-member request deadlines, retry backoff and accepted local work; the default 60-second request timeout provides no short failover guarantee.

Pools contain authority endpoints. Relay Open does not establish current authority quorum. An agent consuming a relay must use a single relay endpoint.

---
title: "Durable Relay"
---

The optional `detent-relay` daemon mirrors the authority's namespace history into a durable local directory and serves it to agents as the same W5 session frames the authority serves. Applications continue reading their local agent generations.

```text
Authority → Relay → Agents → Application readers
            durable   durable
            mirror    generations
```

Build with `-DDETENT_BUILD_RELAY=ON`. A relay-only build can disable the authority target; the relay does not link authority state or consensus. Hosting has Stage 5B component acceptance; incremental publication and sustained fleet qualification remain separate [roadmap](/Detent/roadmap/) gates.

## Configuration and services

The default configuration is `detent-relay.json` in the standard user configuration directory. `--system` selects system locations, and `--config PATH` selects an explicit file. TLS listens on loopback port `8318` unless configured otherwise. The `mirror` object names the cluster, the namespaces mirrored, the mirror's private directory and the upstream voters (or another relay) with one private upstream credential; each downstream credential names the namespace patterns it reads. See the [complete relay configuration guide](https://github.com/Kronuz/Detent/blob/main/docs/RELAY.md) for the JSON schema.

Run in the foreground under the supplied systemd, launchd or rc.d template. `--status` queries local health without starting a daemon; unmanaged runs also support `--daemonize`. Durable roots and their files take the owner and modes [File Permissions](/Detent/reference/configuration/#file-permissions) gives the mirror directory. Readiness requires recovery and the mirror's first sync.

## Bounded shared work

The relay answers every session from its mirror, so participant count does not add upstream reads. Answers in flight are admitted against `answer_bytes`, and requests against `service_limits`. This establishes bounded component ownership, rather than a sustained fleet capacity claim. Shutdown drains requests in flight before it stops the mirror thread.

For system services, use an absolute mirror directory under `/var/lib/detent-relay` on Linux or `/var/db/detent-relay` on macOS and FreeBSD. A relative directory resolves beside the host configuration; placing it below `/etc` is incompatible with the Linux unit’s filesystem protection. Durable state belongs outside runtime directories, which are cleared at boot.

Relay admission is configurable through `max_clients` and `service_limits` in the private host configuration. Defaults admit 1,024 connections and sessions, with 640 polls. Raising these ceilings also requires heap and descriptor capacity. See the [capacity settings](https://github.com/Kronuz/Detent/blob/main/docs/RELAY.md#capacity) for ranges and relationships.

A relay's `upstreams` list the authority's voters, read in turn. Downstream agents use a single relay endpoint. A relay session answers from the mirror and does not prove a fresh authority quorum, so an agent's authority endpoint pool must not contain relay addresses.

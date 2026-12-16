---
title: "Relay"
---

`detent-relay` is optional fan-out between the authority and the agents. It
mirrors the history of a fixed list of namespaces into its own durable
directory and serves many agents from it, so the authority sees one reader
instead of one per host. It is a reader, never a consensus member.

---

## Inside the Relay

```d2 alt="The relay's mirror thread syncs sealed namespace history from the authority's voters into a durable mirror directory; the session service answers agents' W5 sessions over TLS with frames built from that mirror"
direction: down
authority: "Authority\n(voters)"
relay: "detent-relay" {
  mirror: "Mirror thread\n(sync every interval)"
  store: "Mirror directory\n(sealed history)" {shape: cylinder}
  sessions: "Session service\n(TLS, port 8318)"
  mirror -> store: "fetch sealed files"
  store -> sessions: "frames"
}
agents: "Agents\n(W5 sessions)" {style.multiple: true}
authority -> relay.mirror: "/v2/history/*, a waiting next"
relay.sessions -> agents: "/v2/distribution/session/*"
```

---

## What, How, When, Where

**What.** One relay serves one cluster's fixed list of namespaces (at most
4,096). A downstream credential grants namespace patterns, and a session may
follow only names the relay mirrors and its credential grants.

**How.** Upstream, the mirror reads the authority's voters, or another relay,
in turn: it syncs the namespaces' sealed history over `/v2/history/layouts` and
`/v2/history/file`, waits for new seals with a session `next`, and keeps its own
durable copy. Downstream, the relay
listens with TLS on `127.0.0.1:8318` by default and serves the same W5
session routes as the authority, `POST /v2/distribution/session/open`, `/next`
and `/close`, and the two history routes a downstream relay reads, plus `GET
/v1/health`.

An agent's cursor for each namespace is answered from the mirror's own
history, as the authority answers it: entries past the cursor, compacted
blocks, or a full copy. The relay holds no cache of encoded updates; sessions
that ask for the same state build their answers from the same mirror. It
mirrors sealed history only, so on a quiet cluster it trails the authority by
about one second plus `interval_ms`.

**When.**

1. First start: the relay creates its mirror directory and syncs.
2. Startup: the relay recovers the mirror on disk; health reports ready after
   the first sync.
3. Steady state: each sync fetches the newly sealed history and wakes the
   sessions parked on it. A `next` before the first sync gets
   `503 source_behind`.
4. Restart: it resumes from the mirror on disk.

**Where.** Between the authority and the agent hosts. Build with
`-DDETENT_BUILD_RELAY=ON` (off by default; requires OpenSSL 3.0). The
configuration is `detent-relay.json` in the user configuration directory, or the
system one with `--system`. The mirror directory is private
([File Permissions](/Detent/reference/configuration/#file-permissions)); system services put it under `/var/lib/detent-relay` on Linux or
`/var/db/detent-relay` on macOS and FreeBSD. The source is in
`src/detent_relay/`.

---

## Read More

1. [Durable Relay guide](/Detent/guides/durable-relay/): configuration and
   services.
2. [Delivery and Local Images](/Detent/architecture/delivery/): the generation
   format the relay and agents share.
3. [Relay qualification and configuration](https://github.com/Kronuz/Detent/blob/main/docs/RELAY.md)
   in the repository.

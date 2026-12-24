---
title: "Security"
---

The durable authority authenticates publishers and voters, bounds every
admission layer, and fences storage. Host-local reads trust the host.

## Host-Local Reads

1. A **user** agent's runtime directory is private ([File Permissions](/Detent/reference/configuration/#file-permissions)).
2. A **system** agent's snapshot is world-readable by design, and only
   writable by the service account. Every local user can read every knob.
3. Readers map the generation read-only and bounds-check every offset and
   length against the payload size before dereferencing.
4. A reader trusts only files owned by the `publisher_uid` it opens with, the
   uid the agent runs as, and refuses group- or world-writable files and
   ancestors; it never infers trust from the directory's owner.

Never put secrets in knobs.

## Durable Authority

1. **Publishers** authenticate with bearer tokens, over HTTPS when not bound to
   loopback. Producer identity comes from the credential; each credential is
   authorized for specific namespaces, and `publish: false` makes it read-only.
2. **Voters** authenticate each other with mutual TLS plus a per-voter SHA-256
   SPKI pin on the key. A semantic fingerprint in the peer hello rejects voters
   with a different quorum or limits.
3. **Admission** is bounded at every layer: per-request bodies, aggregate
   bytes, request slots, per-producer concurrency, handshakes and connections,
   with deadlines on headers, bodies and writes.
4. **Secrets files** (the authority's and the relay's `secrets`, the agent's
   `managed.json`) hold every token. Each daemon reads them only as their row
   in [File Permissions](/Detent/reference/configuration/#file-permissions) says, and refuses any other.
5. **Managed agents** verify the authority's certificate chain and hostname,
   and keep their token in a private file that readers never open.

## Data at Rest

Detent does not encrypt data at rest. The authority's journal and history, the
relay's mirror, the agent's generations and the knobs inside them are stored
in the clear and protected by file ownership and permissions alone. Use
disk or volume encryption where that matters, and keep secrets out of knobs.

## Voter Membership

The voter set is static: every voter's configuration lists all voters, each with
an `id`, an IP `host`, a `port` and the `spki_sha256` pin of its key. Adding,
removing or re-addressing a voter means provisioning a new group, not changing
one in place.

## Reporting a Vulnerability

Please report security issues privately through
[GitHub security advisories](https://github.com/Kronuz/Detent/security/advisories/new)
rather than public issues.

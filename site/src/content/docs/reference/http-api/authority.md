---
title: "Authority API"
---

The [durable authority](/Detent/guides/durable-authority/) replaces whole-snapshot
publishing with authenticated producer sessions and atomic, per-namespace
transactions.

---

## Common Request Rules

Every authority request:

1. Uses `POST` with a JSON body.
2. Carries `Authorization: Bearer TOKEN` for a configured credential.
3. Includes the exact authority identity: `cluster`, `group` and `epoch`, each
   32 lowercase hex digits.

Producer identity comes from the credential, never from the body. Duplicate
JSON fields, at any depth, are rejected before anything is proposed. Request
bodies are limited to 256 KiB. Authentication and body-admission failures close
the connection.

Credentials with `"publish": false` can read and receive distributions, but get
`403` from `/open`, `/close` and `/transactions`.

---

## `POST /open`

Opens (or reopens) the producer's session.

```rest
POST /open
Authorization: Bearer TOKEN

{
  "cluster": "63000000000000000000000000000000",
  "group": "67000000000000000000000000000000",
  "epoch": "65000000000000000000000000000000",
  "expected_generation": 0,
  "nonce": "0123456789abcdef0123456789abcdef"
}
```

| Field | Meaning |
| --- | --- |
| `expected_generation` | The producer's previous session generation (`0` the first time) |
| `nonce` | Nonzero, 32 hex digits; binds retries of this open |

A successful open fences every older generation of this producer. Its
`generation` is the one after every generation the authority has issued to any
producer, so a body made for one session is never valid in another's, under any
producer name.

## `POST /close`

```json
{ "cluster": "…", "group": "…", "epoch": "…", "generation": 1 }
```

Fences the current generation. The producer's retained results stay in the
bounded registry.

---

## `POST /transactions`

```rest
POST /transactions
Authorization: Bearer TOKEN

{
  "cluster": "63000000000000000000000000000000",
  "group": "67000000000000000000000000000000",
  "epoch": "65000000000000000000000000000000",
  "generation": 1,
  "sequence": 1,
  "namespace": "payments",
  "expected_namespace": 4,
  "operations": [
    { "key": "payments:new_processor",
      "value": { "default": 0, "rollout_pct": 10, "rollout_value": 1 },
      "expected_revision": 3 },
    { "key": "payments:max_retries",
      "value": { "default": 3 },
      "expected_revision": 0, "absent_namespace_revision": 4 },
    { "key": "payments:legacy_flag", "value": null }
  ]
}
```

| Field | Meaning |
| --- | --- |
| `generation` | The open session's generation |
| `sequence` | Contiguous per-session sequence number, starting at 1 |
| `namespace` | The knobset every key must belong to |
| `expected_namespace` | Optional: require this namespace revision |
| `operations[].key` | A knob name in `namespace` |
| `operations[].value` | A [knob definition](/Detent/reference/knobs/#definitions), or `null` to delete |
| `operations[].expected_revision` | Optional: the key's current modification revision, or `0` for "absent" |
| `operations[].absent_namespace_revision` | With `expected_revision: 0`: the namespace revision the absence was observed at |

A transaction holds up to 128 operations and is atomic within its namespace.
Preconditions are evaluated against the state before the transaction. Checking
absence against a namespace revision detects delete-and-recreate races without
keeping a tombstone for every deleted key.

### Outcomes

| Outcome | Meaning | Consumes the sequence |
| --- | --- | --- |
| `applied` | Committed with a new revision | yes |
| `no_change` | Identical upsert or absent delete | yes |
| `conflict` | A precondition failed | yes |
| `capacity` | A logical limit would be exceeded | yes |
| `exhausted` | Revision space exhausted | yes |
| `result_unavailable` | The retained result for this sequence was evicted; it never executes again | n/a |
| `unknown_session`, `session_fenced`, `out_of_order` | Wrong or fenced generation, or a sequence gap | no |
| `identity_conflict` | The sequence's retained result belongs to another request: a resend with other bytes, or a `/result` digest that is not its request's | n/a |
| `invalid` | Malformed request, or wrong authority identity | no |

If the outcome can't be determined before the deadline, the request fails with
`503` and `{"error":"outcome_unknown"}`: the transaction may or may not have
committed. Retry the
**same** generation, sequence and body until you get a terminal outcome. A
retryable overload rejection before admission consumes nothing.

Responses carry the authority identity, the outcome and the resulting
revision. The last 256 results of the current generation are retained, each
with its request's digest, the SHA-256 of the exact body applied: a retry with
the same bytes returns the original outcome, a retry with other bytes returns
`identity_conflict`, and a sequence whose result was evicted returns
`result_unavailable` and never executes again. A request is its bytes at
(producer, generation, sequence): the same bytes sent twice at one sequence are
one request with one result, whoever sends them, so a producer that rebuilds a
body must rebuild it byte for byte, and exactly once rests on the sequence.

---

## `POST /read`

```json
{ "cluster": "…", "group": "…", "epoch": "…",
  "namespace": "payments", "keys": ["payments:new_processor", "payments:max_retries"] }
```

A strong read of up to 128 unique keys, behind a quorum barrier. The reply
carries the authority identity, the `namespace_revision`, the selected `knobs`
and their `key_revisions`.
Oversized selections return `reply_bound`.

## `POST /result`

```json
{ "cluster": "…", "group": "…", "epoch": "…", "generation": 1, "sequence": 7,
  "digest": "9f86d081884c7d659a2feaa0c55ad015a3bf4f1b2b0b822cd15d6c15b0f00a08" }
```

Looks up the retained outcome of one of the producer's own transactions,
behind a quorum barrier. `digest` is the SHA-256 of the transaction's
`/transactions` body, in 64 lowercase hex characters, and is required: the
outcome is answered only for that request. When the sequence's retained result
belongs to another body, the answer is `409` `identity_conflict`; a sequence
past the session's last is `out_of_order`, and an evicted one
`result_unavailable`. The digest is computed from the bytes sent, so it names a
body the authority refused unread (a `413`) as well.

---

## Sessions

[Managed agents](/Detent/guides/managed-delivery/) and relays follow namespaces over one session: three endpoints that need a bearer credential. A session binds the credential's principal and policy epoch; a session id grants no access by itself, and every followed name must be granted by the credential's namespace patterns (`403 scope_forbidden` otherwise).

| Endpoint | Request | Response |
| --- | --- | --- |
| `POST /distribution/session/open` | `profile:1`, `coding` (`raw` or `zstd`), `namespaces`, optional `cluster`, `all`, `wait_ms`, `pages`, `records` | JSON with an opaque `session` and `wait_ms`, the longest wait a next may ask |
| `POST /distribution/session/next` | `session`, `namespaces`, `seal`, optional `cluster`, `all`, `wait_ms`, `resume` | `200` frames, or a bodyless `204` when nothing changed for it within `wait_ms` |
| `POST /distribution/session/close` | `session` | Idempotent bodyless `204` |

`namespaces` lists the followed names in strictly increasing order. Each entry is `[name]` for a name the client holds no store of, `[name, incarnation, position]` for a store at that cursor under `cluster`, or `[name, incarnation, position, true]` to ask for a repair: a full copy at or above that cursor. `all` is the client's directory cursor and asks for every granted namespace as well. A next carries its own cursors, so a session holds no position. `wait_ms` is how long a next may wait for a change (default and maximum 30,000). `seal` is the seal stamp of a reader that follows seals; an agent sends 2^64-1.

A 200 next has type `application/vnd.detent.frames` and carries `X-Detent-Session`, `X-Detent-Coding` and `X-Detent-Seal`. Its body is one frame per namespace that has something to send: a full copy, the entries after the cursor, or a drop. A 204 advances no cursor and asserts no linearizable freshness.

A 409 identifies `identity_changed` or `session_busy`; 410 identifies `session_expired`. Admission pressure returns a bounded 503, and separate request lanes preserve Close capacity when nexts are full. `session_busy` means the session's previous answer has not retired yet: the session stays open, and the reader asks again after a short wait.

A strong read and a result lookup answer only at the leader; a follower answers `503 source_not_leader`. An Open and a Next answer at any voter while it holds a read lease, which its leader's appends renew every heartbeat and which ends before any other leader can be elected. The leader's answers are linearizable. A follower's are bounded-stale: each holds every write acknowledged more than about 1 second (988 ms) before it, and a session never moves backwards. A voter without a lease, cut off from its leader for about 1 second (976 ms after its last answer to it) or a leader in the 100-200 ms after its election, answers an Open `503 source_not_leader` and a Next `503 not_ready` at once, and the reader moves to another voter; a parked Next answers `503 not_ready` when its voter's lease ends. A request that reaches a voter between a write's commit and its application, which every write at a lone voter opens for a moment, waits for the application, never past the lease's end. Close needs no lease.

---

## Namespace History for Relays

A relay mirrors namespace history from a voter, or from another relay, through two routes. Both require a bearer credential whose namespace patterns grant every name asked for. A voter answers both from its own sealed history while it holds a read lease, and a relay answers them from its mirror.

| Endpoint | Request | Response |
| --- | --- | --- |
| `POST /history/layouts` | `{"namespaces": [name, ...]}` | `200`, `application/vnd.detent.layouts`: each live name's layout at the voter's latest seal, the seal in the answer's header |
| `POST /history/file` | `{"namespace": name, "name": file}`, optionally with `"offset"` and `"length"` (above 0) together | `200`, `application/octet-stream`: the bytes of a file that the namespace's layout names, or at most `length` of them from `offset`; `404` otherwise, `416 range_not_satisfiable` for an offset at or past the file's end |

A layouts answer is built from the sealed state alone, so every voter at one seal gives the same bytes. A relay never adopts an answer at an older seal than it holds. A voter without a read lease, as for a session, answers both routes `503 not_ready`, so a reader stops following a voter cut off from the quorum within about 1 second and reads another. Both routes answer `503 history_unavailable` until positions are enabled and the history is sealed; a layouts request makes the leader propose the enabling entry, as a session does. A whole file larger than the reply bound answers `413 reply_bound`; a range answers at most the reply bound, so a reader reads any file in ranges and resumes from the bytes it holds.

---

## Limits

| Limit | Value |
| --- | --- |
| Live knobs | 500,000 |
| Namespaces | 4,096 |
| Producers | 1,024 |
| Operations per transaction | 128 |
| Canonical request size | 256 KiB |
| Definition size | 16 KiB |
| Overrides per definition | 256 |
| Admitted requests per producer | 16 |
| Outstanding transactions per producer | 1 |
| Request slots | 1,024 |
| Aggregate body reservation | 16 MiB |
| Producers grouped into one Raft entry | 64, within 5 ms |

Health adds `knobs` (the applied authority state size), `frames_sessions`, `frames_answers`, `frames_idle`, `frames_held_back` and `frames_errors`. A parked next submits no work until an applied revision makes an answer available. A `204` response carries no publication cursor or freshness guarantee.

# cli-set review: design

Commit: 9b16d641
Verdict: CHANGES
Date: 2026-12-23

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

This reviews converge ruling D253 as amended on 2026-12-23: 401 and 403 keep the request, and every
other 4xx except a conflict clears it. Detent:9b16d641 implements the amended rule (code in
Detent:7585748d and Detent:03318c36): one answer table in `producer.cc` and the Answers table in
`docs/mechanisms/producer-state.md`. The server side is http-early-reply-drain at http:9ba985a. I
was briefed on the ruling at Detent:fc1a861c and ran my first probe there. The coordinator then
asked for a review of the amended rule, so the commit reviewed is the round that implements it.

## Evidence I relied on

- The correctness review at Detent:fc1a861c and its probe 261223-051945-437498 (`race413`). On
  macOS at fc1a861c, a 600 KB or 1 MB body loses the real authority's early 413 to a reset.
- Fix round 2's own jobs: I did not rerun them, and I did not judge the code beyond the rule.
  CI and the round's jobs at 9b16d641 are the correctness lens's to read.

## What I checked myself

Scripts are in `.scratch/detent/review-cli-set-design/` in the home checkout. `run.sh [CASE...]`
builds Release in the job's checkout and runs `probe.py` on test_set's fixture. I read every log
line. I submitted the jobs without `--quest`: my first submission, 261223-074433-f9d199, was
cancelled when the contributor queued cli-set's next job.

- Probe 261223-082938-75fc84 at Detent:9b16d641, the amended rule:
  1. `resend_refusal` (real founded authority) fails both checks.
     - Setup: `svc:a` is set at sequence 2 and applied. The twin is killed at `answered`, so the
       request is kept.
     - The authority restarts with the producer's grants narrowed (`namespaces: ["other"]`). The
       resend of sequence 2 is answered `400 {"error":"invalid_request","detail":"unauthorized
       namespace"}`. That is `refused`, so the request is cleared and the state becomes
       `{generation 1, sequence 1}`. The command prints "refused".
     - With the grants back, `detent get svc:a` reads 2: the value it reported refused was
       applied.
     - The next set takes sequence 2 again and gets `identity_conflict ... give the credential a
       new producer name`.
     This is exactly the harm the amendment names for 401 and 403, reached through a 400 that
     refuses the credential's grants, not the bytes (D1).
  2. `resend_401`: the same steps with the token rotated. The resend gets 401 and is kept, exit 1.
     With the token back, the resend gets its receipt (`applied revision=2`) and the next set
     applies (revision 3). Every check passes, so the amendment closes the 401 and 403 site.
  3. `restart_limits`: a restart whose configuration sets `request_bytes` to 131072 exits 1 with
     "application_limits.request_bytes 131072 differs from the recorded 262144; only keys,
     state_bytes and image_bytes rise at a restart". The original configuration then serves the
     kept request (`applied revision=2`). A cluster's `request_bytes` is one value for its life.
- Probe 261223-075036-1ab58a at Detent:fc1a861c, before the amendment:
  1. `resend_refusal` failed the same way.
  2. `resend_401` passed.
  3. `drain_model` (macOS loopback) used a stand-in TLS server that answers 413 at headers-complete
     and reads at most CAP body bytes before it closes, 5 tries per cell:

     | CAP \ body | 100 KB | 200 KB | 250 KB | 600 KB |
     |---|---|---|---|---|
     | whole body | 413 ×5 | 413 ×5 | 413 ×5 | 413 ×5 |
     | 4 KiB | 413 ×5 | 413 ×5 | 413 ×5 | 75 ×5 |
     | none | 413 ×5 | 413 ×5 | 413 ×4, 75 ×1 | 75 ×5 |

     A reply reaches the producer only if the server takes nearly the whole body: `exchange`
     writes everything before it reads (`http_client.h:67-78`). The drain must therefore cover the
     producer's bound.
  4. Its `restart_limits` used `request_bytes` 1024, below `definition_bytes`. That failed
     validation (N4), so the case was rerun with a valid value at 9b16d641 above.
- By reading:
  1. `producer.cc:305` `without_status` and producer-state.md's Answers table. The table's premise
     is that any other 4xx "refuses the bytes before a proposal, as on every resend".
  2. `service.cc:309`, `:331`, `:356` and `:367`: the grants check, `check(...allows(namespace),
     "unauthorized namespace")`, becomes 400 `invalid_request` (`service.cc:675-681`). Grants are
     the credential's, from the secrets file at start.
  3. `service.cc:145-174` and `:395-399`: 401 and 403 at headers-complete, and `429
     producer_busy`, which the table now retries.
  4. http:9ba985a's `linger` and `linger_bytes`, and `connection.h`'s rejected path. The drain
     sends close_notify, half-closes, and discards ciphertext at the TCP socket. Its cap is
     `max(max_body, Limits{}.max_body)`, at least 16 MiB. Its time bounds are `inactivity_timeout`
     and the request's deadline, and it ends on `stop`. The admission lease is released before it
     runs, because the lease is scoped to the `try`.

## Answers

1. **Does the design end the class?**
   - Yes for the class as ruled. Every answer is one row, and each row is terminal or retriable.
     Retry stops at the deadline with exit 75. A kept request waits on the credential, CA or
     endpoint, which the operator changes, and then gets an answer.
   - Transport failures other than a reset (connect, handshake, write, read, the attempt's
     deadline) retry the same bytes, as `AUTHORITY_ARCHITECTURE.md:101` requires.
   - An authority gone for good ends at 75 on every set. A new founding is a new cluster and a new
     state file (N1).
   - A restart with other limits cannot change `request_bytes` (75fc84 `restart_limits`).
   - A founding with a lowered `request_bytes` refuses early. http's drain reads up to 16 MiB,
     far over the producer's 256 KiB bound, so the 413 arrives at any founding.
   - One instance survives in the amendment's own terms: a refusal of the credential sent as 400
     (D1).
2. **Is a lingering close the right server fix?** Yes. It is RFC 9112 §9.6's remedy, and http:9ba985a
   is bounded and safe under TLS.
   - Byte cap: 16 MiB, or `max_body` when larger, so refusing never reads more than accepting
     could.
   - Time bounds: inactivity, the request deadline, and `stop` within the shutdown grace.
   - TLS: close_notify, then a FIN, and ciphertext is discarded without being decrypted.
   - Reservations: neither the admission lease nor a body reservation is held while it drains.

   A client that keeps sending holds one connection slot. It does so for at most the request
   deadline, because the authority turns inactivity off (`main.cc:447-451`), and it holds one
   64 KiB discard buffer. A slow body under the cap already costs that much (N2).
3. **Does clearing every 4xx except a conflict, 401 and 403 keep exactly-once?**
   - Nothing applies twice.
   - A refusal can still clear an applied request whenever the 4xx depends on something other
     than the bytes. The authority's grants check is one: it answers 400 (D1).
   - With 409 and 429 retried, an in-run resend that meets `producer_busy` while attempt 1 is in
     flight is resent, as it must be.
4. **Is the producer's bound one mechanism or a second rule?** At 9b16d641 the bound is
   `kRequestBytes` = 262144, equal to `Limits{}.request_bytes` and pinned by `test_set_bound`.
   - It is no longer coupled to the drain: 256 KiB is far under 16 MiB.
   - It is still a second constant for one limit. A founding configured above 256 KiB has bodies
     the authority accepts but `detent set` refuses (N3).
   - `request_bytes` is fixed for a cluster's life, so the authority could supply the exact value
     instead (in `producer.json`, or in `/open`'s reply). That is a simplification, not a defect.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| D1 | yes | defect | this branch | The table assumes every 4xx other than 401, 403 and 409 refuses the bytes, so it is the same on every resend (`producer.cc:305`, producer-state.md Answers). The authority's grants check refuses the credential, not the bytes, and answers 400 `invalid_request` "unauthorized namespace" (`service.cc:309`, `:331`, `:356`, `:367`, mapped at `:675-681`). Take a kept request an earlier attempt applied, then a restart with the producer's grants narrowed. The resend is cleared with `sequence` unchanged and reported refused, and once the grants return, the next set gives the applied sequence to a new body: `identity_conflict`, then a forced new producer name. That is the harm the amendment names for 401 and 403. | 75fc84 `resend_refusal`: FAIL both checks, `get` reads the value reported refused, the next set gets `identity_conflict`; also 1ab58a at fc1a861c. `resend_401`: PASS. | Recommended: the authority answers its grants check as 403 (`{"error":"namespace_forbidden"}`), so "401 and 403 refuse the credential, every other 4xx the bytes" holds as written. `service.cc` is outside cli-set's set, so the lead routes it, and the agent's reads of a denied namespace see the same 403. Alternative inside producer.cc: keep a 400 whose detail is `unauthorized namespace`, matching on a string. Test: `resend_refusal` as a test_set case against the founded authority, with a fails-without job at 9b16d641, where it fails today. | terminal-outcome classification | |
| D2 | no | gap | this branch | Closed by http:9ba985a. The producer reads a reply only after writing its whole body (`http_client.h:67-78`), so the drain's cap must cover the producer's bound. `linger_bytes` is at least 16 MiB at any `max_body`, against a bound of 256 KiB. The relation is http's documented contract (TRANSPORT.md), not a Detent test. | 1ab58a `drain_model`; http:9ba985a `connection_io.h` `linger_bytes` | Optional: one sentence in producer-state.md naming the relation, beside the http_lib pin. | terminal-outcome classification | |
| N1 | no | nit | this branch | An authority gone for good leaves `S/producer/<cluster>` orphaned with its kept request. A new founding is another cluster, so nothing is wedged, but producer-state.md does not say so. | `producer.cc` state path `location / credential.cluster` | One sentence in producer-state.md. | terminal-outcome classification | |
| N2 | no | nit | main | For http-early-reply-drain's reviewer. With the authority's inactivity timeout off (`main.cc:447-451`), a stalled client lingers until `request_timeout`, holding a slot and a 64 KiB discard buffer. A slow body under the cap already costs as much. | http:9ba985a `linger` | None needed. Optionally a linger bound of its own, such as Apache's 2 s per read. | early refusal delivery | |
| N3 | no | gap | this branch | The bound refuses, before saving, a body between 256 KiB and a founding's larger `request_bytes`, which the authority accepts. This narrows what `detent set` can publish, so it is the owner's call. Options: (1) keep it, as documented; (2) take the exact bound from the authority, since `request_bytes` is fixed for the cluster's life (75fc84 `restart_limits`), through `producer.json` or `/open`'s reply. | `producer.hh` `kRequestBytes`; `state.cc:23-24` (up to 16 MiB) | Owner's call. | producer bound | |
| N4 | no | nit | main | A restart whose `application_limits` fail validation exits 1 with only `invalid authority limits`, naming neither the field nor the rule. | 1ab58a `restart_limits`, `request_bytes` 1024 below `definition_bytes` | Name the field, as `admit_limits` does (`state_codec.cc:23-27`). Hunt candidate. | operator messages | |

D1 is in the class the earlier rounds had. Its invariant: a refusal clears a resent request only
when nothing but the bytes can cause it.

## Not run

- `429 producer_busy` against the real authority on an in-run resend (an attempt still in flight
  past the 10 s attempt bound). The table retries it (`producer.cc:305`), and I read it rather than
  ran it.
- test_set's reset-mode `Endpoint` row ("413 at the head, then a reset", expecting cleared) on
  Linux. On macOS loopback the 413 survives a reset after a small body (1ab58a's no-drain row). On
  Linux it is CI's.
- The drain model on Linux and over a real network. D2 closes on http's 16 MiB floor whatever the
  buffering.
- I am a subagent, not a session of my own, so the session-title rule does not apply.

# namespace-s6-authority-delete review: correctness

Commit: dc397893
Verdict: CHANGES
Date: 2026-12-16

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- Native 261216-095814-7d6640 (237/237, asserts on) and pins 261216-095814-a83e33 ran at 57c6cce1;
  `git diff 57c6cce1 dc397893` touches only the journal, so they stand for this head's code.
- Grep jobs 261216-095759-204b76 (A1), 261216-095803-82d4f1 (A2), 261216-095807-030ed7 (A3) and docs
  check 261216-095812-5e8fdc, read for what their patterns cover (a fixed name list over
  `.cc/.hh/.txt/.cmake/.py/.sh` and `docs/*.md`, `site/src`), not rerun.
- CI at dc397893 was still running when I wrote this; not relied on.

## What I checked myself

Scripts in `.scratch/detent/review-namespace-s6-authority-delete-correctness/` (rerun on a fix):

- `run_head.sh` + `f4_probe.py`, job 261216-102158-448c4a (passes): one voter, S1 asks for a 22 MB
  full copy and stalls its read; S2 (no store of `small`) asks a next with `wait_ms` 0. S2 gets
  nothing for 4 s, S1 drains (200, 22,065,915 bytes), then S2 gets 200 with its frame (173 bytes).
- `run_mutant.sh` (the F4 guard at `service_runtime.cc:1404-1406` removed), job
  261216-101922-51d187 (fails as it must): S2 gets 204 after 0.006 s while S1 streams. The probe is
  deterministic: it separates fix and mutant with no timing margin. Earlier attempts
  261216-101730-40a088, 261216-101731-7f0db2, 261216-101921-9cbe55 failed on my script (startup
  funding, a missing build dir, `select` waking on TLS session tickets), not on the code.
- `run_limits.sh` + `limits_probe.py`, job 261216-101923-f5bf1f (exit 0 = finding stands): an
  authority with `delivery_limits` `records`, `string_bytes`, `overrides`, `definition_bytes` all 1
  starts and serves a 213-byte frame of 3 records with 2 overrides.
- Read: the full diff `main...dc397893`; the frames loop and owner wait at head
  (`service_runtime.cc:1320-1420`, `1790-1850`); `frames_export.cc` (F8); `plan_frames`;
  `service.cc` admission and `session()`; `session_request.cc`; relay `service.cc`; the config
  loader; health fields; site and docs pages for v1 wording.

Risk answers:

1. Removal: no route, request kind or task kind of v1 is left; `POST /v2/distribution` falls to
   the generic path and is 404 (`test_service.cc:400`, `test_distribution_service.cc:225`). The
   parser takes version 2 only (`session_request.cc:201`). `subscription_limits` keys all map to
   live fields; `SessionLimits` defaults equal the old `SubscriptionLimits`. But four
   `delivery_limits` keys only the v1 export read are still accepted and ignored (R1). No v2 path
   depended on a removed piece: `Service::Delivery` keeps only the reply pump, the ring is fed by the
   recorder, and the dropped `wake.begin_turn()` rescan is covered by `queued`/`transient`.
2. F8: fixed and tested (`frames_export.cc:18`, `test_frames_service.cc:465-471`; `plan_frames`
   sets a directory only when `from < to`, so no empty answer loops). F4: the fix is right (probe
   above), but it has no suite test and the journal's "cannot be held deterministically" is refuted
   by the probe: blocking (R3). F3: dispositioned, acceptable. F6: see R4.
3. Relay, delivery, session HTTP: unchanged for v2. The relay's dropped `version != 2` check is
   subsumed by the parser; `ordinal()` is unchanged; `fragment_count_limit` equals the old
   `encoded_update_fragment_limit` (65536); `SubscriptionPrincipal` moved, same shape.
4. Docs and site: not v2-only (R2). The A3 grep matches a name list, so prose describing the v1
   model (scope identity, exact-base delta, relay cache, poll mode) passes it.
5. Out of scope: only `tools/w5/w5_store.cc` breaks (R6).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|
| R1 | yes | defect | `delivery_limits` keys `records`, `string_bytes`, `overrides`, `definition_bytes` configured only the v1 export (main passed `options_.delivery` to it at `service_runtime.cc:2096`). At head they are parsed (`service_options.cc:198-221`) and read nowhere (only `.bytes` and `.namespaces` are), so a removed config key is accepted and ignored. | Job 261216-101923-f5bf1f; `git grep options_.delivery` at dc397893 | Drop them from `fields(...)` so they are refused as unknown (D43). Test: the loader refuses `"delivery_limits":{"records":1}` (each key), fails without. Owner alternative: enforce them on frames answers instead; keeping them silently ignored is not an option under the quest's own rule. | removed config is refused, not ignored | "" |
| R2 | yes | defect | A3 is not met: user-facing pages still describe the v1 delivery model. Site: `architecture/delivery.md:12-38` (frozen scoped capture, exact-base delta, scope identity, base cursor), `architecture.md:32`, `architecture/relay.md:25-27,37,46-49` and When step 3 (a 64-edge/64 MiB cache serving snapshot or delta, "subscription mode"; `UpdateCache` is deleted by this quest), `guides/managed-delivery.md:7,17,32-33` (scope identity binds readers), `operations/authority.md:69`. Docs: `ACTORS.md:76,84,95,114,156` (relay cache, cursor of identity, scope and revision), `USAGE.md:175,203` ("Polling already performs quorum reads"), `207` ("Both polling and subscription delivery"). | file:line at dc397893; A3 grep job 261216-095807-030ed7 cmd | Rewrite these for W5 sessions (per-namespace cursors, frames, the relay's mirror). Extend the A3 grep with `scope identity`, `exact-base delta`, `base cursor`, `subscription mode`, `snapshot or delta`, `recent edges`, `[Pp]olling`, and rerun it at main (fails) and at the fix (passes). | docs describe only v2 sessions | "" |
| R3 | yes | gap | F4 is fixed in code (`service_runtime.cc:1404-1406`) with no suite test. A deterministic test exists: my probe passes at head and fails at the guard's removal (204 in 6 ms). | Jobs 261216-102158-448c4a (pass), 261216-101922-51d187 (mutant fails) | Add `f4_probe.py`'s scenario to the suite (a Python test against `detent-authority`, or a stalled raw TLS client in `test_frames_service.cc`): S2's next during S1's stalled answer is not 204 and gets its frame once the slot frees. Fails-without job: the guard removed. | a next is never idled unseen | "" |
| R4 | no | gap | F6's wide-seal phase (`test_authority_frames_service_wide_seal`, seal 8) only re-asserts `entries >= 1` (`test_frames_service.cc:429`); that the Entries tier got more answers is printed to stdout, hidden on pass, and not in the evidence. | `test_frames_service.cc:398-431`; native log shows pass only | Assert a floor for the wide-seal run (for example `entries >= 4` when argv[2] is given). | F6 tier coverage | "" |
| R5 | no | nit | Developer docs name removed code as present: `docs/mechanisms/authority-reply.md:45` cites deleted `test_distribution_ownership.cc`; `docs/RELAY_ARCHITECTURE.md:76,80,84,86,96,100,135,152` (PublicationWindow, SnapshotExportEncoder, DeliveryExport, EncodedUpdate, UpdateCache, SessionTable, Subscriptions); `docs/design/http-coroutines.md:242` lists `/v2/distribution`. | file:line | Drop the citation; mark or trim the stage-log paragraphs. | docs name only live code | "" |
| R6 | no | gap | `tools/w5/w5_store.cc:5,8` includes the deleted `encoded_update.hh` and `update_cache.hh` and no longer compiles; `docs/perf/pin-wave-w5.sh` drives it. The lead routed the codec's tooling to v1-codec-removal, but that quest should know these two headers are already gone (it must port or delete w5_store, not only the codec). Stray `tools/w5/.store_head.tmp`, `.store_stage.tmp` predate this quest. | file:line | Note it in v1-codec-removal's quest file. | out-of-scope dependency | "" |
| R7 | no | nit | The CHANGELOG says a non-version-2 body is `400 invalid_request`; only the parser test covers the refusal (`test_session_request.cc`), with no authority or relay request asserting the 400. | `CHANGELOG.md:9-11` | One request with `"version":1` in `test_frames_service.cc` asserting 400. | | "" |
| R8 | no | nit | F4's chosen semantics: a slow reader now holds every other unseen next until the slot frees or that next's own deadline (`503 outcome_unknown`), and `frames_tasks`' swap-remove lets a later arrival take the slot first. Correct (no false 204), but the latency coupling F4 named remains; the cutover review's alternatives (look without encoding, or 503 busy) are the owner's call, keeping this one included. | `service_runtime.cc:1321-1336,1404` | None required. | | "" |

## Not run

- CI at dc397893 (running at review time), sanitizers, Linux.
- No stress of F4 with many sessions or with continuous writes; the probe forces one interleaving.
- F3's capacity question (a 5M-key bootstrap against the ledger) is the capacity run's, not measured.
- I did not audit dated stage logs (`docs/IMPLEMENTATION.md`, `docs/status`, `docs/dev/docs-site-audit.md`, benchmark JSON) beyond R5.

# namespace-s6-authority-delete: journal

State: waiting on jobs 261216-110638-5f02cb 261216-110638-2d71cd 261216-110645-32a6f2 261216-110647-b9354a 261216-110649-6e48bb 261216-110651-71bc40 261216-110653-b01272
Quest: .campaign/detent/quests/namespace-s6-authority-delete.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Removed (all committed on the branch): the one-shot route `POST /v2/distribution`; the v1 session
  body (parser, `RequestKind::Distribution`, `SessionRequest`'s v1 fields, `update_headers`,
  `SessionHeaders`); the authority's v1 loop in `service_runtime.cc` (session slots, authorization
  queues, `DeliverySlot`, legacy control retirement, v1 health counters); `AuthorizedScope`
  (`export_scope.*`), `ExportCapture`, `SnapshotExportEncoder`, `DeltaExport`, `DeliveryExport`,
  `export_reset.hh`, `Subscriptions` (`subscription.*`), `authority::NamespaceCursor` (the authority
  uses `distribution::NamespaceCursor`); in `detent_distribution`: `SessionTable`
  (`session_table.hh`), `PublicationWindow`, `UpdateCache`, `EncodedUpdate`; `SubscriptionPrincipal`
  moved to `subscription_admission.hh` (the relay's); `fragment_count_limit` replaces
  `encoded_update_fragment_limit`. Tests removed with them: test_export_scope, _export_capture,
  _export_encoder, _delta_export, _delivery_export, _subscription, _distribution_ownership,
  test_distribution_encoded_update, test_distribution_session_table. test_distribution_service,
  test_service, test_session_request, test_reply_pump, test_persistent_map_bytes keep their v2 / state
  halves; test_service and test_distribution_service assert `POST /v2/distribution` is 404.
- Docs: site `reference/http-api/authority.md` now describes W5 sessions only; AUTHORITY_EXPORT.md and
  SUBSCRIPTIONS_ARCHITECTURE.md deleted; ACTORS, USAGE, RELAY, SCALING, DELIVERY_INTEGRATION and the
  site's faq, relay and configuration pages no longer name poll mode or `delivery_mode`; CHANGELOG
  entry. Dated stage logs (IMPLEMENTATION.md, docs/status, reviews, measurements) keep their history.
- Review findings (namespace-s6-cutover correctness review), dispositions below under "F3 F4 F6 F8".

## Ruling: docs check exceptions

tests/docs/{rule,docs}_exceptions.txt updated (outside the file set): the reworded RELAY_ARCHITECTURE line, and two source-only error exceptions that went stale when the v1 session errors left.

## Next

1. `campaign verify` and the fix-round jobs (Evidence), then the lead's re-review.

## Blocked on

- R1's sweep found one consumer outside the file set: `tests/detent_system/presets/capacity-5000000.json`
  puts `"records": 5000000` in its `delivery` table, and `tests/detent_system/authority.py:164` sends the table
  to the authority as `delivery_limits`, which now refuses `records`. Only manual fleet runs
  (`run_fleet.py --capacity-config`) read it; no ctest does. Recommend: extend the file set by
  `tests/detent_system/presets/capacity-5000000.json` and drop `records` from its `delivery` table
  (`capacity.py` requires only `image.records`). The dated scripts under `docs/perf` and
  `docs/measurements` that add `string_bytes` run at their own old trees and stay as measured.

## Evidence

Round 5 (head 0b81be31). Earlier rounds failed on the F4 test itself (request shape; then a 120 s ctest timeout under load, now a 14 MB copy and a 300 s bound), once on a stale docs exception; each fixed. Round 3 at a8caea5f showed both mutants fail on their own check: 261216-104746-8633ba ("unknown or duplicate field" assert), 261216-104748-5c3e66 ("S2's next ... got 204 after 0.004 s while S1 streamed").

| Criterion | Evidence |
|---|---|
| A1 | 261216-110638-5f02cb (native, asserts on, includes R1/R3/R4/R7 tests), 261216-110638-2d71cd (pins); fails without: R1 261216-110645-32a6f2 (keys accepted), R3 261216-110647-b9354a (F4 guard removed) |
| A2 | 261216-095803-82d4f1 (authority half, per the lead's ruling, code unchanged); fails without: 261216-095805-7eb635 |
| A3 | 261216-110649-6e48bb (grep with the review's phrases), 261216-110653-b01272 (docs check); fails without: 261216-110651-71bc40 (same grep at main cfd04383) |

## Fix round (review dc397893, CHANGES)

- R1 (blocking) fixed in `service_options.cc`: `delivery_limits` keeps `heap_bytes`, `wire_bytes`,
  `namespaces`, `timeout_ms`; `records`, `string_bytes`, `overrides`, `definition_bytes` are refused
  (`unknown or duplicate field`). Test: `test_service.cc` refuses each key and loads the four live keys to
  their values; fails-without is `test_service_mutant_delivery_keys.patch`. Class: a configuration key
  parsed but read nowhere. Sweep (every `fields(...)` list, each key traced to a reader):
  authority top level, `application_limits`, `retained_state`, `journal_limits`, `consensus_limits`,
  `subscription_limits` (every key feeds `SessionLimits`, `RequestAdmission` or `subscription_wait`),
  voters, TLS, credentials: live. `delivery_limits`: four dead, removed. Relay `configuration.cc`
  (host, mirror, `service_limits`, credentials): live. Delivery `configuration.cc` (managed keys): live;
  its `image_limits` `records`, `namespaces`, `string_bytes`, `overrides` feed `view_limits`, `wire_bytes`
  and `decoded_bytes` the frames decoder; `definition_bytes` reaches only the v1 codec's `Limits`, which
  quest v1-codec-removal deletes (not dead through this quest). `session_request.cc`: every key read.
  Sites with a value-checking test: the four refusals plus the four accepted keys, in one test.
- R2 (blocking): the pages the review named, plus `how-it-works.md`, `snapshot-format.md`, `agent.md`,
  `about.md`, `shell-and-agent.md`, `durable-relay.md`, `reference/configuration.md`, `docs/HOW_IT_WORKS.md`,
  `docs/CAPACITY_RUNTIME.md` now describe per-namespace cursors, frames and the relay's mirror (also dropped
  the stale "compacted blocks are designed, not built" line). The A3 grep (`grep_a3c.sh`) adds scope
  identity, exact-base, base cursor, subscription mode, snapshot or delta(s), recent edges, update cache,
  64-edge/64 recent, polling and subscription, polling already, subscription delivery, frozen scoped, scoped
  capture, relay bundle, over the user-facing pages (site, README, ACTORS, USAGE, HOW_IT_WORKS, RELAY,
  SCALING, SERVICES, CAPACITY_RUNTIME, mechanisms). Left as history, outside it: dated architecture
  docs, `docs/mechanisms/{trusted-restart,teardown,bound-port-report}.md` still say relay `bundle` (not v1
  sessions; the lead may extend).
- R3 (blocking gap): `tests/detent_authority/test_frames_next_slot.py` (ctest `test_authority_frames_next_slot`):
  S1 stalls a 14 MB full copy, S2's next (wait_ms 0) gets no answer for 3 s, then its frame once S1
  drains. Fails-without: `test_frames_next_slot_mutant_no_look.patch` (guard removed) through `test_mutant.sh`.
  Class: a next is never idled unseen. Sites: the one idle answer site (`service_runtime.cc` frames loop);
  `held_back` is the other gate and is covered by the frames and idle suites.
- R4: wide-seal run asserts `entries >= 4` (6 measured, default run 1). R5: dropped the
  `test_distribution_ownership.cc` citation; `/v2/distribution` out of the http-coroutines route table;
  `RELAY_ARCHITECTURE.md` carries a HISTORY banner naming the deleted code. R7: every session route refuses
  a `"version":1` body with `400 invalid_request` (`test_frames_service.cc`). R6: v1-codec-removal's
  (lead noted). R8: the owner's.

## F3 F4 F6 F8 (namespace-s6-cutover correctness review)

- F8 fixed: `FramesExport` marked an answer empty when the directory move had no granted entry, so
  an `all` client never advanced its directory cursor (`frames_export.cc`, `empty_ = !directory`).
  Test: `test_authority_frames_service` now writes an ungranted namespace and requires a 200 whose
  directory update has no entries, `to` above the client's cursor and no frame.
- F4 known gap for the reviewer: fixed in code, with no dedicated test. F4 fixed in code: a next whose wait elapsed while another answer streamed got 204 unseen; it now
  waits for the answer slot and is looked at first (`service_runtime.cc`, the `framing &&
  task.looked != applied` guard before the idle answer), ending in `outcome_unknown` only at its own
  deadline. No dedicated test: it needs a client that stalls its read while a second session asks,
  which the HTTP fixture cannot hold deterministically; the existing frames, relay and idle suites
  cover the unchanged paths.
- F6: `test_authority_frames_service_wide_seal` reruns the HTTP oracle with `seal_transactions` 8
  (was 3) so more answers fall in the Entries tier; result in the Evidence below.
- F3 dispositioned, no change: a session answer is encoded whole into ledger chunks before headers
  (`frames_export.cc` `step`), refused past `delivery.bytes` with `length_error` -> 503, and a ledger
  smaller than the answer fails the same way (`frames_errors`). The ledger's other tenant F3 named,
  v1 captures, is gone with this quest; the ring's `ChangeHistory` remains. Whether a 5M-key
  bootstrap fits is the capacity run's question (design review F7), not measured here.

## Result

The table under Evidence stands for the round-2 head; round 1's jobs are in `campaign job list`.

## Rulings I made

- Lead ruling (A2 scope, option b): A2 claims the authority's half only (quest file at Detent:cfd04383).
  The internal v1 snapshot/delta codec, the old `Cursor` and their fixtures move to the post-release quest
  v1-codec-removal (not installed, so not a released surface). tools/w5/w5_store.cc and
  benchmarks/{capture_production_wire.py,resource_qualification.sh} (past qualification tooling, not
  built or run by the gates) still name the codec and the deleted test_encoded_update.cc; they go there too.

- `SubscriptionRequests` (v2 request admission), the `subscription_limits` config key and
  `ServiceOptions::subscriptions` (now `SessionLimits`) stay: they configure W5 sessions, and renaming
  a config key is a user-visible change outside this quest.
- The parser still requires `"version": 2` on session bodies; D190 removes the field.
- Health keeps `distribution_export_expired/disconnected/limits` (the frames answer's counters) and
  drops the v1-only `delivery_captures`, `subscription_*` and `distribution_export_records/strings/
  wire/counted/errors`.
- test_distribution_ownership's v1 idle/poll-publisher/held-header/large-scope runs are deleted with
  the v1 sessions; the W5 idle behaviour is covered by test_authority_multi_voter_idle and
  test_authority_frames_service.
- The `quiet`-free build job (`bash -c cmake ... -k 0`) compiles every target; evidence uses
  `campaign verify`.

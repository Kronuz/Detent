# namespace-s6-authority-delete: journal

State: ready for review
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

1. Evidence jobs (see Evidence) run at this head; then the lead's review and landing.

## Blocked on

nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | grep 261216-093713-e82b04 (head, done exit 0); main 261216-093715-251cc7 (--fails-without, queued); suites: native 261216-093728-a5586e (running), pins 261216-093728-38854b (done) |
| A2 | grep 261216-093717-217308 (head), main 261216-093719-f479e0 (--fails-without); authority half only, see Blocked on |
| A3 | grep 261216-093721-f9ef1b (head), main 261216-093724-396132 (--fails-without); docs check 261216-093726-ae6ca6 |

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

<pending>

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

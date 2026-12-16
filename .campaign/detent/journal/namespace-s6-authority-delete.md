# namespace-s6-authority-delete: journal

State: waiting on jobs 261216-093713-e82b04 261216-093715-251cc7 261216-093717-217308 261216-093719-f479e0 261216-093721-f9ef1b 261216-093724-396132 261216-093726-ae6ca6 261216-093728-a5586e 261216-093728-38854b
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

## Next

0. Jobs queue behind native in the quest slot (up to 2 h): read the evidence jobs above first, then rerun `campaign brief`.
   The grep scripts are `.scratch/grep_a{1,2,3}.sh` (run inline by the jobs).

1. Build at the head (261216-092626-8ce33b), fix what it shows, then `campaign verify` (native + pins)
   and the grep jobs (A1, A2 authority half, A3).
2. Blocked on: the old `Cursor` and the v1 snapshot/delta wire codec (below).

## Blocked on

lead: A2's "the old `Cursor` is gone" reaches past this quest's file set. `Cursor` still lives in
`include/detent/cursor.hh` because `distribution::SnapshotDecoder` / `DeltaDecoder` (the v1 wire
codec, `protocol.cc`) and `SnapshotEncoder` / `DeltaEncoder` / `SnapshotSource` / `DeltaSource`
carry it, and ValidatedSnapshot / ValidatedDelta hold it (`FrameInput` fills both `cursor_` and
`namespace_cursor_` through `frame_cursor`). Production reads them only through `FrameInput` (W6);
the v1 codec is used as a fixture by about 25 files outside the set: src/detent_testing/
generation_writer.cc; tests/detent_local (snapshot_fixture, applied_delta_fixture,
paged_progress_fixture, dense_graph_fixture, test_dense_fullbuild, test_paged_cursor,
test_identity_reset, test_disk_store, test_paged_snapshot_plan/builder, test_paged_root_reclaim,
test_delta_plan_moved_definitions/scaling_warm, test_state_equivalence, test_warm_semantic_bounds,
test_paged_delta_plan); tests/detent_distribution (test_snapshot, test_delta, storage_failure_fixture);
tests/detent_agent/test_agent_catch_up, tests/detent_relay/delta_scenarios.hh, tests/detent_system
(first_read_export, test_scale_corpus, mixed_oracle), tests/detent_delivery/probe_fixture.hh;
benchmarks (paged_recovery_bench, paged_snapshot_bench, delta_decode_bench, local_corpus.hh,
capture_production_wire.py, resource_qualification.sh); tools/w5/w5_store.cc. `UpdateKind::Progress`
is produced only by the v1 DeltaDecoder, so `paged_plan.cc`'s progress branch and
`test_paged_progress_recovery` go with it. Options: (a) extend this quest's file set and run the
migration here (replace each fixture with a `FrameInput`-built snapshot/delta, delete the codec,
`Cursor`, `frame_cursor`, `namespace_cursor(const Cursor&)`); (b) land what is done, with A2 claiming
only the authority half, and open a follow-up quest for the codec and its fixtures. Recommendation:
(b): the authority and wire deletion is complete and independently landable, api-unprefixed can
start on it, and the codec migration touches the local layer's tests and benchmarks, which is a
different review surface.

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
- F4 fixed in code: a next whose wait elapsed while another answer streamed got 204 unseen; it now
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

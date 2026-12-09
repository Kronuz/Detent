# Post-release major-bump audit (D209)

Read-only audit of every after-release quest, the open hunt rows and the uncovered later stages
against rc5's frozen list (`docs/design/release-candidate.md` D3 and D5 on
`quest/detent/rc5-release-candidate` at Detent:67552dbb) and D204 ("release 1 marks nothing
unstable"). Code read at main Detent:d58bdb90, consensus:1c52e44 and journal:c0e0e75 (Detent's
pins). Citations without a repository prefix are Detent at main.

## Summary

Of the 24 quests, 16 touch no frozen surface, 5 are Minor, 1 is Major and 2 are Unknown. The
Major is `detent-on-drivers`: the consensus `Driver` runs only over a `journal::Host`
(one directory per host, `RJHL0001`/`RJGT0001`/`RFTW0002`), while release 1's voters run a
`Worker` over a per-group journal, so the quest changes the voter directory's stored format and
says nothing about opening a release-1 directory. D5 can absorb it only through its
pinned-library route: release 2 migrates a stamp-2 directory and stamps 3, and release 1 refuses
3 at the stamp. That needs no code before the tag, but the quest must be amended. If the owner
wants a working one-release rollback instead of a refusal, the narrower before-tag piece is to put
release 1's voters on the host layout (`Worker(Host&, group, ...)`). Three cross-cutting findings
matter more than any single quest:

1. Release 1 refuses unknown configuration keys, and D9 case 3 runs PREV's configuration parser
   on HEAD's corpus. So every configuration key added after the tag fails D9, and a rollback
   with that key in the file does not start. D5 needs a configuration rule before the tag. It is
   a documentation change.
2. rc5's D3 still lists the C++ API, the bindings, `--status` text and the voter peer protocol as
   "not frozen" (`release-candidate.md:116-124`), against D204.
3. The voter peer protocol changes after release (Peers `DTHL0001` to host transport
   `DTHL0003`). D5's coordinated voter restart absorbs the change. D9 case 4 also requires the
   PREV voter to refuse "naming both versions", and release 1's refusal names neither, so the
   refusal text is a small before-tag piece.

## Frozen-surface reading

- D204 makes D3's "Not frozen in release 1" list (`release-candidate.md:116-124`) frozen. This
  audit treats the installed C++ API (`include/detent/reader.hh`, `include/detent_testing/*`,
  `src/detent_testing/CMakeLists.txt:26-35`), the Python and Rust bindings and the voter peer
  protocol as frozen. Internal headers under `include/` are not installed, so they are not API.
- The voter peer protocol is frozen under D5's order: voters restart together
  (`release-candidate.md:144-147`). Mixed versions must refuse, naming both versions, and never
  diverge (D9 case 4, `:245-246`). A protocol change is therefore Minor when mixed voters refuse.
- Pinned-library formats follow D5's F4 rule (`:168-176`): a two-step inside the library, or a
  `storage_format` bump refused at the stamp (`service_runtime.cc:87-96,238-245`, called at
  `:949`).

## Quests

| Quest | Class | Surface | Evidence | What to do |
|---|---|---|---|---|
| detent-on-drivers | **Major** (as written) | Authority stored format: "journal and consensus files at their pins" (`release-candidate.md:108`) | Release 1 voters: `Worker(io_, ...)` over a per-group journal (`src/detent_authority/node.cc:104-107`, consensus `include/consensus/worker.h:106-119`). The Driver needs `Seams::host`, a `journal::Host&` (consensus `driver.h:97-100`). A Host group's batches and checkpoints go to the loop's turn log (`worker.h:120-126`). The host directory is `layout` `RJHL0001`, `groups-*` `RJGT0001`, `l*-turns-*` `RFTW0002` and `g*-artifact-*` (journal `include/journal/host.h:23-31`, `docs/design/host-layout.md`). Its lock is directory-only and writes no file (`host-layout.md`, "The lock"). The quest's A1-A3 (quest file lines 9-12) have no criterion for a release-1 directory. D9's forward case (`release-candidate.md:234-236`) then fails. | Amend the quest before it starts. Release 2 opens a stamp-2 per-group directory and migrates it into the host layout under `both` locks (CONSOLIDATION_RESPONSE.md:22-24), crash-tested at every step. It stamps 3, and release 1 refuses 3 at the stamp with the directory unchanged. That makes the quest Minor under D5's F4 route, and the rollback is a named refusal. Before-tag alternative, for a working rollback: release 1's voters run `Worker(Host&, group, ...)`, so the host layout is release 1's format (D208 Q3b's reasoning). The voter-protocol half is under worker-pump-removal. |
| worker-pump-removal | Minor | Voter peer protocol: Peers hello `DTHL0001` (consensus `transport/hello.h:24,33`), fetch lane `DTFT0001` (`transport/fetch.h:43`) | Detent's voters use `Peers<Node>` (`src/detent_authority/peers.hh:3,9`, `service_runtime.cc:1013`). The host transport's hello is `DTHL0003` at 180 bytes (`node_hello.h:37,97-100`). Peers reads 120 bytes and refuses a non-`DTHL0001` hello as "invalid peer hello frame" (`session.h:126-132`, `hello.h:33`): it refuses but names no version. A4 (`certificate_sha256`) moved before the tag (D208). The quest needs detent-on-drivers first, because the Node uses the pump (`node.cc:208,244,368,400,429,732`). | Steps: (1) release 2's voters move to the host transport and the lane fetch in one coordinated restart (D5 order); (2) a mixed group refuses at the hello. **Before-tag piece:** release 1's Peers names the received magic and its own (`DTHL0001`) when it refuses a hello. consensus-peers-spki already changes Peers before the tag. rc5 quest 4's peer case scripts a `DTHL0003` dial. Without this piece, D9 case 4 cannot pass at release 2. |
| detent-multicast-seeds | Minor | Configuration keys; new datagram protocol | No multicast seeding in Detent today (the only hits are IP checks, `service_options.cc:13-19,328`). The quest adds an off switch, makes `voters`/upstreams optional ("no flags", quest lines 9-15) and adds advertisement datagrams. Config refuses unknown keys (`src/detent_cli/config.cc:153`, `service_options.cc:84`, `src/detent_delivery/configuration.cc:26`, `src/detent_relay/configuration.cc:33`). | Additive, once cross-cutting X1 is settled; otherwise the new key fails D9 case 3. Decide before it starts whether an upgraded release-1 configuration (voters and upstreams listed) starts advertising. Recommend advertising only when no seeds are configured, so release-1 configurations behave as before. |
| rc1-integration | Minor | A1: agent-store and mirror owner lock; A2: same transition as detent-on-drivers | Release 1 takes the file lock (`src/detent_local/agent_store.cc:208`, `src/detent_relay/mirror.cc:125-126`). CL-2's `both` takes the directory lock, then the same `owner.lock` (`docs/CONSOLIDATION_RESPONSE.md:10,24`), so releases 1 and 2 still exclude each other. A2 already requires "old-state recovery, mixed-version refusal and rollback qualification" (quest line 10; `docs/RELEASE_PLAN.md` Consensus/journal row). A3 (logs) and A4 (footprint) touch nothing frozen. | A1: one step, no byte change. A2: fold it into detent-on-drivers' amendment, since both quests describe the same transition. |
| rc2-client-performance | Minor | A6 only: agent-store layout, if the capsule is adopted | D27: the capsule is a reader metadata format "with coordinated rollout and changed refusal behavior" (PLAN.md:389; `docs/status/README.md:30,59-63`). A1-A5 are measurements and qualification. | Retiring the capsule is None. Adopting it is D5's agent-store step (`release-candidate.md:163-165,180-181`): release K+1's SDK reads layouts 4 and 5, and the agent then writes 5. A release-K agent refuses 5 once and refetches. |
| rc3-sustained-capacity | Minor | A7 only: local segment storage, if SC-2/SC-3 change the store | SC-2/SC-3 propose sharing segment-directory structure and locating packs without whole-graph traversal (`docs/handoffs/segment-storage.md`, "Requested work" 3). A1-A6, A8 and A9 are measurements. | A code-only fix is None. A store change follows D5's agent-store or relay-mirror rule (`release-candidate.md:180-190`). |
| authority-native-sync-timing | None | `/v1/health` field `storage_wait_ns` | Field name and type stay the same (`service_runtime.cc:897`). The value stops being a lower bound. D3 freezes field names, not counter semantics (`release-candidate.md:114`). | Patch. |
| authority-restart-wake-timeout | None | — | A test, or an internal wake fix (quest lines 9-13). | Reclassify only if the cause it names is a format. |
| consensus-lazy-learner-rest | None | — | Detent configures no learners (`git grep -i learner` over src and include finds nothing). The quest changes heartbeats inside one release. | — |
| docs-site-start | None | — | Docs only. | — |
| history-batch-descriptors | None | — | Files are written under temporary names, synced, then renamed, and the table reaches them later (`src/detent_authority/history.cc:97-142`). Bounding the group size changes no byte and no recovery rule. | — |
| journal-delete-flush-by-mode | None | — | Changes only which flush runs; Contracts: "None beyond the quest's own repository". | — |
| journal-turnlog-shrink | None | — | In-memory pools of `TurnLog`, which only the host layout uses; release 1 does not. | — |
| legacy-h-lifecycle-docs | None | — | Docs only. | — |
| legacy-i | None | — | The code half is on main: `image_format` is an unknown key (`tests/detent_delivery/test_managed_config.cc:173-178`), and src and include have no match. What remains is historical text under `docs/`. | Doc grep only; could land before the tag. |
| msgpack-adoption | None | Wire `DTDIST01`, request bodies | Contracts: "Wire bytes unchanged"; A5 (byte-identical payloads), A10 (error classification unchanged), A12 (maximum field lengths). | Hold A10 and A12 to D9 case 3: PREV's accepted set equals HEAD's. |
| ninja-only | None | — | The installed consumer uses `find_package` with any generator (`tests/CMakeLists.txt:34-44`). The guard is only on Detent's own configure. | — |
| paged-first-touch-one-shape | None | — | Internal checks; their headers are not installed (`src/detent_testing/CMakeLists.txt:29-33`). | — |
| reader-s7-s9 | None | CLI `detent get`, bindings | Already on main: `cmd_get` reads through `detent::Reader` (`src/detent_agent/main.cc:239-249`), and `--defaults` is gone (usage at `:289`). Python is a C extension over the C ABI (`bindings/python/CMakeLists.txt:1-7`), and the Rust crate has no `cxx` (`bindings/rust/Cargo.toml`). | Close it as done by earlier quests. |
| relay-service-layouts-base-flake | None | — | Test-only. | — |
| relay-service-refused-sync-flake | None | `/history/file` response | Contracts: "no wire format change". A relay-side fix is a client accepting more. | If the cause is authority-side, the new answer must be one release-1 relays already parse. |
| split-consensus | None | — | Moves only, inside a pinned library whose C++ API is not Detent's; the umbrella header keeps its path (A5). | — |
| namespace-s9-s10 | **Unknown** | S9: agent store; S10: producer sessions, voter directory | S9 is additive: a new `detent-image` binary, an adoption path and a health reason (`docs/design/namespace-delivery.md:247-262,437`). Its adoption trigger, "no `storage.meta`", does not exist in today's store (no hit in `src/detent_local`), so S9 needs re-specifying on layout 4 and is Minor at worst. S10: "a producer holds a session and sequence per group it writes and reads results per group" (`namespace-delivery.md:344,438`); A1 is "to be written at its split" (quest line 11). | See the deciding questions below. |
| rc4-restoration | **Unknown** | Requests, stored exports, replicated commands | "Fresh three-voter restore under a new epoch ... old-epoch requests fenced; agent reset authorized separately" (quest line 9; `docs/STAGE6_ARCHITECTURE.md` component 3). Requests already carry `cluster`, `group` and `epoch` (`docs/AUTHORITY_EXPORT.md:63`) and refuse unknown fields (`src/detent_authority/service.cc:283`). Contracts: "To be fixed when the lead splits". | See the deciding questions below. |

## Hunt rows (open)

| Row | Class | Note |
|---|---|---|
| consensus_transport_idle on M4; consensus macOS CI flakes; test_http_upstream "no park"; distribution_idle_500000 ASan | None | Tests and timing bounds. |
| Plain-mode found: about 84 ms of flushes where ordering points might do | None | Only the flush kind changes, and the found path is the host layout's. If the design changes what recovery accepts, D5's F4 rule applies (`release-candidate.md:168-176`). |
| consensus simulation membership oracle; journal kill-reopen test; faultlab memory_io_gen; journal mutants.py (two rows); journal completion_test; faultlab drop_last_mark | None | Test and tooling. |
| Agent compaction cursor resets on restart (`src/detent_delivery/coordinator.cc:190-191`) | None | The cursor is in memory. Persisting it would be D5's agent-store step (Minor). |
| strata catalog commit hook | None | No Detent host reaches it (D202). |

## Later stages no quest covers

From `docs/SCALE_TARGETS.md` and PLAN's after-release list. All are **Unknown** until specified:

1. Voter replacement (`SCALE_TARGETS.md:34`): a membership change against a static, pinned
   `voters` list (`service_options.cc:275-284`). Deciding question: does it replicate a new
   command (D5 replicated-command rule, or a `storage_format` bump) and change `voters`
   additively?
2. Ingestion tier and policy identity (`SCALE_TARGETS.md:114-115`): gateways batching into the
   authority, and identity by mTLS or signed token. Deciding question: does either change the
   credential file, session requests or the 256-result window's wire meaning?
3. Two relay tiers for 250k agents (`SCALE_TARGETS.md:70`). Relays already chain (W8,
   `namespace-delivery.md`), so this is likely None. Deciding question: does a tier need a new
   relay route or a mirror layout change?

`docs/RELEASE_PLAN.md` RC-1 to RC-5 and `docs/STAGE6_ARCHITECTURE.md` components 1-6 map onto
rc1-rc5. The extractions EX-1, EX-2 and EX-4 have landed. Nothing else in those documents is
uncovered.

## Cross-cutting findings

- **X1 (before the tag, docs only).** Release 1 refuses unknown configuration keys. D9 case 3
  runs "PREV's request parsers (... configuration) on HEAD's ... corpora"
  (`release-candidate.md:242-244`), and D3's corpus is "every documented key" (`:111`). Any key
  added after the tag therefore fails D9, and a rollback with the key in the file fails to
  start. D5 needs a configuration rule. Recommend: a key added in K+1 is optional, and its
  absence keeps K's behavior; a rollback restores K's configuration file; D9 case 3 runs HEAD's
  corpus restricted to PREV's keys on PREV. `cli_flags.sh` (`:113`) needs the same rule: PREV's
  flags must be a subset of HEAD's, not equal to them. Requests (`service.cc:283`) and knob JSON
  (`src/detent/json_schema.cc:128`) also refuse unknown fields. D5's two steps already cover
  them; any additive field takes two releases.
- **X2 (before the tag).** rc5's D3 "Not frozen" list (`release-candidate.md:116-124`) and quest
  5's upgrading page must match D204. The voter peer protocol's rule (coordinated restart; mixed
  versions refuse, naming both) belongs in D5 as a frozen rule.
- **X3 (before the tag).** Peers' hello refusal names both magics. This is the before-tag piece
  of worker-pump-removal's row.

## Unknowns and their deciding questions

- **namespace-s9-s10 (S10).** Does a release-1 producer, with one session, one sequence and one
  result read, keep working against a multi-group authority, with the server mapping it and
  per-group sessions an addition? If yes, Minor: additive requests in two releases, plus
  multi-group storage through D5's F4 route on the host layout. If S10 requires per-group
  sessions, it is Major; the before-tag piece is release 1's session API with an explicit group
  (one group), or the authority routing one session across groups. S9 needs its adoption trigger
  re-specified on layout 4.
- **rc4-restoration.** Does restore under a new epoch add a request or response field, a stored
  export format, a replicated command, or a new credential kind for "agent reset authorized
  separately"? Each addition is Minor under D5's two steps. Changing what `epoch` means in an
  existing cursor or request would be Major. The owner approval and design review the quest
  already requires should answer this before it splits.
- **Later stages 1-3** (above).

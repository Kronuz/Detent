# Detent release map

This map is D177's (`.campaign/detent/PLAN.md:358`): every planned or agreed feature, the RC exit it
counts toward, the quest that delivers it and that quest's state, plus every dropped quest with
where its behavior went. It was built on 2026-12-01 against main `Detent:a0793978` and
`state.json`: 313 quests, of which 241 landed, 35 dropped, 29 planned, 3 blocked, 3 in review and
2 active. The 313th, consensus-join-identity-sync, was filed during the build.

Sources are cited inline. `PLAN:N` is `.campaign/detent/PLAN.md` line N and `Q:id` is
`.campaign/detent/quests/<id>.md`. `RP` is `docs/RELEASE_PLAN.md`, `ST` is `docs/SCALE_TARGETS.md`,
`HO` is `docs/handoffs/README.md` and `SPEC` is the client spec
(`Detent:1658291f^:justknobs-implementation-spec.md`). `site/` paths are relative to
`site/src/content/docs/`. The November 19 audit is `AUD` (`.scratch/detent/audit-2026-11-19/untracked.md`).

A state is one of:
1. landed (with its commit),
2. in flight (active, in review or blocked),
3. planned (a quest exists),
4. MISSING (no quest delivers it).

**Summary.** IN holds 102 rows:
1. 32 landed.
2. 7 in flight.
3. 34 planned.
4. 29 MISSING.

OUT holds 55 rows. Each carries a reason and a recommendation; the owner approves or steers both lists.

**Top risks to "no surprises":**
1. Each RC quest (rc1 to rc5) is a single unsplit placeholder. RC-1 A1-A4, RC-3 A1-A8 and RC-4 A1-A4 have no build quests yet, and RC-4's restore has no implementation at all (`docs/RESTORE_ARCHITECTURE.md:4`).
2. Some RC criteria contradict later rulings:
   - rc2 A1 (200/200) against D121 and D140.
   - rc1 A2 and rc5 A4 (mixed-version, rollback) against D43 (greenfield).
   - ST's 250k agents, ingestion tier and voter replacement against D16 and D47 #26.

   They need restating before their milestones.
3. Every number comes from one Mac (D177's platform audit). RC-3 and RC-5 cannot publish an envelope without Linux or arm64 runs, and D16 forbids rented hosts.
4. Owner-agreed features with no path: knob observability (D171 deferral against D177), DD5 (D133), docs waves 2-4 (D44, D52), D80's second and third signals and D81's adoption.
5. Xapiand's critical path runs through five Detent quests that have not landed: B29, fetch-off, clean close, lazy NoOp and join-identity sync. B29's second symptom, rule-5 damage and the vanished-segment rule have no quest.
6. The public site states several things as current that the code does not do: poll mode, bundle relays, export/import membership and a broken standalone quick start (§3).

---

## IN: what goes into the release candidates, by RC exit

One line per feature or fix. ✔ means landed, ◐ in flight, ○ planned, ✘ MISSING.

### RC-1 Required integration (M2)

1. ✔ EX-1 Resource accounting in `allocators`; Detent's copies are deleted (Detent:ae0cdd544, plus `allocators:82657e49b` for the admission cost; D6, D162, D167-D169). (Q:resource-adoption)
2. ✔ EX-4 The authority's ordered map comes from `persistent-map` (Detent:a336dbb99). (Q:persistent-map-adoption)
3. ○ EX-2 Shared HTTP clients and common TLS; Detent's private client machinery is deleted. It runs after pin-wave. (Q:http-client-adoption)
4. ○ EX-3 The bounded MessagePack lexer in `msgpack`; Detent's lexer is deleted. It runs serially after resource adoption. (Q:msgpack-adoption)
5. ○ CL-2 One owner-lock protocol with Detent in `both` mode. The agent store still takes `OwnerLockMode::file` (`src/detent_local/agent_store.cc:208`). (rc1-integration A1; `docs/CONSOLIDATION_RESPONSE.md:10`)
6. ○ The consensus transport is finalized: Track C complete, coherent pins, old-state recovery, mixed-version refusal and rollback qualification. It is ordered after a Xapiand quest that does not exist yet. (rc1-integration A2)
7. ○ The asynchronous authority and relay HTTP log completion observer. (rc1-integration A3; RP:41)
8. ○ Retained-state resources: the default footprint and the final transport dependency closure. (rc1-integration A4; RP:36)
9. ✔ M1b drivers, landed:
   - task deadlines on the wheel (`task:95798a0`),
   - the completion seam (`completion:9041186`),
   - journal TurnDriver and Store (`journal:7c08540`),
   - the consensus Driver (`consensus:57745e8`),
   - quiescence (`consensus:5ebf834`),
   - the host transport (`consensus:9bbd632`), with its connection, groups, identity, idle-cost and rpc-lane steps.

   (D96, D97, D106)
10. ○ Detent's authority runs on the drivers and the host transport, with no 1 ms timer. (Q:detent-on-drivers, M1b row 6)
11. ○ The Worker pump API and `Peers` are deleted, and Detent pins the result. (Q:worker-pump-removal)
12. ○ Voters pin peers by SPKI, and `certificate_sha256` goes. This duplicates worker-pump-removal A4; one of the two should own it. (Q:authority-spki-pins)
13. ◐ Bulk fetch replies run off the group loops (D170, D173). In review. (Q:consensus-fetch-off-group-loops)
14. ○ HostTransport's window and data queue count wire bytes, and the bulk queue is bounded. (Q:consensus-transport-budgets)
15. ○ Links: a held link from another boot yields to a newcomer. This is Xapiand B29 and starts first under D178. (Q:consensus-links-boot-tiebreak)
16. ◐ Journal clean close (D176). Active. (Q:journal-clean-close)
17. ○ Consensus lazy NoOp and close over the ballot (D176). Planned after journal-clean-close. (Q:consensus-lazy-noop-close)
18. ◐ A multi-voter authority sleeps until work or a deadline (D124). Blocked on server-composition-adoption's files. (Q:multi-voter-idle-wake)
19. ◐ `restart_wake`: the stop excludes the shutdown's own write. In review. (Q:authority-restart-wake)
20. ○ Every consensus source file is under 1,000 lines, split by moves only (owner rule, 2026-11-21). (Q:split-consensus)
21. ✔ Single-voter authority, relay and agent coordinator stop polling (Detent:66baa3977, D124). (Q:loop-idle-waits)
22. ✔ Relay mirror waits on upstream change with the seal stamp both ways (Detent:4f607f4e3, D163-D165). (Q:relay-mirror-idle-wake)
23. ✔ The pin wave moves every Kronuz pin to its head (Detent:dbd4d4f73, D178 cadence). (Q:pin-wave)
24. ✔ DNS voter addresses that never block consensus (Detent:9d779dbee, `consensus:905823d`, `consensus:ae08d92`; D60). (Q:dns-voters, consensus-dns-peers, consensus-dns-threads)
25. ✔ IPv6 end to end, with dual-stack listeners (Detent:7c67fb7cc, `consensus:3d988d1`; D63). (Q:ipv6, consensus-dual-stack)
26. ✔ Follower ReadIndex forwarding in consensus (`consensus:3796626`, D145). (Q:consensus-follower-read)
27. ✔ http: `user_data` and DeferredReply removed, `deadline()` added (`http:35116b0`, D127); idle-connection cost (`http:2d53cef`, D103); TLS small-reply cost (`http:2671470`). (Q:http-drop-user-data, http-idle-cost, http-tls-small-reply-cost)
28. ✘ D81's connection policy in `http`: one bound on open connections and an idle timeout of 75 s by default, which Detent adopts, and the relay drops its own idle close. Xapiand owns the http quest. No Detent adoption criterion names it; server-composition-adoption's outcome says only "one limits struct". (PLAN:256; see §5)
29. ○ The faultlab migration: Detent's tests onto faultfs and the recorder, PeerMesh onto the proxy tier, and one shared power-cut model (D104, D117/D119). Planned, with no RC exit of its own; counted under RC-4. (Q:detent-faultlab)
30. ○ The rc1 A5 closure ledger: every component's pins, deleted engine, bytes and lifetime recorded separately. A planned criterion; the split quests do not exist yet. (rc1-integration A5)
31. ○ Join identity files (certificates, key) are synced as durably as the journal on every platform. Today `admission_join.h:392-430` calls a raw `::fsync` outside `FlushMode`, so on macOS a power cut can keep an empty or old file. Filed 2026-12-01. (Q:consensus-join-identity-sync; platform audit consensus-journal #5; Xapiand needs it for `cluster` A9-A11)
32. ✔ journal's `FUZZ_DECODER` pin, so C2's decoder fuzzing reaches its CPU-hour (`journal:9cdaa34`). Xapiand's map (item 2) and hunt.md:373 still list it as missing; theirs is stale. (Q:journal-fuzz-decoder-pin)
33. ✘ `check_boot` given both hellos, so a member can answer a copy: the second symptom of Xapiand's B29 ("Detent's call"). consensus-links-boot-tiebreak covers only the first symptom (a held link of another boot). **Bring in** as an A-criterion of that quest; it is on Xapiand's critical path. (Xapiand RELEASE_MAP "Counting on" 5)
34. ✘ Linux native completion's sync sequence is untested at the call level. io_uring's FSYNC bypasses the `sync_file_range` writeback hint and the `replace_sync_calls` seam, and the test skips the native queue for Sync/SyncData off Apple. The worker-fallback path is never driven in CI. This is a durability path the release runs on Linux. **Bring in**: a completion test quest. (platform audit completion-reactor A6, A7; Detent A8)

### RC-2 Client performance and updates (M3)

1. ✔ Dense pages, DTPAGE03/DTROOT03 (Detent:d04794d7c), with grouped syncs (Detent:e65a191a0) and 5M times (Detent:2cd1c7c13). (Q:dense-pages, dense-sync-stack, dense-sync-stack-5m-times)
2. ✔ The reader core S1-S6: lock-free, a mapped-bytes cap, `DETENT_NO_MEMORY` (Detent:2416ff805; D143, D146). (Q:reader-s1-s4, reader-s3, reader-s5, reader-s6)
3. ✔ The one read API: `detent::Reader` in C++, Python and Rust over the C ABI, with the Client and `health()` deleted (Detent:7fafdc8c8; D14, D148-D150, D154, D155). (Q:legacy-h)
4. ○ Reader S7-S9: `detent get` on the core, and Python and Rust over the C ABI. Its code is already met by legacy-h (`src/detent_agent/main.cc:237`, `bindings/python/detent_python.cc:11`, `bindings/rust/src/lib.rs:37`). Only A1's T5 identity gate (`tests/detent_reader/get_identity.tsv`) is missing. The quest state is stale. (Q:reader-s7-s9)
5. ✔ Fresh resident first reads reach p99 below 1 ms on macOS (Detent:2a3c82fcc, D140/D142). (Q:first-read-1ms)
6. ◐ The paged table's absent find matches main's. D166 puts it off the release path. In review. (Q:paged-find-absent-cost)
7. ○ One first-touch page check, plus the w2 leftovers, paged-decode-one-shape and review nits as tasks. (Q:paged-first-touch-one-shape)
8. ○ A1: resident first reads below 1 ms, 200/200, strict, on main. D140 makes p99 < 1 ms a target, not a gate, and rc2's A1 still says 200/200, so they conflict (see §4).
9. ○ A2 incremental refresh, A3 retained readers, A4 cold-storage and source sharing, and A5 daemon startup attribution. (rc2-client-performance)
10. ○ A6: the reader capsule (D27) adopted or retired. (rc2-client-performance)
11. ✔ Damaged-pack repair (Detent:dba1253d3, Detent:7172a412a; D10, D17, D18). (Q:namespace-s3b, s3b-followups)
12. ✔ Hash once on cold recovery, trusted restart, scrub (Detent:9b24fb356, Detent:5475bafed, Detent:9c5f1bbf2). (Q:hash-once, namespace-s3, pack-scrub-hash-count)
13. ✔ A delta plan in proportion to the change, at 5M 0.88x the full copy (Detent:7c0db735c, Detent:ee6336ee0; D107, D110). (Q:delta-plan-fixed-cost, delta-plan-warm)
14. ✔ sha256 AVX2 kernel (`sha256:07cdc83`). (Q:sha256-avx2)
15. ✘ The cold first read through Python and Rust, `detent get` cold and warm, and library open before and after. They are in ST's measurement plan (ST:159-162) but in no rc2 criterion.

### RC-3 Sustained capacity (M4)

1. ✔ Namespace delivery S1-S8: grouped syncs, positions, ring, seals, blocks, cut, one W1 cursor, v2 sessions, agent store and relay mirror (Detent:dbf4f8dc7 to Detent:232b34af4; D8, D53, D84, D88, D90, D93, D94). (Q:namespace-*)
2. ✔ Dense distribution built: verified page transfers, a canonical copy, the pages-or-records rule, ranged history fetch and quiet-cluster seals (Detent:1dcb82930; D133, D134, D136-D139). (Q:dense-distribution-build)
3. ✔ Agent cold bootstrap from a warm relay at 100K, 1M and 5M (Detent:59e6a9b10). (Q:warm-relay-agent-boot)
4. ✔ Capacity raised at a coordinated restart, replacing online raises (Detent:d0e9e700a; D141). (Q:restart-capacity)
5. ○ Namespace S9-S10: `detent-image` seeding and the group count. S10 waits on T8 on Linux and strata Track C2. Not yet split. (Q:namespace-s9-s10)
6. ✘ DD5, images from transfers. D133 (PLAN:314) says "DD5 follows namespace S9"; no quest exists and namespace-s9-s10 does not name it.
7. ○ A1 ingestion calibration (SC-4), A2 the raw/zstd 500/2k/10k ladder, A3 traffic and retry amplification, A4 the mixed-pressure soak, A5 sustained 5M, A6 exploratory 10M, A7 SC-2/SC-3 and A8 SC-1 sustained, plus the A9 envelope. (rc3-sustained-capacity)
8. ✘ The propagation target: p99 publish-to-agent-visible under 1 s through two relay tiers, and the cold-start curve (ST:131). It is in no rc3 criterion.
9. ✘ The throughput target: 2,000 tx/s sustained and a 10,000/s burst over 3 TLS voters (ST:116). rc3 A1 calibrates but names no target.
10. ✘ The ingestion tier (stateless gateways) and publisher identity from policy with reload (ST:114-115, ST:177). No quest, and no decision drops it.
11. ✘ Report reserved versus used in health, and let limits flow downstream to relays and agents (ST:59-60). Unverified; no quest.
12. ✘ The D177 platform audit (every platform branch in every Kronuz library) and the cross-platform runs before RC-3 publishes numbers (PLAN:358). No quest.
13. ✘ Agent, relay and authority restart times at 5M with 10,000 producers, and the fleet cold-start curve (ST:163-167). No criterion.
14. ✘ Every performance number comes from one host: an i9-9980HK on macOS 15, x86_64, APFS, without SHA-NI. The only Linux rows are from a QEMU guest whose disk is a file on APFS, and there are no arm64 rows. Several numbers carry this host's shape:
    - Portable SHA-256 is 64-67% of cold-bootstrap CPU.
    - F_FULLFSYNC sets the sync-group gains, the period-64 roll-up and α.
    - macOS AIO completes only on a 1 ms poll.
    - Linux io_uring runs with a 2-entry ring, `IOSQE_ASYNC` and one operation outstanding, so no Linux number shows io_uring itself.
    - CI builds `-O2` but the benchmarks ran at `-O3`.

    RC-3's envelope and RC-5's documented limits must not publish these numbers as general. **Bring in**: a quest that reruns the deciding benches on a Linux NVMe host and on arm64 before RC-3 publishes. Under D16 this needs a host the campaign may use; otherwise each number is stated as "this Mac only". (platform audit detent.md A1-A3, A13; consensus-journal #1-#2, #11-#12; completion-reactor A1-A5; libraries #1; D177 PLAN:358)
15. ✘ Untuned Linux io_uring: the 2-entry ring, `IOSQE_ASYNC` on every SQE and `maximum_outstanding=1`. **Ask**: tune it or keep it, and state the choice before RC-3's authority throughput row. (completion-reactor A2)
16. ✘ The macOS AIO 1 ms completion poll (SIGEV_NONE plus a 1 ms asio timer) puts a 0.5-1 ms floor under every macOS completion-latency number. **Keep out** as a fix; RC-3 must label it. (completion-reactor A1)

### RC-4 Failure and restoration (M4)

1. ✔ Managed authority failover (Detent:4c9794fa8). (Q:managed-failover)
2. ✔ Journal durability: no silent loss (RFTW0002 sector checks, earlier-turn loss, double damage, power loss on faultfs, bound first open, reopen closed, close in doubt, turn bound, recovery refill) (`journal:4eb8165`, `journal:e58f977`, `journal:178030b`, `journal:c8e7f69`, `journal:a2d65da`, `journal:4d364f1`, `journal:8c92ed9`, `journal:4272229`, `journal:46a7a31`; D114, D128, D147, D151). (Q:journal-*)
3. ✔ Dense power-cut cycles (Detent:d74d28043). (Q:dense-power-cut-cycles)
4. ◐ Voters answer sessions, history and layouts only after a leader-confirmed read (D101, D144, D145). Blocked on server-composition-adoption, with no code yet. (Q:voter-read-freshness)
5. ○ A1 fresh three-voter restore under a new epoch, A2 fixed-voter failures, A3 resource conservation and A4 complete-state recovery. (rc4-restoration)
6. ○ Detent's tests onto faultlab. (Q:detent-faultlab)
7. ✘ Membership change by export/import, which `site/operations/authority.md:88-91` promises. No tool exists, and `docs/RESTORE_ARCHITECTURE.md:4` says it is pending. rc4 A1 covers restore only.
8. ✘ Linux crash tests do not check flush order. Detent's three crash fakes treat a Linux fsync as durable at once and stub writeback to `return 0`, so a missing or reordered directory sync passes on Linux. faultfs models macOS calls on every host, and no ext4 or XFS semantics are modelled. **Bring in**: agent-store and relay-mirror power-cut runs with a Linux call table, inside detent-faultlab or beside it. (platform audit detent.md A4; consensus-journal #3-#4; libraries #19)
9. ✘ Linux SIGBUS on mmap truncation. A Linux reader dies where macOS reads stale bytes if a store file is truncated under it; marked pages answer unchecked. No Linux truncation test exists. **Bring in**: a Linux reader test, and either a guard or a documented limit next to reader.md Limit 5. (platform audit detent.md A6; `first-read-1ms.md:128-130`)
10. ✘ Journal rule-5 damage kept across a power cut at epoch open (Xapiand hunt.md:397). Journal recovery stays in Detent's campaign (Xapiand D171). **Bring in**: it is a durability correctness item. (Xapiand RELEASE_MAP "Counting on" 1)
11. ✘ Journal recovery: a vanished segment marks every affected group lost, loudly (Xapiand D184, X-PLAN:369; hunt.md:567 says "owner's call pending"). **Ask** the owner, then bring it in; same class as D151, losses are never silent.
12. ✘ No Linux test of the ACL rule. On Linux the ACL check returns `true` by design: a POSIX ACL's mask shows in the group mode bits and caps every named entry, so any grant past the rule fails D175's 022/077 mode check, and an entry hidden by the mask grants nothing (lead, config_trust_internal.hh:53-57). ACL refusal tests run only on macOS and FreeBSD, and `test_config_acl_policy` never runs (FreeBSD is off in CI). **Bring in**: a Linux `setfacl` test (named-user write refused through the mask, masked entry accepted), in RC-5 A1. (platform audit detent.md A7, A14)

### RC-5 Composed release candidate (M5)

1. ◐ Server composition for detent-authority, detent-relay and detent-agent: one config shape `detent-<role>.json` and private-file modes (D82, D122, D125, D175). Active, round 11. (Q:server-composition-adoption)
2. ✔ Rename detentd to detent-authority (Detent:aa813e12e, D123). (Q:rename-detentd)
3. ✔ `detent-authority --daemonize` is ready only with a leader (Detent:85d74cb3e; D23, D40, D41). (Q:daemon-ready-leader)
4. ○ History batches stay inside the descriptor reserve (D174). (Q:history-batch-descriptors)
5. ○ Legacy I: one image format. The code is done; docs still name flat-v1 (`docs/IMPLEMENTATION.md:473`, `docs/PREPARED_ACTIVATION_ARCHITECTURE.md`; D35 O18, D95). (Q:legacy-i)
6. ○ Authority v1 deletion: the one-shot route, v1 sessions and the old cursor, plus namespace-s6-cutover F3/F4/F6/F8 (D94 P5). (Q:namespace-s6-authority-delete)
7. ○ Configure with Ninja only (Xapiand D168). (Q:ninja-only)
8. ○ Docs wave 1: features and quick start, which absorbed the architecture, config, usage and reference areas (D44, D52, D62). (Q:docs-site-start)
9. ○ The legacy-h lifecycle documentation, F6-F8 (D154, D155). (Q:legacy-h-lifecycle-docs)
10. ○ CI flakes on relay pages under TSan, relay layouts base and relay refused sync. (Q:relay-pages-tsan-flake, relay-service-layouts-base-flake, relay-service-refused-sync-flake)
11. ✔ Docs E2E, docs check, link check and CI (Detent:3b36d98d1, D46/D52), and the site audit (Detent:8c7d5b121). (Q:docs-e2e, docs-site-audit)
12. ✔ One knob type, targeted integers, D68's out-of-bucket default (Detent:ba49e6a56, Detent:c9258b8b6). (Q:one-knob-type, okt-followups)
13. ✔ Detent on its own terms, with JustKnobs removed (Detent:9c5655ed2, D66), and the brand and logo (Detent:a82eef4b4, D67). (Q:drop-justknobs, detent-brand)
14. ✔ `libdetent_testing` as an opt-in development component (D149, in legacy-h).
15. ○ A1 the platform and sanitizer matrix (Linux rich/NFSv4, FreeBSD NFS4/ZFS ACLs), A2 clean install, A3 service lifecycle, A4 upgrade and rollback, A5 the product contract, A6 keep-local extraction decisions, A7 install and limits documented, and A8 the owner tags the release. (rc5-release-candidate)
16. ✘ Docs waves 2 (after M1b and RC-1), 3 (after RC-3/RC-4) and the last one inside RC-5, plus a final pass (D44 PLAN:219, D52 PLAN:227; AUD U13). No quest exists for any of them.
17. ✘ A version reported by the binaries. There is no `--version` and no project `VERSION` (`site/roadmap.md:50`; DOCUMENTATION_FINDINGS §2). rc5 A8 tags only.
18. ✘ deb, rpm and container images, each with a service unit (Xapiand triage #11), and running under gVisor/seccomp (#28). They appear only in rc5's "Inputs to weigh", not as criteria. `packaging/` has only homebrew, launchd, rc.d and systemd.
19. ✘ The security page's at-rest encryption statement (D47 #25, PLAN:222). rc5 lists it as an input, not a criterion, and `site/operations/security.md` lacks it.
20. ✘ D80's second and third signals: cancel requests, finish durable work, then kill (PLAN:255). server-composition-adoption A2 tests the first SIGTERM only.
21. ✘ FreeBSD in CI. `.github/workflows/ci.yml:25` has `freebsd: false`, yet `site/about.md:37` and `installation.md:34` call it qualified. rc5 A1 needs it, and no host exists (D16).
22. ○ Archive Kronuz/stash and Kronuz/scheduler (D72, D73, D172). Blocked: the owner runs `gh repo archive`. (Q:archive-stash-scheduler)
23. ✘ Sanitizers run on Linux x86_64 only. arm64 (Linux gcc, macOS) runs the plain suite, so weak-memory races in non-atomic state shared across loops hide behind x86-TSO. No relaxed atomic publishing data was found. **Bring in**: an arm64 TSan job, nightly if not per push, as part of RC-5 A1. (platform audit detent.md A9; consensus-journal #10; libraries #12)
24. ✘ The systemd units and the `/run/detent` and `/var/lib/detent` paths have no CI test; only launchd and Homebrew run on the lead's host. **Bring in** under RC-5 A3: boot the units in the Ubuntu guest. (platform audit detent.md A17)
25. ✘ reactor's TLS tests probably skip silently on macOS and FreeBSD CI (no OpenSSL 3 found), and its UDP multicast test skips where loopback multicast fails, which detent-multicast-seeds relies on. **Bring in** a cheap `ctest -N` check per CI job. (platform audit completion-reactor R10, R11)

---

## OUT: discussed or planned, not on a path to an RC

Each row gives what it is, why it is out, and a recommendation: bring in, keep out, or ask.

### Dropped or superseded quests whose behavior went nowhere

1. Knob observability: usage per knob, ever-read bits, `detent_usage`, `--status --usage`, a Prometheus textfile, the usage page and fleet aggregation (OB1-OB6). The owner made it a goal (D37, D47, D48, D61, D158, D159, D161) and then deferred it past the release (D171, owner, 2026-12-01). `site/reference/observability.md:45-49` describes some of it as future. **Ask**: D177 says no agreed feature is dropped, and this one was an owner goal. Either confirm "after release" as an explicit exception to D177, or plan it. (Q:observability-core)
2. Authority-built pages and signed roots. The owner dropped them (D160, 2026-11-24); D157 is moot. The design stays at Detent:6833b7c3. **Keep out.** (Q:authority-pages-design)
3. Online capacity increases. Dropped by the owner (D141); restart-capacity replaces them. **Keep out.** (Q:online-capacity, Detent:0d77492d6)
4. coordinator-idle-cause. Dropped after 13 days with no STRAY line; the diagnostic stays on main. **Keep out.**
5. managed-relay-ipv6-flake and reader-yield-stall. Not reproducible, or no stall. **Keep out.**

### Planned or agreed, with no RC exit

1. Multicast seed discovery with no flags. Planned, but no Decisions row and no RC exit. **Ask**: it is a new user-visible feature after the format freeze. (Q:detent-multicast-seeds)
2. split-consensus, ninja-only and archive-stash-scheduler. Hygiene, placed in IN above. **Bring in** (cheap).
3. paged-find-absent-cost. D166 puts it off the release path. **Keep** in flight; it lands if ready.
4. Candidate uses: binary-safe keys, ordered lookups and an opaque bytes value (PLAN:84-99). "Not a goal until the owner says so." **Ask**, because they freeze into the format at RC-5 if ever wanted.
5. String values. Deferred by D65 ("no string values for now"). **Keep out**; note it in the product contract.
6. A delta that rewrites only changed clusters. It needs a DTPAGE03 change and becomes a quest only if T9 needs it (D107). **Keep out**, since D110 closed it at 0.88x.
7. A leader that keeps heartbeating during its own slow sync. Owner's call, "a follow-up quest" (consensus-inline-sync-loop review R3-N2). **Ask.**
8. netlab's native-completion change is built and run by no job (consensus-inline-sync-loop R2-N2, F5). **Bring in** as a small consensus quest; it serves Xapiand's perf numbers.
9. Signing roots, needed when relays run outside the operator's trust (D157). **Keep out.**
10. `--defaults` for `detent get`, gone for good (D148). **Keep out.**
11. Voter replacement: "Do add voter replacement" (ST:34, ST:178). D47 #26 keeps the voter set static and pinned, but ST is not updated. **Keep out**, and fix ST.
12. Python on a free-threaded build, fork in the Rust tests, and the unused `atomic-shared-ptr` link. These are H's leftovers (PLAN:155, Q:legacy-h Decisions 4). The link is still in `src/CMakeLists.txt:24` and `cmake/dependencies.json:9`, and no source includes it. **Bring in** the link removal (trivial); **ask** about free-threaded Python.
13. The consolidation items CL-1, CL-3, CL-4, CL-5, CL-7, CL-9, CL-11, CL-17 and CL-18, accepted on 2026-10-19 (`docs/CONSOLIDATION_RESPONSE.md:9-18`). Only CL-2 has a criterion (rc1 A1). Their state is unverified, and faultlab may supersede CL-9. **Ask** the lead to verify each and record a row.

### What Xapiand counts on from Detent's libraries, with no quest

These are improvements, not RC blockers, triaged per D177. Rule-5 damage, `check_boot` with both
hellos and the vanished-segment rule are in IN, under RC-4 ✘10 and ✘11 and RC-1 ✘33.

1. The journal sealer is called again with the room left until it returns nothing, so strata can lift its one-record cap. Xapiand asked on 2026-11-17 (their D108); no Detent quest exists. **Bring in** as a small journal quest, scheduled against Xapiand's critical path. (Xapiand RELEASE_MAP "Counting on" 3)
2. A consensus fenced row parks its inbox instead of waking every 1 ms. It costs CPU across many indexes in Xapiand and breaks the no-polling rule (D122). **Bring in**, small. (Xapiand hunt.md:598; "Counting on" 4)
3. task's `asio_test.cc:758` TSan flake, and the `inline_scheduler` ODR hazard. **Bring in**: it is a CI flake in a library both campaigns pin, and Xapiand waits on Detent to fix it first. (Xapiand hunt.md:147, 221; "Counting on" 6)
4. The docs runner shared with Xapiand, replacing `docs_to_postman.py` and newman. Detent's runner landed (Detent:3b36d98d1, docs-e2e); extracting it for a second consumer has no quest and no RC exit. **Ask**: D29's second consumer now exists. (Xapiand hunt.md:34; "Counting on" 7)
5. split-consensus step 2, splitting class bodies into subobjects, was deferred to an unfiled quest (msg-233). Step 1 is planned. **Ask.**
6. `.hh` headers in the shared libraries (Xapiand D64): no quest. consensus still has 41 `.h` files, journal 19, completion 18, http 27 and msgpack 141. **Keep out**; Xapiand took these passes (msg-25).
7. One reusable portable-RPM workflow (Xapiand D160). Detent said "build Xapiand's first, then extract"; neither campaign has a quest. **Bring in** together with Detent's own deb, rpm and container gap (IN RC-5 ✘18).

### Platform asymmetries kept out (platform audit, D177)

These change a measured number or a test's timing, not correctness. **Keep out** as fixes, but
label them in RC-3 and RC-5:

1. The Linux coarse clock (4 ms tick) under the reader's 1 ms backoff. (detent.md A5)
2. Timing assertions calibrated on macOS, such as `test_restart_wake` and the first-read gate. (A15)
3. Reader stripes at 64 B against Apple's 128 B coherency granule. (A11)
4. Bench memory metrics that measure different quantities per OS. (A12)
5. Evidence tooling that only runs on a Mac. (A16)
6. reactor's SO_REUSEPORT path and allocation pins that are macOS-only. (R1, R3)
7. CRC-32C and other SIMD kernel paths. (consensus-journal #11; libraries #3-#22)
8. The bulk-loop redesign, which answers a stall only macOS shows. (consensus-journal #7)

### Client-spec features removed or never built

Spec milestones 1-9 landed at Detent:f7893803f; later rulings removed parts of them. **Keep out** unless noted; the product contract should say so.

1. Per-process CLI overrides (SPEC milestone 4), removed by reader.md R2 (`docs/design/client-local-source.md:22`).
2. A baked defaults file, replaced by defaults per call (reader.md R1; client-local-source.md:45).
3. The file and poll sources and their watcher (SPEC milestone 5), removed by D12 and D13.
4. Deterministic disable mode and test guards (SPEC milestone 7), replaced by `libdetent_testing` (D149).
5. `health()` and staleness metrics (SPEC milestone 6), removed by D14 Q2. Metrics export went with observability (D171). **Ask**, because SPEC milestone 9's "operational dashboard and staleness alert exercised in staging" then has no home.
6. The optional gRPC source (SPEC milestone 8), never built; distribution is the authority and relay protocol. **Keep out.**
7. Python's `check()` alias and category exceptions (DOCUMENTATION_FINDINGS §4.1), superseded by reader.md Q2 (a). **Keep out.**

### Public roadmap items, scheduled after the release (PLAN:50)

All need an owner schedule. Under D177 each needs an explicit "after release" from the owner (`site/roadmap.md`).

1. Knob model: string, float and JSON types (:59), metadata and stale flags (:60), and rule targeting (:62). **Keep out.**
2. Bindings: Python stubs (:67), a wheel and crates.io packages (:68), Go and Java (:69), and change notification (:70). **Ask** about the wheel and crate, which are cheap and user-facing.
3. Operations: a metrics endpoint (:80), a versioned health schema (:82), audit history and revert (:83), a publishing CLI (:85), a web UI (:87) and dry-run (:88). **Ask** about the health schema and dry-run, which are small. **Keep out** the rest.
4. Qualification: 50k agents on enough hosts (:94) and power loss on target hardware (:95). These are outside D16 (no rented machines). **Keep out**, and state the limits in the contract (RP:57).
5. Packages: bottles, FreeBSD ports, wheel and crate (:53). **Ask.** deb, rpm and container are in IN ✘18.

### Review follow-ups and non-blocking findings parked as notes

The audit of 2026-11-19 placed every earlier item (AUD rows U1-U15, J1-J14, R1-R8, all now quests, landed or folded). Items found since then:

1. reactor `tls::configure`'s cache bound: landed (`reactor:6cd8f73`).
2. http-drop-user-data N4: two `deferred_asio_test` cases have no owned-stream analog. **Keep out** (a test gap only).
3. journal-idle-groups F3: the park contract does not reach strata's groups, and F6: strata's `closed_` map. These are Xapiand's. **Keep out**; Xapiand owns strata.
4. relay-mirror-idle-wake N2: a seal that moves no head reaches a relay at the 30 s deadline. It is documented. **Keep out.**
5. consensus-quiesce-election-stall N1: a doc defect in `quiescence.md:45-48`. **Bring in** as a doc fix, if still open.
6. D41: a follower-ready rule kept in Detent rather than in consensus pre-vote. **Keep out.**
7. Smaller per-review notes (W2 CR5/CR6, N-level nits) are kept in `.campaign/detent/reviews/*.md`. A sweep of reviews filed after 2026-11-19 (68 files) found no other parked gap. **Keep out.**

### Site and doc promises with no quest

From §3. Each needs a quest or a doc correction. docs-site-start owns most of the wrong text, but not these:

1. Membership change by export/import (`site/operations/authority.md:88-91`). **Ask**: build it, or correct the docs to say "restore into a fresh group" (rc4 A1).
2. Benchmarks: the 198.2 ns figure has no artifact, the Update Path table is empty, the footprint numbers measure a removed agent, and there is no lookup number behind "Fast" (`site/benchmarks.md:18,25-33,80-81`; `index.mdx:21`). **Bring in** with rc2 A7 and rc3 A9.
3. The `docs/SCALE_TARGETS.md` requirements: propagation, ingestion tier, policy identity, 250k agents, voter replacement and limits downstream. **Ask**: plan each one, or rewrite ST to the release's actual targets.

---

## 1. Features

The rows are grouped by area and give promise, RC, quest and state. A promise counted in IN is
not repeated here unless its state needs detail.

### 1.1 Knob model, reader and client

| Feature | Source | RC | Quest | State |
|---|---|---|---|---|
| Model, strict JSON, name validation, golden SHA-256 bucketing | SPEC milestones 1-2 | RC-5 | client-spec | landed Detent:f7893803f |
| Atomic publication; readers see whole generations | SPEC milestone 3 | RC-2 | client-spec, reader-s6 | landed Detent:2416ff805 |
| One int64 knob type, group overrides, rollouts, D68 default | D65 PLAN:240, D68 PLAN:243 | RC-5 | one-knob-type, okt-followups | landed Detent:ba49e6a56, Detent:c9258b8b6 |
| `detent::Reader` the one read API in every language | D14 PLAN:195 | RC-2 | legacy-h | landed Detent:7fafdc8c8 |
| `detent get` on the reader core; `--defaults` gone | D148 PLAN:329 | RC-2 | legacy-h (reader-s7-s9 A1 stale) | landed; T5 gate MISSING |
| Python and Rust over the C ABI | ST:147; reader.md S8/S9 | RC-2 | legacy-h (reader-s7-s9 A2/A3 stale) | landed |
| Mapped-bytes cap; `DETENT_NO_MEMORY` | D143 PLAN:324 | RC-2 | reader-s6 | landed Detent:2416ff805 |
| A failed attach answers the last good generation; documented in the bindings' guides | D155 PLAN:336 | RC-5 | legacy-h, legacy-h-lifecycle-docs | code landed; docs planned |
| Per-namespace entry lifecycle table with a test per transition | D154 PLAN:335 | RC-5 | legacy-h-lifecycle-docs | planned |
| `libdetent_testing` opt-in component | D149 PLAN:330 | RC-5 | legacy-h | landed |
| No full validation on open | ST:148 | RC-2 | prepared-reader, reader-s6 | landed Detent:205ece194 |
| Sub-ms resident first read, 1 and 1,000 namespaces | RC-2 PLAN:21; D49, D121, D140 | RC-2 | first-read-1ms; rc2 A1 | landed for p99; rc2 A1 planned |
| One first-touch page check | D42 DES-7 PLAN:217 | RC-2 | paged-first-touch-one-shape | planned |
| One bounded inline-slot walker | D42 DES-6 | RC-2 | dense-walkers | landed Detent:cc4e755ea |
| Absent find within 1.2x of main | D166 PLAN:347 | off path | paged-find-absent-cost | in review |
| Reader capsule adopted or retired | D27 PLAN:299 | RC-2 | rc2 A6 | planned |
| Kill-switch drill: flip, observe, revert, remove | SPEC milestone 9 | RC-5 | (guides/kill-switches.md only) | MISSING as a check |
| Knob observability OB1-OB6 | D37, D47 | after release | observability-core | dropped (D171) |

### 1.2 Delivery: namespaces, Dense, relays and agents

| Feature | Source | RC | Quest | State |
|---|---|---|---|---|
| Dense pages DTPAGE03/DTROOT03 | D15, D31, D42, D43 | RC-2/RC-3 | dense-pages | landed Detent:d04794d7c |
| Full copy ships pages; deltas in the smaller encoding; records above the cut | D33, D34, D36, D133 | RC-3 | dense-distribution-build | landed Detent:1dcb82930 |
| DD5 images from transfers | D133 PLAN:314; dense-distribution.md:383 | RC-3 | (none) | MISSING |
| Namespace history as compacted blocks | D8 PLAN:189 | RC-3 | namespace-s5-2 | landed Detent:a5bd06e35 |
| α = 1/8, roll-up period 64 | D90 PLAN:265 | RC-3 | namespace-s5-2 | landed |
| Voter-to-voter history on consensus's fetch lane | D91 PLAN:266 | RC-1 | consensus-fetch-lane, namespace-s5-3 | landed `consensus:a197efb`, Detent:7cd659c4d |
| Relays fetch history in ranges, resume, back off | D138 PLAN:319 | RC-3 | dense-distribution-build (history-ranges) | landed |
| Quiet-cluster seals | D136 PLAN:317 | RC-3 | dense-distribution-build | landed |
| An agent never publishes an older position | D139 PLAN:320 | RC-4 | dense-distribution-build | landed |
| Relay mirror; relays as readers (W8); multi-tier relays | D84; ST:129 | RC-3 | namespace-s8, namespace-s8-wiring | landed Detent:7c519a13c, Detent:232b34af4 |
| Voters refuse history and W5 without a live leader (503) | D99, D101 | RC-4 | namespace-s8-wiring A5 | landed |
| Leader-confirmed reads for sessions, history and layouts | D101, D144, D145 | RC-4 | voter-read-freshness | blocked |
| v1 sessions, one-shot route and old cursor deleted | D93, D94 P5 | RC-5 | namespace-s6-authority-delete | planned |
| `detent-image` seeding; the group count (S9-S10) | D53; namespace-delivery.md:437-438 | RC-3 | namespace-s9-s10 | planned (unsplit) |
| Agent store, one table per namespace | D58, D88, D94 | RC-3 | namespace-s7, -ids, -store | landed |
| Relays stay a build tier; the authority builds no pages | D34 Q4(b), D160 | RC-3 | (decision) | landed |
| Storm control: jittered reconnects, bounded admission | ST:130 | RC-3 | (existing `reconnect_backoff.hh`) | landed; unqualified until rc3 |
| Propagation p99 < 1 s over two tiers | ST:131 | RC-3 | (none) | MISSING |

### 1.3 Authority, consensus and journal

| Feature | Source | RC | Quest | State |
|---|---|---|---|---|
| Coroutine drivers; Worker API deleted | PLAN:47-48; D96, D97 | RC-1 | drivers-*, journal-driver, consensus-driver, consensus-transport; detent-on-drivers, worker-pump-removal | drivers landed; Detent side planned |
| One Control and one Bulk connection per node pair | D57, D106 | RC-1 | consensus-transport | landed `consensus:9bbd632` |
| Bulk on group-free loops | D170, D173 | RC-1 | consensus-fetch-off-group-loops | in review |
| Idle per-host budget `52 KB + 2P x 44 KB`; idle group ≤ `230 + 40P` B | D108, D111, D112 | RC-1 | transport-idle-cost, transport-feed-scan | landed `consensus:edbb162`, `consensus:5923b6c` |
| A Worker refuses a batch bigger than the turn room | D132 | RC-1 | consensus-batch-turn-room | landed `consensus:1c08c9f` |
| A journal turn never exceeds a segment | D114 | RC-1 | journal-turn-bound | landed `journal:4272229` |
| RFTW0002 sector checks; rot in an unwritten header is loud | D147, D151 | RC-4 | journal-turn-sector-checks | landed `journal:4eb8165` |
| Journal clean close; lazy NoOp | D176 | RC-1 | journal-clean-close, consensus-lazy-noop-close | active / planned |
| `Hold` takes a required loop; `durable()` refuses a scheduler without `post_call` | D129, D131 | RC-1 | journal-hop-on-task, journal-hold-loop-required | landed |
| DNS voters never block; IPv6 | D60, D63 | RC-1 | dns-voters, ipv6 | landed |
| Static, pinned voter set; voters 3 to 7 | D47 #26 | RC-5 | (decision) | landed; docs say "3 or 5" |
| SPKI pins | AUD; Xapiand F11 | RC-1 | authority-spki-pins / worker-pump-removal A4 | planned (duplicated) |
| Seed discovery by multicast | none | none | detent-multicast-seeds | planned, no RC |
| Retained-state envelope; stricter replacement-pool funding | D9 | RC-1 | retained-state | landed Detent:ebfbcaba3 |
| Capacity raise at a coordinated restart | D141 | RC-3 | restart-capacity | landed Detent:d0e9e700a |
| Ingestion tier; policy identity | ST:114-115 | RC-3 | (none) | MISSING |
| Multiple consensus groups by namespace | ST:117; namespace-delivery S10 | RC-3 | namespace-s9-s10 | planned |
| Fresh three-voter restore under a new epoch | RC-4; RESTORE_ARCHITECTURE | RC-4 | rc4 A1 | planned |
| Owner-lock `both` mode (CL-2) | RC-1 | RC-1 | rc1 A1 | planned |

### 1.4 Daemons, operations and packaging

| Feature | Source | RC | Quest | State |
|---|---|---|---|---|
| Daemons named detent-authority, detent-relay and detent-agent | D123 | RC-5 | rename-detentd | landed Detent:aa813e12e |
| One housekeeping shape: stop request, start/stop, tasks on the wheel | D76 | RC-5 | service-shape (`task:f5d7580`), server-composition-adoption | note landed; adoption active |
| Three-signal shutdown, 35 s bound | D80 | RC-5 | server-composition-adoption A2 (first signal only) | partial: MISSING for the 2nd and 3rd signals |
| Connection policy: bound plus 75 s idle timeout | D81 | RC-1/RC-5 | Xapiand's http quest; no Detent criterion | MISSING (Detent adoption) |
| One server composition across the daemons; Prism adopted | D82, D122 | RC-5 | server-composition (`cpp-libraries:2fd6ecb`), prism-server-composition (`prism:a87fa0f`, `prism:5487d43`), server-composition-adoption | Prism landed; Detent active |
| One config file per daemon; secrets file 0600 | D125 | RC-5 | server-composition-adoption A4 | active |
| Main files refused at 022; secrets and keys at 077 | D175 | RC-5 | server-composition-adoption A5 | active |
| History batches inside the descriptor reserve | D174 | RC-5 | history-batch-descriptors | planned |
| `--daemonize` waits for a leader only alone | D23, D40, D41 | RC-5 | daemon-ready-leader | landed Detent:85d74cb3e |
| No source configured is a hard error | D11 | RC-5 | legacy-wave2 | landed Detent:72ed8eecb |
| Homebrew tap held at Detent:323b971 | D22 | RC-5 A8 | (owner) | held; installs pre-reader binaries |
| deb/rpm/container; gVisor/seccomp | Xapiand #11, #28 | RC-5 | rc5 inputs only | MISSING |
| Version in binaries; tagged releases | `site/roadmap.md:50` | RC-5 | rc5 A8 (tag only) | MISSING (version) |
| No at-rest encryption, stated on the security page | D47 #25 | RC-5 | rc5 input only | MISSING |
| Ninja only | Xapiand D168 | RC-5 | ninja-only | planned |
| Archive stash and scheduler | D72, D73, D172 | none | archive-stash-scheduler | blocked on the owner |
| The logger and reactor on the wheel | D72, D86 | RC-1 | logger-on-wheel (`logger:67391e6`), reactor-on-wheel (`reactor:bf874dc`) | landed |

### 1.5 Docs

| Feature | Source | RC | Quest | State |
|---|---|---|---|---|
| Docs are the E2E suite; docs check in CI | D46, D52, D62 | RC-5 | docs-e2e | landed Detent:3b36d98d1 |
| Wave 1, all areas | D44, D52 | RC-5 | docs-site-start (areas folded in) | planned |
| Waves 2, 3, the RC-5 wave and the final pass | D44 PLAN:219, D52 PLAN:227 | RC-1/RC-3/RC-5 | (none) | MISSING |
| How-it-works, actors and quick start guides | N1 | RC-5 | how-it-works, actors-docs, quickstart-managed | landed (stale in parts, §3) |
| Product contract | RC-5 component 6 | RC-5 | rc5 A5 | planned (`docs/PRODUCTION_CONTRACT.md` exists) |

Counts for IN, the authoritative list, are in the next section. §1 adds detail; its MISSING rows are the IN ✘ rows.

---

## 2. Dropped and superseded quests (35)

| Quest | Where its behavior went | State |
|---|---|---|
| async-drivers | Split by D96 into drivers-task-wheel, drivers-completion-seam, journal-driver, consensus-driver, consensus-transport, consensus-quiescence, detent-on-drivers and worker-pump-removal | drivers landed; last two planned |
| authority-pages-design | Dropped (D160); design kept at Detent:6833b7c3 | none, by decision |
| completion-faultfs | Its premise was wrong; replaced by journal-faultfs | landed `journal:d90797c` |
| consensus-fetch-macos | Folded into consensus-transport A6 (D102); skip at `consensus:d1065e0` | landed `consensus:9bbd632` |
| coordinator-idle-cause | Dropped; the diagnostic stays on main (D89) | none, by decision |
| dd1-transfer-receiver, dd2-canonical-copy, dd3-full-copy-pages, dd4-delta-transfers | Folded into dense-distribution-build (msg-145) | landed Detent:1dcb82930 |
| (DD5) | Never filed; D133 says it follows S9 | MISSING |
| detent-review-nits | A task of paged-first-touch-one-shape | planned |
| docs-site-architecture, docs-site-config, docs-site-reference, docs-site-usage | Tasks of docs-site-start | planned |
| docs-wave-1 | Split into docs-e2e, docs-site-audit and the area quests (D52) | docs-e2e and audit landed; docs-site-start planned |
| fixture-500k | Superseded by dense-pages (D45) | landed Detent:d04794d7c |
| fixtures-port-zero, frames-session-busy-flake, localhost-dial-everywhere, retained-byte-limit-test | Tasks of old-flakes-disposition | landed Detent:b47837a4d |
| groups-upload-stall-cause | A task of consensus-transport; cause named by groups-upload-3s-class and groups-upload-stall | landed `consensus:84608cc`, `consensus:c782db1` |
| journal-open-single-read | Superseded by journal-bound-first-open | landed `journal:a2d65da` |
| managed-failover-isolated-leader | Fixed at the voter in voter-read-freshness A5 (D144); its probe and test are inputs | blocked |
| managed-relay-ipv6-flake | Not reproducible (52 local runs, 10x2 CI) | none, by decision |
| namespace-local-cursor | Folded into dense-distribution-build; its flat-v1 removal (D95) leaves docs for legacy-i | landed Detent:1dcb82930; docs planned |
| namespace-s4-s10 | Split by D53 into namespace-measure, s4, s5-1, s5-2, s6, s7, s8 and s9-s10 | landed except s9-s10 (planned) |
| namespace-s6-v1-removal | Folded into dense-distribution-build; J11 (relay ledger) with it | landed Detent:1dcb82930 |
| namespace-s7-wire | Split by D88 into namespace-s7-ids and namespace-s7-store | landed Detent:e6471f48d, Detent:c28e8b0c4 |
| observability-core | Deferred after the release (D171) | MISSING (by owner deferral; see OUT) |
| paged-decode-one-shape, w2-leftovers | Tasks of paged-first-touch-one-shape | planned |
| reader-yield-stall | No stall found (trace 261117-212453-69d3b7) | none, by decision |
| transport-admission, transport-group-bytes, transport-receive-bound | Steps of consensus-transport (journal:150-201) | landed `consensus:9bbd632` |

Every dropped quest has a destination except DD5 (never filed) and observability-core (deferred).

---

## 3. Site and doc promises the code does not yet meet

Verified against main by a read of all 59 site pages, README.md, QUICKSTART.md and docs/USAGE.md.
`check_docs.py` reports 33 source-only gaps (9 config keys, 14 HTTP error names, 10 flags), and
`tests/docs/e2e_exceptions.txt` lists 41 runnable blocks with no assertion.

| Promise | Where | Code | Closing quest |
|---|---|---|---|
| The standalone quick start's `managed.json` carries `group`, `epoch` and `principal` | QUICKSTART.md:90-97, docs/USAGE.md:163-172 | The loader refuses unknown fields (`src/detent_delivery/configuration.cc:64-84`) | docs-site-start |
| Poll mode, `delivery_mode`, `poll_interval` | site/faq.md:7-9; durable-relay.md:31; configuration.md:201; architecture/relay.md:41-46; docs/USAGE.md:203-207; README.md:345 | Absent; refused as an unknown field | docs-site-start |
| Bundle relay, per-bundle source, `"mode":"fresh"` | architecture/relay.md:36-62; durable-relay.md:17-27; architecture.md:47; how-it-works.md:67-71,343-345 | Mirror only (`src/detent_relay/configuration.cc:66-68,120`) | docs-site-start |
| Relay health scrub fields | how-it-works.md:489-490 | Logged by the agent only (`managed_host.cc:82`) | docs-site-start |
| v1 sessions documented; v2 (W5) undocumented | http-api/authority.md:181-195 | v2 in `session_request.cc:114-149`; v1 and `/v2/distribution` (`service.cc:741`) to be deleted | namespace-s6-authority-delete, docs-site-start |
| A fresh Open revalidates quorum; a reader never follows a cut-off voter | docs/USAGE.md:203; configuration.md:199; managed-delivery.md:156; http-api/authority.md:208 | Leader contact within `election_max` only (`service_runtime.cc:627-640`) | voter-read-freshness (blocked) |
| Membership change by export/import | operations/authority.md:88-91 | No tool; RESTORE_ARCHITECTURE.md:4 pending | rc4 A1 covers restore only: **MISSING** |
| "3 or 5" voters, IP hosts; no IPv6 or DNS text | operations/authority.md:35; durable-authority.md:154 | 3 to 7 voters and DNS names (`service_options.cc:14-37,257-266`) | docs-site-start |
| A `certificate_sha256` DER pin (true today, changing) | durable-authority.md:163-165; operations/authority.md:75-77; security.md:26-27 | `service_options.cc:262-269` | authority-spki-pins A2 |
| No at-rest encryption statement | security.md (absent) | n/a | **MISSING** (rc5 input only) |
| Homebrew installs `detent-authority` | installation.md:13-18 | The tap pins Detent:323b9719, which has `src/detentd` (`packaging/homebrew/detent.rb:15`) | rc5 A8, held by D22 |
| An upgrade and rollback procedure; "image version 1" | operations/upgrading.md:16 | Formats are DTPAGE03/DTROOT03; no `--version`; no tags | rc5 A4/A5/A8; version **MISSING** |
| Observability: usage, Prometheus, versioned health schema | D47; health.md:52-56; observability.md:45-49 | Absent | **MISSING** (D171) |
| Every benchmark number has an artifact | benchmarks.md:5,18,25-33,80-81; index.mdx:21 | The 198.2 ns figure has no artifact; the update table is empty; the footprint is from a removed agent | rc2 A7, rc3 A9; footprint **MISSING** |
| Fixed limits that are configurable; `delivery_limits` and `image_limits` undocumented | http-api/authority.md:212-227; limits.md:45-61 | `service_options.cc:77-98,185` | docs-site-start, rc3 A9 |
| FreeBSD qualified | about.md:37; installation.md:34; architecture/authority.md:135 | `ci.yml:25` `freebsd: false` | rc5 A1 |
| "Nothing needs configuring" | configuration.md:5 | No source is a hard error (D11) | docs-site-start |
| rc.d script names `detent-authority` | services.md:96,99 | `packaging/rc.d/detent_authority` | docs-site-start |
| "Three programs"; no detent-relay CLI page | cli.md:5 | `detent-relay` is installed (`src/CMakeLists.txt:107`) | docs-site-start |
| Flat 192-byte image, DTSELECT | architecture/delivery.md:51-77 | Gone | legacy-i, docs-site-start |
| `--status` output | next.md:19; shell-and-agent.md:102; cli/detent-agent.md:48 | Prints `namespace=` (`src/detent_agent/main.cc:135`) | docs-site-start |
| Landed work called unbuilt (S3b, blocks, slot 0) | how-it-works.md:23,26,273,308-310,386,492-496 | Landed | docs-site-start |
| PATCH routes | README.md:94,337 | None | docs-site-start |
| "bool and int" | about.md:11; welcome.md:12 | One int64 type (D65) | docs-site-start |
| Dependencies list | architecture/dependencies.md:43-57 | Missing journal, completion, wheel, persistent-map and allocators | docs-site-start |
| "distributor" | site/astro.config.mjs:78 | Renamed | docs-site-start |
| Scale targets as requirements: voter replacement, ingestion tier, policy identity, 250k agents, p99 1 s propagation | docs/SCALE_TARGETS.md:34,114-116,129-132,178 | None, or decided otherwise (D47 #26) | **MISSING** (no quest, no doc correction) |
| Roadmap stages "5C opt-in format configuration" | roadmap.md:76 | legacy-i removed it | docs-site-start |

---

## 4. RC exits: closure criteria, quests, and what is unplanned

### RC-1 Required integration

- **Closure** (PLAN:20; RP:13): reviewed public pins, deleted private engines, compatible bytes, failure and lifetime checks, each component recorded separately.
- **Landed:** resource-adoption and persistent-map-adoption (EX-1, EX-4); the M1b library quests; pin-wave.
- **Closes it:** http-client-adoption (EX-2), msgpack-adoption (EX-3), rc1-integration A1-A5, detent-on-drivers, worker-pump-removal, authority-spki-pins, consensus-fetch-off-group-loops, consensus-transport-budgets, consensus-links-boot-tiebreak, journal-clean-close, consensus-lazy-noop-close, multi-voter-idle-wake and authority-restart-wake.
- **Unplanned:**
  1. rc1 A1-A4 are unsplit ("the lead splits A1 to A4 when M2 starts", Q:rc1-integration Decisions 3), and M2 has started (2 of 6 quests landed).
  2. A2 waits on "a Xapiand quest once it exists": no Xapiand quest id is named.
  3. A2's "old-state recovery, mixed-version refusal and rollback" contradicts D43 (greenfield, no compatibility before RC-5). It needs a ruling that restates it as a refusal of any old format.
  4. D81's connection-policy adoption has no criterion.
  5. "A3 HTTP log completion observer" has had no design since 2026-10-27.

### RC-2 Client performance and updates

- **Closure** (PLAN:21; RP:14): the sub-millisecond resident first read held, measured limits recorded, and daemon preparation measured apart from attachment.
- **Landed:** dense-pages, reader-s6, first-read-1ms, legacy-h, delta-plan-*.
- **Closes it:** rc2-client-performance A1-A7, paged-first-touch-one-shape, reader-s7-s9 (to close as met), paged-find-absent-cost (off path).
- **Unplanned:**
  1. rc2 A1 says "200/200, strict", but D121 and D140 made 200/200 a target and p99 a branch-vs-main gate. The criterion must be restated before M3, or it cannot pass on this host (main is 199/200 in 3 of 6 runs, D121).
  2. The cold first read via the bindings and `detent get` cold and warm (ST:159-161).
  3. Cross-platform runs (Linux, FreeBSD) per D177.

### RC-3 Sustained capacity

- **Closure** (PLAN:22; RP:15): a published operating envelope on the actual topology; 10M does not raise the ceiling.
- **Landed:** namespace S1-S8, dense-distribution-build, warm-relay-agent-boot, restart-capacity, seeding-waits, relay-snapshot-lifecycle.
- **Closes it:** rc3-sustained-capacity A1-A9 (unsplit) and namespace-s9-s10 (unsplit; S10 depends on strata Track C2).
- **Unplanned:**
  1. DD5.
  2. ST's propagation, throughput and ingestion-tier targets.
  3. Restart times.
  4. The D177 platform audit.
  5. The 250k-agent and 10k-publisher targets (PLAN:26) cannot be qualified on one host under D16. RP:57 says those limits go into the contract explicitly, but no criterion records "unqualified at release".

### RC-4 Failure and restoration

- **Closure** (PLAN:23; RP:16): complete-state and durable recovery checks pass.
- **Landed:** managed-failover, the journal durability quests, dense-power-cut-cycles, namespace-s3b.
- **Closes it:** rc4-restoration A1-A4 (critical; it needs owner approval and a design review before building), voter-read-freshness and detent-faultlab.
- **Unplanned:**
  1. The membership-change-by-export promise.
  2. No restore implementation exists: RESTORE_ARCHITECTURE.md:4 says "pending", and it is the largest unbuilt component on the path.

### RC-5 Composed release candidate

- **Closure** (PLAN:24; RP:17): the integrated source and exact dependency closure qualified; installation and limits documented.
- **Closes it:** rc5-release-candidate A1-A8, server-composition-adoption, history-batch-descriptors, legacy-i, namespace-s6-authority-delete, docs-site-start, legacy-h-lifecycle-docs, ninja-only, and the three relay flake quests.
- **Unplanned:**
  1. Docs waves 2-4 and the final pass.
  2. `--version`.
  3. deb, rpm and container images.
  4. The at-rest statement.
  5. D80's 2nd and 3rd signals.
  6. FreeBSD CI.
  7. The Linux NFSv4 and FreeBSD ACL hosts for A1, which no local VM provides.
  8. A4 "compatible upgrade and rollback" needs the same D43 restatement as RC-1 A2.

---

## 5. Cross-campaign: what Xapiand counts on from Detent

Sources: Xapiand's PLAN.md (`X-PLAN:n`, read-only), Xapiand's RELEASE_MAP.md "Needs from shared
libraries" and "Counting on, not yet a quest", both campaigns' messages, and Xapiand hunt.md.

### 5.1 Landed, and what Xapiand relies on

1. The coroutine drivers for journal and consensus (`journal:7c08540`, `consensus:57745e8`; X-PLAN:203).
2. task cancellation and the one coroutine type, with http and reactor on task (X-PLAN:202).
3. One timer wheel and `blocking_scheduler` (`wheel:bfd72bc`, `task:47d50f3`, `task:95798a0`).
4. The ten `detent:*` prerequisites of Xapiand's group-core:
   - witness removal sink,
   - worker release,
   - peers attempts bound,
   - blocking hold loop,
   - heal snapshot stall,
   - journal host guards,
   - hold loop required,
   - batch turn room,
   - the two drivers.
5. Late append, with its tests (`consensus:771e1bb`, `consensus:a292fd0`; X-PLAN:268).
6. `Driver::close` frees a fenced row (`consensus:377e472`; X-PLAN:300).
7. Quiescence and idle bytes (`consensus:5ebf834`; X-PLAN:297).
8. A closed id recovers, and `group_io` is O(1) (`journal:4d364f1`, `journal:6a37f19`).
9. Idle groups leave the log (`journal:a76ef25`; X-PLAN:333).
10. Driver install (`consensus:8780e44`).
11. Flow and pipelining (`consensus:e58ea96`, `consensus:81de52e`; X-PLAN:346).
12. Full-window stall (`consensus:5a114dd`; X-PLAN:350).
13. Leaving-member removal (`consensus:a73c6e3`).
14. Apply gap (`consensus:4b0b214`).
15. The journal silent-loss set (`journal:c8e7f69`, `journal:8b063a1`, `journal:178030b`, `journal:4eb8165`, `journal:a2d65da`; X-PLAN:356).
16. Loop handoff (`journal:335b1b5`).
17. `FUZZ_DECODER` (`journal:9cdaa34`).
18. B4 replica delete (`consensus:901b677`).
19. B28 TimeoutNow (`consensus:3a2904c`).
20. The server-composition pieces (`task:f5d7580`, `cpp-libraries:0579a1a`).
21. Prism's adoption (`prism:a87fa0f`, `prism:5487d43`).
22. The allocators single body, with Xapiand's tracked new/delete A/B row (`allocators:82657e4`, msg-409).
23. Journal sync mode, consumed by pin-wave (Detent:dbd4d4f73; X-PLAN:362).

### 5.2 Open on Xapiand's critical path (Detent delivers)

| Need | Quest | State | Blocks in Xapiand |
|---|---|---|---|
| B29: a held link of another boot yields | consensus-links-boot-tiebreak | planned; starts first under D178, after fetch-off | X1 `cluster` A11 |
| B29's second symptom: `check_boot` given both hellos | none | MISSING (IN RC-1 ✘33) | X1 |
| Fetch replies off the group loops (an API change: `HostTransport(loops, bulk)`) | consensus-fetch-off-group-loops | in review | X1, X6; gates the next two |
| Clean close: closed hard state in the table, closes commit once (D176, X D186) | journal-clean-close | active | X5, X6; then xapiand:clean-close and arm64-flakes |
| Lazy NoOp; a read-only group closes into the table | consensus-lazy-noop-close | planned | X5, X6 |
| Join identity files synced durably | consensus-join-identity-sync | planned | X1 A9-A11 |
| Window and queue count wire bytes (from Xapiand msg-190) | consensus-transport-budgets | planned, after split-consensus | X2 via track-c |
| SPKI, the one pin kind (X D159 F11) | authority-spki-pins, worker-pump-removal A4 | planned (duplicated) | consensus surfaces Xapiand pins |
| Multicast seeds consumer | detent-multicast-seeds | planned | none (Detent's feature) |
| Rule-5 damage across a power cut; the vanished-segment rule (X D184) | none | MISSING (IN RC-4 ✘10, ✘11) | X2 R2 |
| Sealer re-call with room left; fenced row parks; task TSan flake; docs runner | none | OUT, recommended in | none hard |

### 5.3 What Detent counts on from Xapiand

1. **strata Track C2**, needed for namespace S10. The C2 report landed at strata:560e8851, but `xapiand:track-c` is blocked on the owner's `--no-ci` call. (Q:namespace-s9-s10:8)
2. **The "finalized consensus transport" gate** (rc1 A2) is ordered after "a Xapiand quest once it exists". No id is named, so the RC-1 gate is open-ended.
3. **http-limits** (D72/D81): landed `http:aed0314`. server-composition-adoption consumes it.
4. **Xapiand-built consensus pieces:**
   - multicast-seeds (`consensus:8801b99`),
   - node-admission (`consensus:42a8cde`),
   - join-v2 (`consensus:5e22cf0`),
   - rpc-lane (`consensus:e1f249d8`),
   - request-install (`consensus:6e1122cc`),

   all landed. They unblock detent-multicast-seeds, authority-spki-pins and split-consensus.
5. **Xapiand's own server-composition adoption** (lifecycle-adoption quests 5-11, D122's order) is filed nowhere. The note has been CURRENT since 2026-11-19. D122's "one shape for every daemon" is incomplete until it exists. That is Xapiand's to file; we should raise it.
6. **The portable RPM workflow** (X D160): neither campaign has a quest.

### 5.4 Pins (D178: features at milestone boundaries, blocking or correctness fixes when landed)

1. Detent's pins against library mains:
   - consensus is 32 commits behind `consensus:6f7d92d`,
   - journal 6 behind `journal:cf2bebb`,
   - allocators 10 behind `allocators:82657e4`,
   - persistent_map 1 behind.

   They move at M2's close, or at once for a correctness fix such as B29 or clean close.
2. strata's consensus pin predates B4 and B28 (msg-493, msg-518). Xapiand master's http pin `http:eb08b59` lacks half-close and limits, and its reactor pin lacks server composition. These are Xapiand's moves.

### 5.5 Declined, deferred or "later" (for the shared map)

1. `acquire_directory_reader` was declined and removed (`completion:3f82cda`; msg-28/29).
2. Detent declined to own journal sync mode; Xapiand built it (msg-321, msg-336).
3. Detent declined to fold request-install into driver-pipeline; Xapiand built it (msg-229).
4. Journal group delete: "file it on your side" (msg-187). Landed as xapiand:journal-group-delete.
5. SPKI for Peers: deferred to worker-pump-removal (msg-274).
6. split-consensus step 2: deferred and unfiled (msg-233).
7. GitHub triage (msg-13):
   - #25 and #26 went to the owner (D47).
   - #11 (packaging) and #28 (sandboxing) sit as rc5 inputs, not criteria.
8. The shared docs runner is "later" (X-msg-10). Detent's runner has landed, so Xapiand's row is stale.
9. The docs-check rule between waves is pending with the owner (X-msg-344).
10. Clean close's rebase and deferred-ballot variants were dropped as unsound (msg-488, msg-490).
11. Detent dropped its `after xapiand:xapiand-lifecycle` edge (msg-195). The adoption order is now Prism, then Detent, then Xapiand (unfiled).
12. Xapiand's map lists the faultlab PeerMesh and relay-crash moves as missing. detent-faultlab's outcome covers both (planned).

> Status: DRAFT (2026-12-08). Release item R1 (PLAN.md D193): what detent-agent builds from fetched data on the release workload, what each costs, and the change that removes it or the reason it stays. Quest: agent-no-tree-builds, task T1. Code read and measured at `Detent:b6368ffd` (main).

# detent-agent builds no trees: the inventory

On the relay arm, a booting or restarting agent builds nothing: it verifies the relay's pages and writes them. It builds in two places. Each warm update that arrives as records repacks the changed paths (B1). Compaction relocates the pages of sparse segments (B4). The relay-less arm also builds the whole store at boot (B2). B1 stays because the pages for a scattered update cost 2 to 135 times the records' bytes on the wire (dense-distribution D6), and a receiver of those pages hashes the same bytes anyway. B4 stays because files are per-agent, so no source can ship this agent's layout. B2 stays while the authority builds no pages (D160). The lead ruled both: B1 stays (PLAN.md D194) and the direct arm stays with B2 (D195). No build is marked avoidable, so A2's counter reads the listed builds and A3 checks them by value; one counter per build site (D2) proves the list.

PENDING: the 1M numbers of P1 to P3.

## The workload

last-mile-reads defines the release workload (`docs/design/last-mile-reads.md` on `quest/detent/last-mile-reads`, "The agent's side (R1)"): a cold bootstrap of a 100,000-knob store from its source, then one-knob transactions at 10 a second round-robin over the namespaces, then a restart onto the durable store, in two shapes, S4 (4 namespaces of 25,000) and S1000 (1,000 of 100). That design has not landed. The probes here use:

| Part | Probed | Against last-mile-reads |
| --- | --- | --- |
| Store | The capacity fixtures `100000-main` (100K keys in `load0`..`load3`) and `1000000-main` (1M, the same four namespaces) | `100000-main` is S4's shape; S1000 is not probed (C4); 1M is the scale target (`docs/SCALE_TARGETS.md`) |
| Topology | Authority (3 voters) -> one mirror relay -> one agent opened with `"pages":true` (relay arm); the agent on the authority (direct arm) | last-mile-reads names "its source" without a topology. Relays are the build tier (dense-distribution D7, PLAN.md D160), so the relay arm is the release topology; the direct arm is priced beside it |
| Updates | 1- and 10-key transactions, alternating, from 4 producers as fast as the authority takes them (84 transactions, 444 keys in 10 s at 100K) | Heavier than 10 one-knob transactions a second; the same frame kinds and builders run |
| Events | Cold boot, steady updates, one clustered rewrite while the relay is paused, restart | The same, plus the clustered rewrite, which takes the pages-delta path (B3) |
| Host | Intel Core i9-9980HK, 8 cores, 32 GiB, macOS 15, x86_64 release build | The campaign's measurement host |

Which builder runs depends on the frame kind and the agent's base, not on the store's size or shape (`src/detent_delivery/coordinator.cc:425-546`), so the rows hold on both shapes; the costs scale with the change and the namespace's size.

## What counts as a build

A build composes bytes that a source could have composed and shipped: a page, a root, an index, or any sorted or hashed structure derived from fetched data. The paged layer already splits its SHA-256 work this way. `count_build_hash` counts the page digests and pack checksums of pages the agent composed itself (`src/detent_local/paged_packer.cc:560`, `src/detent_local/paged_segment_builder.cc:100`); every other hash counts as checking (`include/detent_delivery/hash_stats.hh:6-8`). The agent logs both: "hashed N bytes since start: B to build, C to check" (`src/detent_agent/managed_host.cc:76`).

Verification is not a build. A received transfer's pages get their digests and pack checksums recomputed (dense-distribution D4), but the pages and their order are the sender's: the receiver fills only fields it can derive, and refuses a tree packed any other way.

## How it was measured

One harness, `probe.py` with `row.sh` and `attrib.py` in the worktree's `.scratch/agent-no-tree-builds/`, runs as `campaign job submit --commit main` jobs of at most 10 minutes. It clones the fixture's voters, starts the cohort through `tests/detent_system` (`ManagedCohort`, compaction at its 60 s default) and runs the phases in order. Each phase runs macOS `sample` on the agent at 1 ms and records the agent's CPU (`ps`), peak RSS (every 0.25 s), the store's files and bytes, and the agent's log lines (hash counters, page transfers, syncs). `attrib.py` counts the samples whose stack holds each frame, once per stack: one sample is one millisecond of one thread, so a builder's samples are its thread time.

| Job | What | Level |
| --- | --- | --- |
| `261208-074440-ae7065` | 100K relay: boot, steady 10 s, bulk 2,000 keys, restart | light (smoke) |
| `261208-074453-a81dab` | 100K direct: boot, steady 10 s, restart | light (smoke) |
| `261208-074457-077091` | P1, 1M relay: boot, steady 60 s, restart | strict |
| `261208-074501-69b46e` | P2, 1M direct: boot, steady 60 s, restart | strict |
| `261208-074505-ffc2ca` | P3, 100K relay: steady 30 s, bulk 25,000 keys, restart | strict |

Light jobs share the machine, so their milliseconds are upper bounds; the strict rows are the costs quoted.

## The inventory

Every place the agent composes bytes from fetched data, by the coordinator's paths. "When" names the frame and base that select it.

| # | What it builds | When | Code | Cost (job) | Verdict |
| --- | --- | --- | --- | --- | --- |
| B1 | The changed paths' pages, their packs and a new root: records decoded into leaves, applied to a trie overlay, the packer rerun bottom-up, hashed and sealed (dense-pages D7) | Every warm update the source sends as records (an `Entries` or `Blocks` frame over the agent's base): both arms, every steady update | `PagedDeltaPlanBuilder` (`src/detent_local/paged_delta_plan.cc:8-73`): `DeltaLeaves`, `TrieOverlay`, `SparsePlanFinalizer` (`OverlayAssembler`, `PagedPacker`); `coordinator.cc:487-504` | 100K relay, steady 10 s: 205 ms of thread time under `PagedDeltaPlanBuilder::Work::step`, 51 of them the finalizer's warm validation of its own output; 222,131 bytes hashed to build; agent CPU 0.81 s in the phase (ae7065). PENDING P1, P3 | Stays (D3, PLAN.md D194) |
| B2 | The whole namespace: the records full copy encoded into pages and packs, then the image validated | A records full copy (a `FullCopy` frame): the direct arm's boot; on the relay arm only as dense-distribution D9's fallback, after a refused transfer or while the relay has no canonical copy | `PagedSnapshotPlanBuilder` over a `ValidatedSnapshot` (`src/detent_local/paged_snapshot_plan.cc:6-22`, `:57-62`); `coordinator.cc:467-485` | Relay arm boot: 0 bytes hashed to build (ae7065). PENDING a81dab, P2 | Stays on the direct arm (D4, PLAN.md D195); a fallback on the relay arm (D5) |
| B3 | Nothing: a pages full copy or a pages delta is verified and written, its derived fields filled (dense-distribution D4) | A `Pages` frame: the relay arm's boot, a receiver below the cut, and deltas the relay finds smaller as pages (clustered changes) | `receive_image` + `PagedSnapshotPlanBuilder` (`coordinator.cc:440-466`); `receive_delta` + `PagedTransferPlanBuilder` (`coordinator.cc:506-546`) | 100K relay boot: 4 transfers of 2,470,101 bytes, 0 bytes hashed to build, 4,997,838 to check; `receive_image` 59 ms, plan and validation 48 ms; selected in 1.39 s, peak RSS 18.7 MB (ae7065). PENDING P1 boot, P3 bulk | Not a build; its build count stays 0 (D2) |
| B4 | Relocated pages: the live pages of up to 8 sparse segments and the paths above them, rewritten into new segments under a new root at the same state commitment | Every `compaction_interval` (60 s), one namespace in name order, when a segment's live bytes fall under half its length (`coordinator.cc:740-812`) | `PagedCompactionBuilder` (`src/detent_local/paged_compaction_plan.cc:6-66`), `TrieOverlay::begin_relocation` | 100K relay, bulk phase: 5 ms (ae7065). PENDING P1, P3 | Stays (D6): files are per-agent |
| B5 | Nothing: a full copy at the base's own cursor is proven equal to the base (`StateEquivalence`) and publishes nothing | Maintenance and repair full copies | `paged_snapshot_plan.cc:94-100` | Not on the workload | Not a build |
| B6 | In-memory bookkeeping: per-segment reachability, the override histogram, key and string counts | Each plan the validators finish (B1 to B3) | `paged_snapshot_plan.cc:79-92` | Inside the validators' samples; no pass of its own | Stays (D7) |
| B7 | Nothing: restart opens the selected generations as trusted (`TrustedRestart`), the segment registry from `.live` records | Restart onto the durable store | `src/detent_local/generation.cc:438-446` | 100K relay: ready in 81 ms; no builder frame sampled; 59 busy samples, mostly the scrub (ae7065). PENDING P1 | Not a build |

The agent's steady cost is not its builds. In the 100K relay steady phase, 7,956 of 8,341 busy samples sit under `AgentStore::`, publication's file work: `linkat` 2,263, `__unlinkat` 2,059, `fcntl` (`F_FULLFSYNC`) 1,211, `pwrite` 757, `fsync` 692 (ae7065). B1 is 205 of them. R1 leaves publication alone; it belongs to last-mile-reads and the durability quests.

## Decisions

### D1. A build is what `count_build_hash` counts

The inventory's test for "builds a tree" is the paged layer's existing split: the agent composed the bytes and computed their digest. It needs no new definition, and a test can read it by value. Alternatives: counting builder constructions, which counts B5 and B3's plan builders that compose nothing; sampling, which is not a test.

### D2. One counter per build site, read by value

`delivery::HashStats` counts build hashes for the whole process (`include/detent_delivery/hash_stats.hh:9-27`); A2 and A3 need the site. The coordinator's diagnostic gains one count per site, bumped when the site's plan is taken: `records_delta` (B1), `records_full_copy` (B2) and `compaction` (B4), and beside them the verifying sites `pages_full_copy` and `pages_delta` (B3) and `unchanged` (B5). Each build site also adds the build-hash bytes its worker ran (the `HashStats` difference across the worker, which runs one build at a time). The agent logs the counts with the hash line it writes today. Alternative: an allocation probe; it measures memory, not composition, and verification allocates too.

### D3. B1 stays: records for scattered updates

A warm update of scattered keys sent as pages costs 2.07 to 135 times its records' bytes as sent: 6.7 MB against 108 KB for 10,000 uniform updates at 5M, and 1.5 GB against 12 MB per agent-day at moderate churn polled every minute (dense-distribution, Abstract and D6). A receiver of those pages hashes the same new pages B1 hashes (dense-distribution D4: "the SHA-256 input is what the records path would hash"), so pages would remove only B1's decode, overlay and packer share. D6 already sends pages when they are smaller (clustered changes), and the agent then takes B3. The lead ruled B1 stays (PLAN.md D194, Q1); a 1M cost that outweighs the bytes reopens it. PENDING: that share at 1M (P1) and a pages delta's receive cost (P3).

### D4. B2 stays on the direct arm while the authority builds no pages

D160: "the authority builds no pages or roots; relays stay the build tier". An agent on the authority receives a records full copy and builds. B2 leaves that arm only if D160 is reversed or the supported topology requires a relay; the lead ruled the direct arm stays with B2 listed (PLAN.md D195, Q2).

### D5. B2 stays as the relay arm's fallback

A refused transfer, or a relay without a canonical copy, falls back to records (dense-distribution D9). It is the correctness path for a relay fault; D2's count reads 0 on a healthy run, and C2 checks it.

### D6. B4 stays: files are per-agent

Pages are canonical after deltas; files are not (dense-pages Limit 3). No source holds this agent's segment layout, so none can ship it compacted. Relocation computes no page digest (dense-pages D8), only the new segments' pack checksums. Fetching a fresh full copy instead would cost the namespace's whole transfer (25.7 MB at 5M) per compaction to save a pack hash.

### D7. Verification's bookkeeping stays

B6 is filled by the walk that verifies the pages. Shipping it would add bytes and a check of its own, and save no pass.

## Contracts

- D2's counts are part of the coordinator's diagnostic and the agent's log; they change no byte on disk or on the wire.
- No decision here changes the publication format or the wire. Q1 (b) changes which encoding the relay picks (dense-distribution D6's rule), not the encodings; it needs no format review, but it changes wire bytes, so the owner rules on it first.

## Checks

- C1 (A1): this document and its jobs (`campaign job show ID`).
- C2 (A2, A3): a system test on the relay arm at 100K (the probe's phases, without `sample`, in `tests/detent_system`) reads D2's counts by value: after boot `records_full_copy = 0` and `pages_full_copy = 4`; after steady updates `records_delta > 0`, and the built bytes equal B1's and B4's; a restart adds no count. A `--fails-without` job at a mutant that answers the agent's boot with a records full copy shows the test fails when B2 returns.
- C3 (A4): an exclusive A/B against main on the same workload records the agent's CPU, peak RSS and convergence latency, with an A/A. D2 adds counters only, so the gap should sit inside the A/A.
- C4: the probes rerun on S1000 and on last-mile-reads' 10-per-second stream once its A1 lands. The rows stay unless a builder outside B1 to B7 shows in the samples.

## Questions ruled

- **Q1. Pages for every warm update?** (a) Keep dense-distribution D6: records for scattered updates, and B1 builds the changed paths. (b) The relay sends pages for every delta its window holds: B1 leaves the relay arm, at 2 to 135 times the wire bytes per scattered update and the same hashing. (c) (b) as an agent option. Ruled (a), PLAN.md D194.
- **Q2. The direct arm.** (a) Keep it supported, with B2 listed and D160 its reason. (b) Require a relay for the release, so B2 leaves the workload. (c) Reverse D160 for full copies only. Ruled (a), PLAN.md D195.

## First steps

1. D2's counters in the coordinator diagnostic and the agent's log line (no behavior change; may land early).
2. C2's system test and its mutant.
3. C3's A/B.

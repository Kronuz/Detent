> Status: for design review (2026-12-08). Release item R1 (PLAN.md D193): what detent-agent builds from fetched data on the release workload, what each costs, and the change that removes it or the reason it stays. Quest: agent-no-tree-builds, task T1. Code read and measured at `Detent:b6368ffd` (main).

# detent-agent builds no trees: the inventory

On the relay arm, a booting agent builds nothing: it verifies the relay's pages and writes them, and a restarting one opens its store as trusted. It builds in three places. Each warm update that arrives as records repacks the changed paths (B1). Compaction relocates the pages of sparse segments (B4), once at start and every minute after. Every publication re-encodes the `selected` table whole (B8). The relay-less arm also builds the whole store at boot (B2). B1 stays because the pages for a scattered update cost 2 to 135 times the records' bytes on the wire (dense-distribution D6), and a receiver of those pages hashes the same bytes anyway. B4 and B8 stay because files and generations are per-agent, so no source can ship this agent's layout or its table. B2 stays while the authority builds no pages (D160). The lead ruled both: B1 stays (PLAN.md D194) and the direct arm stays with B2 (D195). No build is marked avoidable, so A2's counter reads the listed builds and A3 checks them by value; one counter per build site (D2) proves the list.

At 1M (P1, strict), the relay arm's boot builds nothing: 24.7 MB of pages arrive in 4 transfers, 0 bytes are hashed to build, and all four namespaces are selected in 2.80 s at 63.5 MB peak RSS. A minute of steady updates (508 transactions, 2,776 keys) spends 1.31 s of thread time in B1, 2.6 ms a transaction: about 26% of the agent's 4.94 s of CPU in the phase, and 2.2% of one core. The direct arm's boot (P2) builds 48.5 MB of pages in 1.33 s of thread time and selects all four in 4.60 s at 155.7 MB, against the relay arm's 2.80 s and 63.5 MB, and writes the same 67 files and 24,778,639 bytes.

## The workload

last-mile-reads defines the release workload (`docs/design/last-mile-reads.md` on `quest/detent/last-mile-reads`, "The agent's side (R1)"): a cold bootstrap of a 100,000-knob store from its source, then one-knob transactions at 10 a second round-robin over the namespaces, then a restart onto the durable store, in two shapes, S4 (4 namespaces of 25,000) and S1000 (1,000 of 100). That design has not landed. The probes here use:

| Part | Probed | Against last-mile-reads |
| --- | --- | --- |
| Store | The capacity fixtures `100000-main` (100K keys in `load0`..`load3`) and `1000000-main` (1M, the same four namespaces) | `100000-main` is S4's shape; S1000 is not probed (C4); 1M is the scale target (`docs/SCALE_TARGETS.md`) |
| Topology | Authority (3 voters) -> one mirror relay -> one agent opened with `"pages":true` (relay arm); the agent on the authority (direct arm) | last-mile-reads names "its source" without a topology. Relays are the build tier (dense-distribution D7, PLAN.md D160), so the relay arm is the release topology; the direct arm is priced beside it |
| Updates | 1- and 10-key transactions, alternating, from 4 producers as fast as the authority takes them (84 transactions, 444 keys in 10 s at 100K) | Heavier than 10 one-knob transactions a second; the same frame kinds and builders run |
| Events | Cold boot, steady updates, one clustered rewrite while the relay is paused, restart | The same, plus the clustered rewrite, which takes the pages-delta path (B3) |
| Host | Intel Core i9-9980HK, 8 cores, 32 GiB, macOS 15, x86_64 release build | The campaign's measurement host |

Which builder runs depends on the frame kind and the agent's base (`src/detent_delivery/coordinator.cc:425-546`), so the rows hold on both shapes. The frame kind is the relay's choice, the smaller encoding (dense-distribution D6), which depends on the namespace's size and the change's clustering, so S1000's mix of B1 and B3 can differ from S4's (C4). The costs scale with the change and the namespace's size; B8's scales with the number of namespaces.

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

Light jobs share the machine, so their milliseconds are upper bounds; the strict rows are the costs quoted. Each cost is one run per arm (n=1), and peak RSS is `ps` polled every 0.25 s; the gaps quoted between arms are far above that noise, and C3 repeats them. B8's cost at S1000 is a separate strict job, `261208-093804-ae167a`: `table_bench.cc` in the same directory times the publication's table step (copy the table, replace one entry, encode it) at 4 to 100,000 entries, the median of 11 batches, built at `Detent:338c3037` (this branch with main at `0fa47cfd` merged in); it excludes the write and fsync, which are publication's file work.

The agent writes its hash line only when a publication's sync shape changes (`src/detent_agent/managed_host.cc:69-78`), so a "hashed" reading is the running total at that line, a lower bound for its phase, and a phase with no line has no reading. The samples are the per-phase measure. `sample` and the CPU baseline start tens of milliseconds after the agent starts, so work done before then shows in the counters only: B4 at restart has bytes but no measured CPU or I/O.

## The inventory

Every place the agent composes bytes from fetched data, by the coordinator's paths. "When" names the frame and base that select it.

| # | What it builds | When | Code | Cost (job) | Verdict |
| --- | --- | --- | --- | --- | --- |
| B1 | The changed paths' pages, their packs and a new root: records decoded into leaves, applied to a trie overlay, the packer rerun bottom-up, hashed and sealed (dense-pages D7) | Every warm update the source sends as records (an `Entries` or `Blocks` frame over the agent's base): both arms, every steady update | `PagedDeltaPlanBuilder` (`src/detent_local/paged_delta_plan.cc:8-73`): `DeltaLeaves`, `TrieOverlay`, `SparsePlanFinalizer` (`OverlayAssembler`, `PagedPacker`); `coordinator.cc:487-504` | Thread time under `PagedDeltaPlanBuilder::Work::step`. 1M relay, steady 60 s, 508 transactions, 2,776 keys: 1,309 ms (2.6 ms a transaction), of it the finalizer 1,270 (assembler 936, packer 793, warm validation of its own output 315) and SHA-256 334; at least 48,182,236 bytes hashed to build by the phase's last line; agent CPU 4.94 s, peak RSS 112.6 MB (P1). 1M direct: 1,382 ms for 528 transactions (P2). 100K relay, steady 30 s: 443 ms for 268 transactions (P3) | Stays (D3, PLAN.md D194) |
| B2 | The whole namespace: the records full copy encoded into pages and packs, then the image validated | A records full copy (a `FullCopy` frame): the direct arm's boot; on the relay arm only as dense-distribution D9's fallback, after a refused transfer or while the relay has no canonical copy | `PagedSnapshotPlanBuilder` over a `ValidatedSnapshot` (`src/detent_local/paged_snapshot_plan.cc:6-22`, `:57-62`); `coordinator.cc:467-485` | 1M direct boot: 1,333 ms under `PagedSnapshotPlanBuilder::step` (snapshot builder 1,101, packer 545, validation 209); 48,523,846 bytes hashed to build; agent CPU 2.33 s, peak RSS 155.7 MB, selected in 4.60 s (P2). 100K direct boot: 245 ms, 4,851,757 bytes to build (a81dab). Relay arm boot: 0 bytes to build (P1, ae7065) | Stays on the direct arm (D4, PLAN.md D195); a fallback on the relay arm (D5) |
| B3 | Nothing: a pages full copy or a pages delta is verified and written, its derived fields filled (dense-distribution D4) | A `Pages` frame: the relay arm's boot, a receiver below the cut, and deltas the relay finds smaller as pages (clustered changes) | `receive_image` + `PagedSnapshotPlanBuilder` (`coordinator.cc:440-466`); `receive_delta` + `PagedTransferPlanBuilder` (`coordinator.cc:506-546`) | 1M relay boot: 4 transfers of 24,704,901 bytes, 0 bytes hashed to build, 12,128,883 to check by the first namespace's line; `receive_image` 261 ms, plan and validation 205 ms; agent CPU 0.94 s, peak RSS 63.5 MB, selected in 2.80 s (P1). 100K: 4 transfers of 2,470,101 bytes, selected in 1.39 s at 18.7 MB (ae7065). P3's bulk rewrote all of `load0` and arrived as a pages full copy (transfer 5, 617,526 bytes, the boot's size). No probe took the pages-delta path (`receive_delta` in no sample; C4) | Not a build; its build count stays 0 (D2) |
| B4 | Relocated pages: the live pages of up to 8 sparse segments and the paths above them, rewritten into new segments under a new root at the same state commitment | Every `compaction_interval` (60 s), one namespace in name order, when a segment's live bytes fall under half its length (`coordinator.cc:740-812`); the first check is due at start (`next_compaction_check` starts at the epoch, `coordinator.cc:189`), so a restart compacts one namespace at once | `PagedCompactionBuilder` (`src/detent_local/paged_compaction_plan.cc:6-66`), `TrieOverlay::begin_relocation` | 1M relay, steady 60 s: 5 ms of thread time (P1). Restart: 305,218 bytes hashed to build at 1M relay (P1), 296,098 direct (P2), 110,323 at 100K (a81dab), published after ready (P1: ready 08:17:05.906, published 08:17:06.053) and before the sampler attached, so its CPU is unmeasured. 100K relay, bulk phase: 5 ms (ae7065) | Stays (D6): files are per-agent |
| B5 | Nothing: a full copy at the base's own cursor is proven equal to the base (`StateEquivalence`) and publishes nothing | Maintenance and repair full copies | `paged_snapshot_plan.cc:94-100` | Not on the workload | Not a build |
| B6 | In-memory bookkeeping: per-segment reachability, the override histogram, key and string counts | Each plan the validators finish (B1 to B3) | `paged_snapshot_plan.cc:79-92` | Inside the validators' samples; no pass of its own | Stays (D7) |
| B7 | Nothing: restart opens the selected generations as trusted (`TrustedRestart`), the segment registry from `.live` records | Restart onto the durable store | `src/detent_local/generation.cc:438-446` | 1M relay: ready in 66 ms, agent CPU 0.10 s after the baseline, peak RSS 16.6 MB; no builder frame sampled, 96 busy samples, the scrub and log writes (P1). 1M direct: ready in 61 ms (P2). The restart's built bytes are B4's | Not a build |
| B8 | The `selected` table: every selected namespace's entry (name, cursor, slot, generation id, root and `.read` digests), sorted by name, laid out in 4 KiB pages with a prefix-index record per page, a SHA-256 per page and one over the header and index; written, fsynced and renamed over `selected` | Every publication (`AgentStore` publish), whatever changed: boot, each warm update, compaction | `encode_table(next)` (`src/detent_local/agent_store.cc:436-475`, `src/detent_local/store_table.cc:164-218`) | S4: 2 samples under `encode_table` in P1's steady minute, 1 in P3's; it is not in `count_build_hash`. The table step alone (copy, replace one entry, encode; no write or fsync), median of 11 batches (`261208-093804-ae167a`): 3.09 µs for 4 entries (725 bytes), 478.6 µs for 1,000 (147,840 bytes; 450.5 to 555.5), 49.6 ms for 100,000 (14.8 MB), about 0.48 µs an entry. At S1000 and 10 publications a second: 4.8 ms a second, 0.48% of one core, and 1.48 MB a second written | Stays (D8): it names this agent's generations |

B1 is the agent's largest CPU cost in steady state. In P1's steady minute it is 1.31 s of mostly compute against the agent's 4.94 s of CPU, about 26%, and 2.2% of one core. Publication's file work takes more wall time but less CPU: 43,406 of the phase's 46,188 busy samples sit under `AgentStore::`, mostly blocked in system calls (`linkat` 11,539, `fcntl` `F_FULLFSYNC` 8,761, `__unlinkat` 7,742, `fsync` 6,829, `__openat` 4,575, `pwrite` 3,589). A sample is a millisecond of a thread's wall time, blocked or running, so those counts are not CPU. R1 leaves publication's file work alone; it belongs to last-mile-reads and the durability quests.

## Decisions

### D1. A build is what `count_build_hash` counts

The inventory's test for "builds a tree" is the paged layer's existing split: the agent composed the bytes and computed their digest. It needs no new definition, and a test can read it by value. Alternatives: counting builder constructions, which counts B5 and B3's plan builders that compose nothing; sampling, which is not a test.

`count_build_hash` is narrower than A1: it sees the page and pack builds (B1, B2, B4) and nothing else. The other structures the agent derives from fetched data, and why each stays outside it:

- The `selected` table (B8): sorted, paged and hashed, so it is a build in A1's sense; D2 counts it at its own site.
- The `.live` records: one per generation, the segment ownership rows with the root checksum and `.read` digest. They name this agent's segments and are what `TrustedRestart` opens (B7); written with the generation, O(its segments).
- The `change` words: one sequence word per table slot, bumped for the changed slots. A counter array indexed by this agent's slots, not a sorted or hashed structure.
- `SegmentRegistry`, in memory: per-segment reachability, filled by the validating walk (B6) or from `.live` at restart. No source holds this agent's segments.
- `DeltaIndex`, in memory: a received records delta's mutations in key order, collapsing repeated keys. It is B1's first step and counts with B1's site.

### D2. One counter per build site, read by value

`delivery::HashStats` counts build hashes for the whole process (`include/detent_delivery/hash_stats.hh:9-27`); A2 and A3 need the site. The coordinator's diagnostic gains one count per site, bumped when the site's plan is taken: `records_delta` (B1), `records_full_copy` (B2) and `compaction` (B4), and beside them the verifying sites `pages_full_copy` and `pages_delta` (B3) and `unchanged` (B5). Each site also adds the build-hash bytes its worker ran (the `HashStats` difference across the worker, which runs one build at a time). The agent store counts B8 itself: `tables` encoded and their bytes, which are the bytes the table's SHA-256 covers; the coordinator copies them into the diagnostic beside the sync counts it reports today. The agent logs the site counts, their bytes and the process-wide build bytes on a line of their own whenever a count changes, as it logs page transfers (`src/detent_agent/managed_host.cc:80-84`); the hash line prints only when a publication's sync shape changes, so a test cannot read each phase from it.

The invariant that makes the list exact: at every point the diagnostic is read, the process-wide build-hash bytes (`HashStats::built_bytes()`) equal the sum of the build sites' bytes, and the verifying sites' bytes are 0. A build that composes pages anywhere else raises the process-wide total without a site, and the sum no longer matches. Alternative: an allocation probe; it measures memory, not composition, and verification allocates too.

### D3. B1 stays: records for scattered updates

A warm update of scattered keys sent as pages costs 2.07 to 135 times its records' bytes as sent: 6.7 MB against 108 KB for 10,000 uniform updates at 5M, and 1.5 GB against 12 MB per agent-day at moderate churn polled every minute (dense-distribution, Abstract and D6). A receiver of those pages hashes the same new pages B1 hashes (dense-distribution D4: "the SHA-256 input is what the records path would hash"), so pages would remove only B1's decode, overlay and packer share. D6 already sends pages when they are smaller (clustered changes), and the agent then takes B3. The lead ruled B1 stays (PLAN.md D194, Q1); a 1M cost that outweighs the bytes reopens it. It does not: at 1M, B1 is 1,309 ms of thread time a minute (P1), 2.2% of one core. Pages would keep its SHA-256 (334 ms, then counted as checking) and its warm validation (315 ms), so they would save at most the other 660 ms, 1.1% of a core, and ship the pages the agent hashed instead of 2,776 records. A pages delta's receive cost is not measured (no probe took that path; C4), so the 660 ms is an upper bound on the saving.

### D4. B2 stays on the direct arm while the authority builds no pages

D160: "the authority builds no pages or roots; relays stay the build tier". An agent on the authority receives a records full copy and builds. B2 leaves that arm only if D160 is reversed or the supported topology requires a relay; the lead ruled the direct arm stays with B2 listed (PLAN.md D195, Q2).

### D5. B2 stays as the relay arm's fallback

A refused transfer, or a relay without a canonical copy, falls back to records (dense-distribution D9). It is the correctness path for a relay fault; D2's count reads 0 on a healthy run, and C2 checks it.

### D6. B4 stays: files are per-agent

Pages are canonical after deltas; files are not (dense-pages Limit 3). No source holds this agent's segment layout, so none can ship it compacted. Relocation computes no page digest (dense-pages D8), only the new segments' pack checksums. Fetching a fresh full copy instead would cost the namespace's whole transfer (25.7 MB at 5M) per compaction to save a pack hash.

### D7. Verification's bookkeeping stays

B6 is filled by the walk that verifies the pages. Shipping it would add bytes and a check of its own, and save no pass.

### D8. B8 stays: the table names this agent's generations

Each entry holds a generation id, a slot and digests of this agent's own `.image` and `.read` files, so no source can build it. The file is replaced whole on each publication, because `selected` is the switch readers open: written under a temporary name, fsynced and renamed over (`include/detent_local/agent_store.hh:97-98`). Encoding it costs O(namespaces) per publication. Reusing the unchanged pages' bytes and digests would cut the hashing to the changed page and the index, but not the write. That is an efficiency change to a structure the agent must build anyway, so it is not R1's to make. At S1000 the step is 478.6 µs and 147,840 bytes per publication (`261208-093804-ae167a`): 0.48% of one core at 10 publications a second, but a fifth of B1's 2.6 ms per transaction at 1M, spent and written again for each one-knob update whatever its namespace. It goes to the hunt list as an incremental table (reuse the unchanged pages and their digests), with C4's in-place measurement deciding its priority.

## Contracts

- D2's counts are part of the coordinator's diagnostic and the agent's log; they change no byte on disk or on the wire. The files: `include/detent_delivery/coordinator.hh` and `src/detent_delivery/coordinator.cc` (the site counts and the copied table count), `include/detent_local/agent_store.hh` and `src/detent_local/agent_store.cc` (the table count), `src/detent_agent/managed_host.cc` (the log line); for C2, a new `tests/detent_system/run_agent_build_sites.py` with its wrapper `tests/detent_system/test_agent_build_sites.sh` (the shape of `run_relay_pages.py` and `test_relay_pages.sh`), its registration in `tests/detent_system/CMakeLists.txt`, and the two mutants as `tests/detent_system/mutants/agent-relay-boot-records.patch` and `agent-build-outside-sites.patch`. `store_table.cc` is unchanged: the count sits at its caller.
- No decision here changes the publication format or the wire. Q1 (b) changes which encoding the relay picks (dense-distribution D6's rule), not the encodings; it needs no format review, but it changes wire bytes, so the owner rules on it first.

## Checks

- C1 (A1): this document and its jobs (`campaign job show ID`).
- C2 (A2, A3): a system test in `tests/detent_system` over the real authority, relay and agent processes, the probe's phases without `sample`, reads D2's counts by value from the agent's build-sites line and checks D2's invariant (built-hash bytes equal the build sites' sum, verifying sites 0) after every phase:
  - Relay arm boot: `pages_full_copy` 4, `records_full_copy` 0, `records_delta` 0, build bytes 0, `tables` one per publication.
  - Direct arm boot: `records_full_copy` 4, `pages_full_copy` 0, build bytes equal to B2's.
  - Steady updates (both arms): `records_delta` > 0, its build bytes > 0.
  - A clustered partial rewrite of one namespace while the relay is paused (fewer keys than P3's whole-namespace bulk, so the relay picks a pages delta): `pages_delta` > 0 with 0 build bytes.
  - Compaction: the managed cohort turns compaction off (`compaction_interval_ms` 0, `tests/detent_system/managed.py:208`), so the test sets it to 1,000 ms, the minimum, and keeps rewriting scattered keys of `load0` until the agent counts a compaction (bounded by the test's timeout): `compaction` > 0 with build bytes > 0, the invariant holding.
  - Restart: records and pages counts 0; `compaction` 0 or 1 (the start's check of the first namespace in name order, `coordinator.cc:189`), and the restart's build bytes equal to compaction's in either case. `CoordinatorAccess::request_compaction` (`coordinator.cc:1258`) is in-process, so a process test cannot force the check; the invariant carries the proof.

  Two `--fails-without` jobs, each at a mutant: one answers the relay arm's boot with a records full copy (B2 returns: `records_full_copy` > 0 on the relay arm); one composes outside the listed sites, a `PagedPacker` run on the pages full-copy path, so the process-wide build bytes exceed the sites' sum. Each is a patch under `tests/detent_system/mutants/`, applied in a disposable checkout (`tests/detent_system/README.md`, `forcing/`).
- C3 (A4): an exclusive A/B against main on the same workload records the agent's CPU, peak RSS and convergence latency, with an A/A. The harness takes the convergence time before it stops the sampler (`probe.py` measures it after `steady.stop()` today, so its 15.4 to 15.8 s readings are the sampler's tail). D2 adds counters only, so the gap should sit inside the A/A.
- C4: the probes rerun on S1000 and on last-mile-reads' 10-per-second stream once its A1 lands, with a bulk that rewrites part of a namespace, so a pages delta (B3's `receive_delta`) is measured. It also measures B8 in place at S1000. The rows stay unless a builder outside B1 to B8 shows in the samples.

## Questions ruled

- **Q1. Pages for every warm update?** (a) Keep dense-distribution D6: records for scattered updates, and B1 builds the changed paths. (b) The relay sends pages for every delta its window holds: B1 leaves the relay arm, at 2 to 135 times the wire bytes per scattered update and the same hashing. (c) (b) as an agent option. Ruled (a), PLAN.md D194.
- **Q2. The direct arm.** (a) Keep it supported, with B2 listed and D160 its reason. (b) Require a relay for the release, so B2 leaves the workload. (c) Reverse D160 for full copies only. Ruled (a), PLAN.md D195.
- **Q3. B4 at restart.** The first compaction check is due at start. Ruled keep, neither remove nor defer (design review, Q2): it runs only when a segment is under half live, so the work is due anyway; it publishes after ready; deferring moves it by one interval and saves nothing. The compaction cursor resetting on restart is a hunt row on main.

## First steps

1. D2's counters in the coordinator diagnostic, the agent store's table count and the agent's log line (no behavior change; may land early).
2. C2's system test and its two mutants.
3. C3's A/B.

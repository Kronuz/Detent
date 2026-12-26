> Status: HISTORY (2026-12-25): the October 2026 capacity qualification. Its boundary tables name components that are removed (the distributor, the shared-memory agent, the flat image). Live limits: [SCALE_TARGETS.md](SCALE_TARGETS.md) and the site's Limits reference.

# Capacity qualification

**Date:** 2026-10-25. **Status:** A candidate completes reduced-topology 5M durable SDK verification. Sustained capacity and the larger topology remain open; no new supported ceiling is declared.

Detent needs a measured operating envelope, including ingestion, replicated durability, distribution, durable local publication and application reads. Container microbenchmarks identify costs but cannot qualify that envelope. The [scale targets](SCALE_TARGETS.md) remain requirements, not completed qualification.

## Dataset sizes and reference

Run 1K, 10K, 100K, 130K, 500K, 1M and **5M** knobs. The primary target is 5M, with 1M as an intermediate checkpoint. Continue to 10M as an exploratory tier when resource admission permits. Use runtime configuration and the same executable at every size. Preserve rejected configurations and resource-limited trials in the results.

The supplied enterprise reference is approximately 130K knobs, 13 MiB wire size, 56 MiB peak decode RSS, 90 MB decoded agent memory and 1.5 seconds fetch time. It describes a reportedly inefficient implementation. It supplies a corpus-density reference, not an efficiency budget or a performance target. Hardware, corpus composition, compression, network, retained generations and the meaning of MB versus MiB are unknown. Do not compare an in-process parse measurement with its fetch time.


Use both a reference-density mixed bool/int corpus and the existing short/maximum-length-name corpus with nested overrides. Record the seed, distributions, namespace scope and actual encoded size. Do not silently change definitions to make a larger tier pass. No real enterprise corpus has been supplied.

## Limits discovered before qualification

This table records the starting boundaries. [Startup runtime configuration](CAPACITY_RUNTIME.md) now forwards explicit authority, managed image and journal settings without recompiling; default values and replicated profile equality remain unchanged. The table is not the current candidate's supported ceiling.

| Boundary | Current behavior | Required work |
| --- | --- | --- |
| Classic JSON parsing | Defaults to 100K knobs and 16 MiB; C++ parse calls accept explicit bounds | Carry count and byte settings through deployed configuration |
| Classic distributor | Has a count option; parser calls still use the default byte bound | Make count, body and decoded-byte bounds coherent |
| Legacy agent image | Compiled 4 MiB payload and 32-bit offsets | Keep refusals explicit; use the managed paged path for large-system qualification |
| Authority state | Defaults to 500K keys; constructor ceiling is 1M keys and 1 GiB image | Design coherent runtime capacity beyond 1M before claiming 5M support |
| Authority profile | Limits participate in peer identity, batch encoding and checkpoint validation; `keys`, `state_bytes` and `image_bytes` rise at a coordinated restart (D141) | Qualify a raise on a grown group at the target tier |
| Managed delivery and local images | Default 500K record bounds in downstream components | Carry coherent capacity through decoder, builder, recovery and reader |
| Fleet harness | Scenario validation stops at 500K records | Extend admission and scenario bounds together |

A larger configuration must still bound input and allocation. Removing guards does not create capacity. A recovered authority accepts only a raise of `keys`, `state_bytes` or `image_bytes`, made on every voter at one restart, and refuses any other change naming the field ([capacity raise](mechanisms/authority-capacity-raise.md)). Do not use an export into a fresh group as evidence of growth.

## Measurement matrix

1. **Ingestion and retained state.** Measure construction, decode, steady retained RSS and requested heap, allocation count, encoded bytes and checkpoint disk bytes. Separate driver memory from service memory and include simultaneously retained generations.
2. **Durable updates.** Seed the dataset, then measure one-key, bounded-batch and concurrent producer updates with durable acknowledgments. Report offered and accepted rates, retries, queue pressure, CPU, disk bytes and p50/p95/p99/max latency. Exercise uniform keys and a hot namespace.
3. **Distribution and agents.** Measure cold bootstrap, warm reconnect, a small incremental update, durable local publication and complete oracle verification. Record authority, relay and agent RSS separately, plus aggregate peak, network bytes and fetch-to-ready time.
4. **Reads and reclamation.** Measure steady mapped SDK reads and startup/open cost, broad and hot working sets, group rollouts and misses. Measure partial cleanup turns and final-generation reclamation separately.
5. **Recovery and pressure.** Measure restart/checkpoint recovery, slow subscribers and retained generations. Record which admission limit refuses first and whether service remains responsive. A clean refusal is not a successful larger-tier run.

Use exclusive host reservations for published measurements and existing interference checks. Advance one tier at a time; preflight memory, free disk and descriptors before starting. This host has 32 GiB physical RAM and shares resources with other work. Abort or refuse a trial before exhausting headroom, and retain the reason. A host-limited tier does not establish a product limit.

Publish bytes per knob and amplification relative to encoded size alongside absolute totals. Express update CPU as core-seconds per accepted operation; project fleet core demand only from measured rates. Do not infer dollars or power without a deployment price or power model. Do not call the largest completed tier the realistic limit until sustained writes, agent convergence and recovery meet explicit operating budgets.

### Per-hop network accounting

Complete capacity qualification includes a traffic budget for publisher ingestion, inter-voter replication, authority-to-relay distribution and relay-to-agent delivery. Normal SDK mapped reads contribute no network traffic per lookup. Logical payload size, framed encoded payload and observed transport traffic are separate quantities; mapped image size is not a network-byte measurement.

The native fleet probe already reports `logical_bytes` and `wire_bytes`. The former covers concatenated decoded payload; the latter covers fragment headers and encoded payload, excluding HTTP and TLS. Reuse these counters and the existing connection/retry instrumentation. The [short persistent-transport evidence](../benchmarks/fleet-persistent-transport-qualification.json) includes both quantities but does not establish sustained capacity or a complete per-hop traffic budget. The [codec comparison](DISTRIBUTION_CODEC.md) measures a synthetic corpus and excludes transport; its JSON compressed output is smaller than its binary candidates despite higher encode/decode CPU.

| Boundary | Required attribution |
| --- | --- |
| Publisher to authority | Accepted mutation bytes, batch size, request/response overhead, retries and refused traffic |
| Authority peers | Command/framing bytes, replication to each follower, heartbeat and catch-up/checkpoint traffic |
| Authority to relay | Snapshot, delta and progress bytes; compression, reconnects and repeated transfers |
| Relay to agents | The same categories, multiplied by actual recipients; cached encoding reuse and connection reuse reported separately |

1. Use the same source-identified corpus for cold bootstrap, one-key and bounded-batch updates, warm reconnect, slow subscribers and failure recovery. Include production-like key lengths, override density and less-compressible values. Do not infer a compression ratio from cardinality alone.
2. Separate logical bytes, encoded frame bytes, HTTP/control bytes and transport observations. Record whether transport counts include TLS handshakes, record framing, TCP/IP headers or retransmissions. Count each directed hop once; sender and receiver observations are reconciliation checks, not additive traffic.
3. Retain idle/control traffic and unsuccessful attempts. Normalize ingestion and replication by accepted durable mutations, and distribution by delivered updates or bootstrapped recipients. Keep session resets that force another full snapshot visible.
4. Compare raw/zstd and snapshot/delta behavior with compression CPU, decode CPU, peak memory and fetch-to-ready latency. A smaller byte count alone does not establish the preferred representation. Require byte/semantic identity and a controlled before/after for any optimization.

The 5M logical snapshot count is not compressed traffic. The complete per-hop budget, including retry amplification at the supported operating point, remains open before capacity can be declared qualified.

## Validated architectural blueprint

The review covers scalability, edge cases, dependency/state ownership and security. Implement startup runtime capacity first: one explicit envelope forwards into existing limit types, preserves defaults and validates checked size arithmetic and overlapping resource funding before service admission. The 1.1M default page limit and hard uses of default segment/byte bounds must be included; exposing only the authority key setting is insufficient.

Qualify a fresh group configured for the complete 5M envelope, growing its contents through the matrix without recompiling or recreating it. This closes startup capacity only. Keep the application semantic profile in peer admission, batch framing and checkpoint validation unchanged during this stage.

Profile growth happens at a coordinated restart, not online (D141, [online capacity](ONLINE_CAPACITY_ARCHITECTURE.md)). Every recorded entry replays under the limits it carries, the restarted voters propose under the raised ones, and only increases of `keys`, `state_bytes` and `image_bytes` are admitted ([capacity raise](mechanisms/authority-capacity-raise.md)). No export migration substitutes for this mechanism.

Container selection remains independent: the managed authority uses its persistent map and SDK reads use immutable pages. Hashing the classic Snapshot table cannot be credited with managed-path improvements. If the complete hash workload wins, qualify one canonical keyed-hash library component and its actual CPU costs before production selection; do not add a local duplicate primitive or require OpenSSL in the core client.

## Isolated model ladder, October 22

The [accepted model report](../benchmarks/model-capacity-20261022.json) records five alternating pairs at each completed point, with the same runtime-sized executable. The corpus is entirely boolean definitions with three overrides and short names. "Ordered" means ascending numeric IDs, not lexicographically sorted variable-width names. Values below are retained requested C++ heap, rounded to decimal MB; btree's range reflects insertion order.

| Knobs | Ownership-qualified btree | Standard maps | Hash snapshot index, standard nested maps |
| --- | --- | --- | --- |
| 130K | 27.3–29.2 MB | 38.5 MB | 38.0 MB |
| 1M | 210.2–224.2 MB | 296.0 MB | 293.2 MB |
| 5M | 1,051.3–1,121.4 MB | 1,480.0 MB | 1,452.7 MB |
| 10M | 2,102.7–2,242.2 MB | 2,960.0 MB | 2,905.4 MB |

At 10M, matched random-ID construction/validation/destruction CPU is 37.061 seconds for standard maps and 18.683 seconds for the hash index; ascending-ID CPU is 14.582 versus 21.449 seconds. Neither structure wins every insertion schedule.

The exploratory process peaks include both schedules in one process and allocation-tracking headers. At 10M, median peak RSS is 2.967 GB for btree, 5.676 GB for standard maps and 6.522 GB for the hash prototype. The hash's lower requested-byte count therefore does not establish lower process memory. These are instrumented model lifecycles, not production allocator or decoded-agent RSS. All accepted exploratory samples report zero swaps and zero major page faults; tracked live allocation balance returns to zero.

Background-process interference rejects several smaller-tier batches. Those points remain explicit gaps requiring retries, not interpolated measurements. No container trial closes the full-system capacity gate.


## Full-system trials, October 23

The [system capacity report](../benchmarks/system-capacity-20261023.json) records completed 1K, 10K, 100K and 130K trials with three voters, two relays, two durable agents, four producer namespaces and sixteen native transport probes. Each trial verifies the complete mixed corpus with independent SDK processes, one-key and 128-key durable updates, a short fleet workload and clean shutdown. All use an explicit 5M startup profile; they do not establish online profile increases or continued growth of one persisted group.

| Knobs | Seed seconds | Bootstrap through SDK verification, seconds | Sampled service peak, MiB |
| --- | --- | --- | --- |
| 1K | 1.70 | 2.05 | 89.6 |
| 10K | 11.00 | 2.97 | 185.5 |
| 100K | 104.34 | 20.77 | 639.4 |
| 130K | 138.71 | 30.55 | 782.8 |

These are single functional trials, not repeated performance qualification. The service peak sums voters, relays and agents at each sample; native probes, SDK oracles and Python driver memory are separate in the report. Sampling reports lower bounds. RSS sums can count shared pages more than once and do not measure unique physical machine memory. At 100K, one bootstrap SDK process reports 30.7 MiB kernel peak RSS before teardown; this is neither agent residency nor aggregate service memory. Bootstrap includes both complete SDK verifications after selection, so it is not directly comparable to the enterprise reference's fetch time. Bootstrap growth warrants profiling before any efficiency claim.

## 5M exploratory trial, October 24

The [source-identified report](../benchmarks/system-capacity-5m-20261024.json) records successful replicated seeding of 5M mixed knobs and authority verification. Replicated seeding takes 5,484.26 seconds; agent convergence then times out with repeated distribution-session resets. Daemon logs show shutdown at 13:21:30, before the first lid-close sleep at 13:30:53. Suspension does not explain this failure. Bootstrap diagnosis remains open. Sampled service RSS peaks at 5,144,834,048 bytes, separately from a sampled driver peak of 116,195,328 bytes. These are lower-bound observations, not decoded-agent residency or a supported capacity. Independent durable SDK verification and a complete successful bootstrap remain open. The preserved authority directories support recovery trials without repeating seeding.


## 5M recovery diagnosis, October 24

Application-image decoding creates persistent-map replacement nodes faster than its fixed byte allowance retires them. A candidate pauses row admission while the existing bounded collector drains that work, including the final tail. It changes neither application-image bytes nor dependency pins.

The [5M report](../benchmarks/system-capacity-5m-20261024.json) records a sequential one-voter comparison over cloned persisted state. The original binary exceeds its 15,587,262,464-byte RSS guard before readiness. The candidate reaches local readiness in 37.74 seconds, with 1,733,603,328 bytes sampled peak RSS and 5M knobs at revision 39064. The candidate guard is 17,179,869,184 bytes because host availability determines the ceiling. The baseline is censored, so this comparison provides no exact speedup ratio. Local readiness alone does not verify quorum, every key, or agent publication.

The three-voter candidate restores revision 39064, but both relays remain without an initial selected snapshot and return `busy` to agents. Successful quorum opens coexist with repeated upstream rotations. Relay upstream failure diagnosis remains separate from the decoder reclamation candidate; neither result qualifies sustained 5M operation.


A short control with terminal export counters identifies 15 deadline expirations on the leader, with zero representation-limit, disconnect or unexpected-error terminations. Its unchanged five-second authority deadline expires during snapshot preparation. A preceding control stops on a retryable leader read before bootstrap; the subsequent control uses the existing bounded read-retry helper. Separate delivery timing and the cumulative string bound require qualification before the complete bootstrap can pass.


With a 60-second delivery allowance, the original string bound produces one representation-limit rejection and no observed export expiry in the short control. With the string allowance raised to the existing 512 MiB wire ceiling, a longer control reaches 4,705,298 counted records before its first expiry but still fails agent convergence. Counting speed varies by namespace record mix; neither an early boolean-heavy interval nor a censored export establishes complete-snapshot throughput. A subsequent functional control uses a ten-minute response cap and a fifteen-minute selection deadline without changing production defaults.


## Reduced-topology 5M verification, October 25

The recovery/delivery candidate distributes all 5M mixed knobs through three voters, one relay and one agent, and selects revision 39064 durably. Its logical snapshot is 261,337,255 bytes, including 161,388,910 cumulative string bytes. Mapped segment length is 1,510,248,448 bytes. These quantities describe different representations; they are not interchangeable with compressed network traffic or resident memory.

The composed trial exceeds the harness's separate 60-second SDK deadline. The same native verifier then checks the saved generation successfully after daemon shutdown, completing all 5M records in 83.61 seconds with exit zero. This verifies the durable data independently without repeating seeding or distribution. It does not establish application lookup latency or a repeated bootstrap time.

The [source-identified report](../benchmarks/system-capacity-5m-20261024.json) separates service, driver and verifier RSS and records both resource ceilings. The two-relay/two-agent control stops at its host guard; the reduced control has a different, larger available-memory allowance. Neither trial establishes a general physical-memory limit. The performance investigation includes small export slices and per-file durability flushes; accepted durability remains intact. Candidate matrix qualification remains open.

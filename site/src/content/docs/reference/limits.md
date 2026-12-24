---
title: "Limits"
---

Every input Detent accepts is bounded before it's buffered or allocated. These
are the defaults.

---

## Knob Model

| Limit | Value |
| --- | --- |
| Knob name length | 1–200 bytes |
| Group name length | 1–128 bytes |
| `rollout_pct` | 0–100 |
| Int knob range | signed 64-bit |

## Reader

| Limit | Value |
| --- | --- |
| Live views per handle | 4 |
| Retry of a store that doesn't exist yet | at most once per 200 ms |

## Agent

| Limit | Value |
| --- | --- |
| Wait for the first generation in `detent get` | 3 minutes (the managed startup timeout) |

The managed agent's immutable generations are sized dynamically; see the limits
below.

## Managed Agent

| Limit | Default |
| --- | --- |
| Managed heap | 256 MiB |
| Mapped virtual space | 512 MiB |
| Named disk space | 1 GiB |
| Disk entries | 4,096 |
| Generations | 1,024 |

## Local Image Format

| Limit | Value |
| --- | --- |
| Image size | 256 MiB |
| Records | 500,000 |
| Namespaces | 4,096 |
| String bytes | 128 MiB |
| Overrides per definition | 256 |

## Durable Authority

See the [Authority API limits](/Detent/reference/http-api/authority/#limits).
Consensus limits default to 65,536 retained log entries and 64 MiB of retained
log bytes, configurable downward through `consensus_limits`. The retained-state
envelope that recovery and checkpoints use keeps its own limits, set by
`retained_state`, and does not shrink with `consensus_limits`.

---

## Measured

The bounds above are ceilings. These are what one development host measured
(Intel Core i9-9980HK, macOS 15, loopback): functional measurements of one
machine, not a fleet qualification. Each row names the commit and job it came
from, and the record in the repository that holds the method and every run.

| Measurement | Value | Source |
| --- | --- | --- |
| Warm lookup, reader core, 100K knobs, clock read (about 65 ns) included | p50 460.5 ns, p99 574.5 ns, hot keys | job `261119-045435-27840a`, `Detent:e77b31d`; `docs/perf/reader-lookup.md` |
| First read in a fresh process, in-process cases | 29 of 31 meet 1 ms at p50 and p99; the two that miss are the first read after page-cache eviction without the agent's residency (1.87 ms and 2.14 ms p50) | `Detent:2712cdd6`, jobs `261208-080528-fe0fc1`, `261208-080531-0a601b`, `261208-080535-50b50f`; `docs/perf/last-mile-reads.md` |
| A cold agent joining a warm mirror relay | 0.58 s at 100K records, 2.79 s at 1M, 13.90 s at 5M (medians; 5M is one round) | jobs `261124-202039-aa80ba`, `261124-202040-e47e90`, `261124-202045-76410f`, `Detent:e5fdf9c`; `docs/perf/warm-relay-agent-boot.md` |
| Relay plus agent from empty | 1.83 s, 5.08 s and 26.98 s at the same sizes | jobs `261124-202039-9c9088`, `261124-202041-d8961e`, `261124-202046-64d8d4`; the same record |
| 500,000-key image, managed agent | mapped peak 117,895,168 bytes, disk peak 117,854,238 bytes | `benchmarks/paged-delivery-measurements.json` |
| Voter read lease | a cut-off voter refuses sessions within about 976 ms; a follower's answer holds every write acknowledged more than about 988 ms earlier | computed from the lease model, not a timing job: `docs/design/voter-read-freshness.md` (partition row), `docs/design/voter-read-freshness-model/lease_model.py` |

Release 1 makes no promise about throughput, propagation latency or a
10,000-agent fleet: see the
[production contract](https://github.com/Kronuz/Detent/blob/main/docs/PRODUCTION_CONTRACT.md#capacity-profile).

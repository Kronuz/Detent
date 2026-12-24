# Last-mile reads: the release workload and the read paths

Release item R2 (D193): a last-mile read, warm and cold, completes in under 1 ms at p50 and at p99,
or very close, on the release workload. This note defines that workload and every read path once.
Release item R1 (agent-no-tree-builds) uses the same workload. The measured numbers are in
[`docs/perf/last-mile-reads.md`](../perf/last-mile-reads.md).

## What a last-mile read is

A last-mile read is an application on the client's host asking for one knob and getting its value:
from the call into Detent to the returned `int64`. The value comes from the agent's store on the
same host (`selected`, `change`, the generation's records and packs), mapped and verified by the
reader core (`docs/mechanisms/reader-core.md`). Nothing crosses the network.

The release ships these entry points:

| Path | Entry point | What it adds to the reader core |
|---|---|---|
| C | `detent_open`, `detent_get` (`include/detent/reader.h`, `libdetent_reader`) | nothing: it is the core |
| C++ | `detent::Reader` (`include/detent/reader.hh`) | an inline wrapper over the C calls; measured as C |
| Python | `detent.Reader(store, publisher_uid).get(name, fallback, hash=, switch_value=)` (`bindings/python`) | a C extension: argument parsing, a call into the core, an `int` result |
| Rust | `detent::Reader::open(...)`, `get(...)` (`bindings/rust`) | an FFI call: `&str` to `detent_str`; no work of its own |
| Shell | `detent get NS:KEY --generation-dir DIR --publisher-user UID` (`src/detent_agent/main.cc`, built as `detent`) | a whole process: exec, dynamic loading, configuration, `detent_open`, one `detent_get`, print, exit |

The agent serves no local socket in the release: `detent-agent` listens on nothing a reader can ask,
and every read path above reads the mapped store. A socket read path is not part of R2.

## The host and the build

- Host: the campaign's reference host, Intel Core i9-9980HK (8 cores, 16 threads, 2.4 GHz, no
  SHA-NI: SHA-256 runs the sha256 library's portable kernel), 32 GiB, APFS on the internal SSD,
  macOS 15 (Darwin 24.6).
- Build: Release, Homebrew LLVM 23.1.2, the SDK its config file names, `DETENT_READ_COUNTERS=OFF`,
  the first-read gate's settings (`docs/perf/first-read-gate.md`). Python 3.15.2
  (`/usr/local/bin/python3`) for the binding; the system `cargo`/`rustc` for the Rust crate,
  `--release`.
- Linux and FreeBSD are measured once on the version that lands (measurement.md: other platforms
  once per milestone).

## The release workload

### The store

Two store shapes, each 100,000 knobs, written by `detent::testing::GenerationWriter` (the agent's own
paged publication: the same plan builder, `DiskStore`, packs, records and `selected` table as
`detent-agent`, `docs/mechanisms/generation-writer.md`) with an entry per namespace, as the agent
writes:

| Shape | Namespaces | Knobs per namespace | Why |
|---|---|---|---|
| S4 | 4 (`load0` to `load3`) | 25,000 | The pinned 100K corpus's shape (`.scratch/dense/corpus-100k.bin`: four namespaces of 25,000, 8-character names) and the capacity trials' four producer namespaces; 100K sits at the supplied enterprise reference's density (about 130K knobs, `docs/CAPACITY_QUALIFICATION.md`) |
| S1000 | 1,000 (`n000` to `n999`) | 100 | Many small namespaces, one per application: the table and attach costs grow with the namespace count (first-read-1ms's 1,000-namespace cell) |

Every knob is an `int64` (one-knob-type: the release has no other value type), so every value is 8
bytes. Names are `NS:kNNNNNNN`, 8-character key names, as the corpus's. One knob in ten has a 50%
rollout (`rollout_pct` 50, `rollout_value` its default plus one), read with a hash; the rest are
plain. Defaults are `3i + 1` for knob `i`, so each read checks its value.

5M knobs (the qualified scale tier) is after the release (D193); it is not part of R2's workload.

### The publisher

While a cell runs "publishing", a publisher on the same host publishes a one-knob transaction every
100 ms (SCALE_TARGETS' "warm read during publication"), round-robin over the namespaces, through
`GenerationWriter::publish_delta` (the agent's delta builder), and collects every 16 publications.
"Stopped" means no publication during the cell.

### The agent's side (R1)

The agent's workload that produces these stores: a cold bootstrap of the whole store (S4: four
namespaces of 25,000; S1000: 1,000 of 100) from its source, then the publisher's stream (one-knob
transactions, 10 a second, round-robin), then a restart onto the durable store. R1 inventories the
trees the agent builds on that workload; R2 times the reads.

## Warm and cold

Each read is timed from the call into the entry point to the returned value, `steady_clock` (Python:
`time.perf_counter_ns`) around the one call, the clock's own cost included. Every cell's reads check
the value they get.

| State | What it is | What is timed |
|---|---|---|
| W, warm | A long-lived handle; the key's namespace attached and its pages verified; the store resident in the page cache | Each lookup of a loop: `hot` (one key), `scattered` (keys drawn uniformly from the store, every key read once before timing), `hashed` (rollout knobs with a hash) |
| C1, cold start | The first read after process start: a fresh process, the store resident in the page cache | `detent_open` (or `Reader(...)`) and the first `get`; process launch and dynamic loading are outside the span, as in the first-read gate, and reported apart. For `detent get` the whole process is the read: spawn to exit |
| C2, cold after replace | A long-lived handle; the key's namespace has just been republished (a new generation) | The first `get` in that namespace after the publish: the refresh, the new generation's attach and its first-touch pages; a changed knob and an unchanged one |
| C3, cold after eviction | The first read after process start with the store's files out of the page cache | As C1, on a fresh APFS clone of the store (`cp -c`) that nothing has read: the clone's file data is not cached under its vnodes, so each first access reads the device. `purge` needs root; the clone evicts without it. Major faults and blocks read are recorded to show the data was not resident |
| C4, first touch | A long-lived handle with the namespace attached; the key's trie pages never verified in this process | The first `get` of each key in a scattered pass: the pages it reaches for the first time are hashed and checked |

Not every path runs every state: the bindings add a fixed per-call cost to the core's (their W and C1
measure it); C2, C3 and C4 are the core's costs on every path that calls it.

| Path | W | C1 | C2 | C3 | C4 |
|---|---|---|---|---|---|
| C (and C++) | S4, S1000; stopped, publishing | S4, S1000; stopped, publishing | S4, S1000 | S4, S1000 | S4 |
| Python | S4 | S4 | - | - | - |
| Rust | S4 | S4 | - | - | - |
| `detent get` | resident (spawn to exit) | = W: every invocation is a cold start | - | S4 | - |

## Statistics and the target

A cell's run is a few hundred reads (C1 and C3: one fresh process each; W: 100,000 lookups). Runs are
interleaved in pairs of two arms of the same build (A and A'), six pairs per cell, as exclusive jobs
of at most 10 minutes. Each cell reports, pooled per arm, p50, p99, p99.9 and the maximum, the run
medians, and the A/A difference; a difference between builds counts only past the A/A spread.

R2 is met for a path and state when its pooled p50 and p99 are below 1 ms. A cell over 1 ms gets a
profile of where its time goes (phases with wall, CPU and faults; marks inside the core where the
phases do not say enough).

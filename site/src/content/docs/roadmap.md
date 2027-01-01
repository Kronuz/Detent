---
title: "Roadmap"
---

Detent 1.0.0 is released. This page states what ships today, what the next two
releases contain, and what no release is scheduled to contain. It promises no
dates: a release is tagged when the work in it has passed its checks and the
owner says so. Items marked as unimplemented elsewhere in these docs are
collected under [Not Scheduled](#not-scheduled).

---

## Today

1. **One authority, many hosts.** A regional authority of a fixed set of three
   voters (five are accepted) commits transactions through durable Raft
   consensus. Durable relays mirror its namespaces. A host-local agent
   publishes immutable generations on disk. Membership is fixed.
2. **Local reads.** Applications read their agent's last-known-good generation
   without waiting on the network, through `detent::Reader` in C++ and the
   Python and Rust bindings over the `libdetent_reader` C ABI. Both bindings
   build from source. `detent get NAME` reads from the shell.
3. **Publishing.** `detent set NAMESPACE:KEY DEFINITION` publishes one knob
   definition through the authority. The [HTTP API](/Detent/reference/http-api/)
   takes transactions of many updates.
4. **Knobs.** A knob holds one signed 64-bit integer, with a rollout
   percentage and group overrides. On `main`, after 1.0.0, a caller can also
   read that integer as a short string of up to 12 characters through
   `get_as`, in C++, Python and Rust. It reaches users with v1.1.
5. **Packages.** Each release attaches an RPM for x86_64 and aarch64 and
   Homebrew bottles for macOS; see [Installation](/Detent/installation/).
   Detent builds on macOS, Linux and FreeBSD.
6. **Measured limits.** The measurements come from one development host and are
   not a fleet qualification; [Limits](/Detent/reference/limits/#measured) and
   [Benchmarks](/Detent/benchmarks/) list them with their sources. `detent set`
   takes about 170 to 175 ms at every store size from 100,000 to 5,000,000
   knobs.

Sustained fleet capacity, restoration into a fresh three-voter group and
deployment qualification are not established today. Short transport checks at
10,000 sessions do not establish 10,000 durable agents. The
[production contract](https://github.com/Kronuz/Detent/blob/main/docs/PRODUCTION_CONTRACT.md)
states what release 1 promises and what it leaves to the operator.

---

## v1.1

v1.1 is the operator surface, the client read path and the removal of the old
formats. It is tagged when the full CI matrix and the sanitizers are green on
`main` and the sub-millisecond first read holds 200 of 200 on an exclusive run.

1. **Operator input doors.** Each program reads its arguments and environment
   through one declared table, and the build refuses a read outside it.
2. **Short strings** ([issue #104](https://github.com/Kronuz/Detent/issues/104)).
   The integer stays the only stored type. The codec is bijective base 40 over
   `abcdefghijklmnopqrstuvwxyz0123456789_-.:`, at most 12 characters.
   1. Reading a knob as text through `get_as` is on `main`
      ([design](https://github.com/Kronuz/Detent/blob/main/docs/design/short-string.md)).
   2. The CLI and the publisher accept a string as a value. Its JSON syntax is
      the owner's to set.
3. **`detent set` latency.** About 150 ms of each set is a wait that does not
   grow with the store and that neither the process spawn (5 ms) nor the flush
   (20 ms) accounts for. v1.1 names the wait and removes it or makes it scale
   with work.
4. **Client performance.** The resident-data first read holds below 1 ms
   repeatably, incremental refresh and retained readers are qualified, and the
   daemon's preparation is measured apart from a client's attachment. Today the
   first read is below 1 ms at p99 in 79 of 80 runs of 200 on the 10,000-knob
   cells and in 19 of 20 at 5,000,000 knobs
   ([results](https://github.com/Kronuz/Detent/blob/main/docs/results/first-read-repeat.md)).
   `detent get` reads through the reader core and the bindings sit on the C ABI;
   the identity table that proves it remains.
5. **Removals.** Detent keeps one of each.
   1. One local image format, Dense v3. A store in any other format takes the
      single refuse-and-refetch path; the last names of the old formats leave
      the source, tests and docs.
   2. One cursor type. The version 1 snapshot and delta wire codec goes.
   3. One consensus driver interface. The old pump API (`run_one`,
      `take_io_operation`, `take_actions` and the rest) leaves the public
      surface.

---

## v1.2

v1.2 is capacity and restoration. It is tagged when the operating envelope is
published and a fresh three-voter restore passes.

1. **Sustained capacity.** An operating envelope measured on the actual
   topology and host: the ingestion calibration of the 500,000-knob producer,
   the 500, 2,000 and 10,000-session ladder in raw and zstd, per-hop traffic
   and retry amplification, a mixed-pressure soak, and sustained 5,000,000-knob
   qualification. Refusals are kept as results.
2. **Restoration.** A fixed three-voter authority is restored into a fresh
   group under a new epoch, and every receipt and resource is accounted for.
   Restore today creates a new epoch and imports offline into one voter; the
   three-voter procedure is the open part.
3. **`detent-image`.** Read-only adoption of a store image with a lease at
   adoption and an ordinal-1 fallback, then the group count with a producer
   session per group.

Integration of the shared libraries (resources, the HTTP client, bounded
MessagePack and the persistent map) has no version. It ships in the release it
is ready for.

---

## Not Scheduled

No release contains these items, and no date is promised.

### Knob Model

1. Float and structured (JSON) knob types. Strings longer than 12 characters and
   128-bit values wait for users who need longer labels.
2. Knob metadata: owner, description, creation date and expiry, with stale-flag
   reporting.
3. Rule-based targeting beyond exact group names, such as attribute matching
   or segments.

### Reader and Bindings

1. Python type stubs.
2. A Python wheel on PyPI and a crate on crates.io.
3. Go and Java bindings over the `libdetent_reader` C ABI.
4. A change-notification API for applications that react to updates.

### Operations and Observability

1. A metrics endpoint (Prometheus or OpenMetrics) on the daemons, and an
   exporter for client counters.
2. A versioned, documented schema for the authority's health document.
3. Audit history: who changed which knob when, with listing and revert of past
   versions.
4. A web UI for browsing and editing knobs.
5. Dry-run validation of a transaction without publishing it.

### Build and Release

1. Debian packages, FreeBSD ports and container images.
2. The pinned library set published with each release's notes. Today it is
   `cmake/dependencies.json` at the tag and the
   [changelog](https://github.com/Kronuz/Detent/blob/main/CHANGELOG.md).

### Qualification

1. Real network conditions, not only loopback.
2. Multi-hour and multi-day soak tests.
3. Fan-out at 1,000, 10,000 and 50,000 agents on enough hosts.
4. Power-loss and filesystem-level durability on target hardware.
5. Independent failure domains: the local VMs qualified so far are two.

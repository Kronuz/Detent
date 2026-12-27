---
title: "Benchmarks"
---

This page shows what a user's own operations cost: `detent set`, the update
API, and a read through each API a user calls. Every number comes from the
harness in `benchmarks/user_paths/` and the raw artifact
[`benchmarks/user-paths-2026-12-26.json`](https://github.com/Kronuz/Detent/blob/main/benchmarks/user-paths-2026-12-26.json),
which also holds the host, the commit and the job ids. Treat the numbers as
reproducible baselines for one machine, not service-level promises.

---

## What Is Measured

| | |
| --- | --- |
| Host | Intel Core i9-9980HK (16 logical CPUs), 32 GiB, x86_64, macOS 15.8.1 |
| Build | Release, Apple Clang via `/usr/bin/c++`, Python 3.15.2, rustc 1.99.0 |
| Commit | `1514a971` at 100,000 and 500,000 knobs; `58651c29` at 5,000,000 (the harness runs the authority in the foreground) |
| Runs | One `quiet exclusive` job per case and size: nothing else runs on the machine |
| Repetitions | 5 per case; each cell is the median of the repetitions' medians, with the range of the repetitions below it |
| Corpus | 100,000, 500,000 and 5,000,000 knobs, 100 namespaces, each knob a plain integer |
| Store | An authority founded as the Quick-start does, loaded through its HTTP API, with the agent's generation published; 5,000,000 knobs use the capacity profile `tests/detent_system/presets/capacity-5000000.json` |

Every read is checked against the value written. The authority and the agent
run in a sandboxed home, with local TLS on loopback and a local APFS disk.

**Cold** means the first read in a fresh process: the process opens the store,
maps it and looks up one knob, and the time starts when the program is already
running. It excludes process launch, dynamic loading and (for Python) the
import, which is shown separately. The file cache has two states:

1. **Cached:** every file of the store was read before the run, so the pages
   are in the file cache. The child's major faults are 0.
2. **Uncached:** each read runs on an APFS clone (`cp -cR`) of the store made
   just before, whose file data this host has not read through the cache. The
   child's major faults (7 to 8 per read) show the pages came from disk. The
   harness does not purge the whole file cache: that needs `sudo purge` and
   would change every other process on the machine.

**Warm** means steady-state lookups on one open handle after an untimed
warm-up. Each lookup is timed on its own with the language's monotonic clock,
whose own cost (tens of nanoseconds) is included. The hot case repeats one knob;
the scattered case draws 10,000 knobs across the store.

---

## Set at Scale

`detent set` is measured from the command's start to its exit after the change
is committed durably at the authority, as a user's shell sees it: spawn to
exit. It runs 40 times per repetition, on a store that already holds the
knobs.

| Knobs | `detent set` p50 | Sequential sets/s | Process spawn floor | Full flush (4 KiB write + `F_FULLFSYNC`) |
| ---: | ---: | ---: | ---: | ---: |
| 100,000 | 175.2 ms (167.8 to 176.6) | 5.45 (5.41 to 5.87) | 5.0 ms | 20.2 ms |
| 500,000 | 172.3 ms (169.7 to 175.8) | 5.48 (5.45 to 5.74) | 4.8 ms | 20.8 ms |
| 5,000,000 | 177.4 ms (175.3 to 179.6) | 5.31 (5.18 to 5.57) | 4.8 ms | 20.8 ms |

The spawn floor is the median time to start and reap `/usr/bin/true`; the full
flush is the cost of one durable write on this disk, which the authority's
storage pays for each commit.

The HTTP API takes transactions of 128 knob updates. With one producer the
transactions are sequential; with 64 producers the authority groups them into
shared commits.

| Knobs | Producers | Transactions/s | Knobs/s |
| ---: | ---: | ---: | ---: |
| 100,000 | 1 | 15.8 (15.2 to 16.2) | 2,026 (1,944 to 2,076) |
| 100,000 | 64 | 96.9 (93.0 to 104.2) | 12,408 (11,903 to 13,338) |
| 500,000 | 1 | 15.6 (14.4 to 16.1) | 1,994 (1,847 to 2,057) |
| 500,000 | 64 | 86.1 (76.9 to 100.9) | 11,024 (9,849 to 12,914) |
| 5,000,000 | 1 | 15.3 (14.7 to 15.8) | 1,954 (1,879 to 2,017) |
| 5,000,000 | 64 | 93.2 (64.8 to 126.4) | 11,932 (8,291 to 16,181) |

`detent set` takes 177 ms at 5,000,000 knobs against 175 ms at 100,000: the
time does not grow with the store size.
With 64 producers the five repetitions at 5,000,000 knobs span 64.8 to 126.4
transactions/s, a wider range than at the smaller sizes. The authority takes
60 s to become ready on the 5,000,000-knob store, before any of these runs
start.

---

## Reads

A read is one lookup of an integer knob. Times are per read, in the unit shown;
parentheses give the range of the five repetitions' medians. The first-read
columns are cold in the sense defined above (a fresh process, with the store's
pages cached or not); `detent get` is timed from spawn to exit, because it is a
process, so its column includes the spawn floor (3.4 ms at 100,000 knobs, 4.0 ms
at 500,000 and 4.6 ms at 5,000,000).

### First read in a fresh process, 100,000 knobs

| API | Cached p50 | Uncached p50 | Major faults (uncached) |
| --- | ---: | ---: | ---: |
| C (`libdetent_reader`) | 492 µs (386 to 588) | 2.21 ms (2.04 to 2.27) | 7 |
| Rust | 463 µs (449 to 516) | 2.10 ms (2.08 to 2.29) | 7 |
| Python, open and first get | 455 µs (446 to 511) | 2.29 ms (2.12 to 2.44) | 7 |
| `detent get`, spawn to exit | 8.36 ms (7.15 to 10.53) | 9.98 ms (9.70 to 10.36) | 7 |

Python's `import detent` adds 2.03 ms (cached) and 2.09 ms (uncached) before
the reader opens; it is outside the Python row.

### First read in a fresh process, 500,000 knobs

| API | Cached p50 | Uncached p50 | Major faults (uncached) |
| --- | ---: | ---: | ---: |
| C (`libdetent_reader`) | 535 µs (435 to 659) | 2.39 ms (2.33 to 2.45) | 8 |
| Rust | 511 µs (484 to 568) | 2.35 ms (2.23 to 2.70) | 8 |
| Python, open and first get | 530 µs (497 to 540) | 2.47 ms (2.30 to 2.60) | 8 |
| `detent get`, spawn to exit | 9.00 ms (6.56 to 10.60) | 10.94 ms (10.08 to 11.32) | 8 |

Python's `import detent` adds 2.16 ms (cached) and 2.20 ms (uncached).

### First read in a fresh process, 5,000,000 knobs

| API | Cached p50 | Uncached p50 | Major faults (uncached) |
| --- | ---: | ---: | ---: |
| C (`libdetent_reader`) | 504 µs (473 to 555) | 2.92 ms (2.57 to 3.40) | 10 |
| Rust | 514 µs (446 to 571) | 2.88 ms (2.73 to 3.33) | 10 |
| Python, open and first get | 559 µs (474 to 577) | 3.41 ms (3.27 to 4.02) | 10 |
| `detent get`, spawn to exit | 8.36 ms (7.21 to 8.95) | 10.74 ms (10.18 to 11.21) | 10 |

Python's `import detent` adds 2.06 ms (cached) and 1.82 ms (uncached).
A first read at 5,000,000 knobs costs 0.5 to 0.6 ms cached and 2.9 to 3.4 ms
uncached, within 1 ms of the 500,000-knob rows, with 10 major faults against 8,
on a store 10 times larger.

### Warm lookups

One million timed lookups per repetition and case.

| Knobs | API | Hot p50 | Hot p99 | Scattered p50 | Scattered p99 |
| ---: | --- | ---: | ---: | ---: | ---: |
| 100,000 | C | 336 ns (318 to 398) | 420 ns (394 to 491) | 544 ns (430 to 564) | 726 ns (555 to 754) |
| 100,000 | Rust | 374 ns (331 to 398) | 423 ns (411 to 657) | 548 ns (456 to 572) | 819 ns (645 to 1,012) |
| 100,000 | Python | 537 ns (521 to 552) | 629 ns (589 to 675) | 683 ns (577 to 740) | 1,011 ns (894 to 1,135) |
| 500,000 | C | 416 ns (405 to 498) | 557 ns (437 to 1,103) | 738 ns (551 to 774) | 1,321 ns (977 to 2,037) |
| 500,000 | Rust | 405 ns (330 to 412) | 444 ns (371 to 640) | 674 ns (577 to 755) | 1,306 ns (1,004 to 1,466) |
| 500,000 | Python | 475 ns (453 to 550) | 622 ns (573 to 983) | 895 ns (738 to 956) | 1,690 ns (1,169 to 1,932) |
| 5,000,000 | C | 463 ns (383 to 497) | 509 ns (422 to 651) | 955 ns (820 to 1,013) | 1,582 ns (1,390 to 1,760) |
| 5,000,000 | Rust | 460 ns (370 to 473) | 499 ns (424 to 507) | 789 ns (694 to 1,000) | 1,460 ns (1,285 to 1,576) |
| 5,000,000 | Python | 501 ns (478 to 606) | 639 ns (543 to 671) | 1,030 ns (997 to 1,139) | 1,655 ns (1,596 to 1,745) |

`detent get` is a process and has no warm case. The reader maps the store with
the default 512 MiB mapping at 100,000 and 500,000 knobs and a 3 GiB mapping at
5,000,000.

---

## Footprint

Measured when the stores were prepared and after the set runs, on the same host.

| Knobs | Agent store | Authority directory | Authority RSS after loading | Authority RSS after the set runs |
| ---: | ---: | ---: | ---: | ---: |
| 100,000 | 2,797,829 bytes | 3,470,972 bytes | 215,544 KiB | 443,264 KiB |
| 500,000 | 13,353,929 bytes | 17,273,281 bytes | 634,968 KiB | 844,188 KiB |
| 5,000,000 | 135,030,981 bytes | 189,459,669 bytes | 9,122,952 KiB | 4,900,740 KiB |

Loading 100,000 knobs through the HTTP API takes 10.6 s, 500,000 knobs 62.5 s
and 5,000,000 knobs 357.3 s; the agent then holds the whole corpus 1.6 s, 2.5 s
and 14.4 s after it starts.

---

## Reproduce

The harness builds the release programs, prepares one store per size and
measures each case; `ROOT` is a scratch directory for the stores and `OUT`
receives each case's `result.json` and its `SUMMARY` line.

```sh
benchmarks/user_paths/build.sh build-up
BUILD=build-up python3 benchmarks/user_paths/run.py prepare KNOBS ROOT
BUILD=build-up python3 benchmarks/user_paths/run.py set KNOBS ROOT OUT/set 5
BUILD=build-up python3 benchmarks/user_paths/run.py read KNOBS ROOT OUT/read 5
```

`KNOBS` is 100000, 500000 or 5000000.

Run the `set` and `read` commands on an otherwise idle machine, one at a time.
The sources are `benchmarks/user_paths/run.py`, `read_probe.cc` (C),
`read_probe.py` (Python) and `bindings/rust/benches/user_paths.rs` (Rust).
The `artifact` command of `run.py` merges the result files into one artifact.

---

## What Hasn't Been Measured

:::hint[Open measurements]{.construction}
1. A cold start with the whole file cache purged: the harness evicts nothing
   system-wide, so the uncached state is the clone method above.
2. Real network conditions: the measurements run on loopback.
3. Multi-hour or multi-day soak runs.
4. Fleet-scale distribution: the planning target of 50,000 agents is a test
   target, not demonstrated capacity.
5. Power or dollar cost: none of these benchmarks measured either, so no
   savings are claimed.
:::

The raw artifacts live in
[`benchmarks/*.json`](https://github.com/Kronuz/Detent/tree/main/benchmarks),
each with its corpus, hardware and build details.

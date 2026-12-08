# Last-mile reads: the baseline (R2, D193)

Release item R2: a last-mile read, warm and cold, under 1 ms at p50 and p99 on the release workload.
The workload, the paths and the states (W, C1 to C4) are defined in
[`docs/design/last-mile-reads.md`](../design/last-mile-reads.md). Probes: `last-mile-reads.sh` (build,
stores, cells), `last-mile-reads.py` (the A/A driver), `last-mile-reads-probe.cc` (the C core, the
publisher, process spawns and the profile hook), `last-mile-reads-python.py` and
`last-mile-reads-rust.rs` (the bindings).

## Verdict

27 of the 34 measured cases meet the bar; 7 are over it, in three groups:

1. C3, the first read after eviction, in the core: 2.27 ms p50 (S4) and 2.82 ms (S1000).
2. C2, the first read after a republish, in the core: S1000 at 1.06 to 1.07 ms p50, 1.56 to 1.82 ms p99;
   S4's unchanged knob at 1.06 ms p99 (477 us p50).
3. `detent get`, spawn to exit: 5.19 ms p50 resident, 7.06 ms evicted.

Everything else meets it: every W cell (every path) is under 1.2 us at p99, every C1 cell under 0.8 ms
at p99, C4 under 37 us at p99.

The shell path cannot meet a 1 ms spawn-to-exit bar on this host: spawning `/usr/bin/true` alone takes
1.93 ms p50.

## The runs

Host `kronuz` (the reference host of the design note: i9-9980HK, macOS 15.6, APFS), Homebrew LLVM
23.1.2, Release, `DETENT_READ_COUNTERS=OFF`, Python 3.15.2, cargo 1.99.0. Every job runs `main` with the
probes from this quest's branch (`--ref PROBE`). Six interleaved A/A pairs per cell; pooled over both
arms; the A/A column is arm b minus arm a at p50 / p99.

| Job | Level | Code (`main`) | Probes | Cells |
|---|---|---|---|---|
| 261208-080528-fe0fc1 | exclusive | Detent:96be7b26 | Detent:e119516b | S4: W, C1 (stopped, publishing), C3, C2, C4 |
| 261208-080531-0a601b | exclusive | Detent:96be7b26 | Detent:e119516b | S1000: W, C1 (stopped, publishing) |
| 261208-080535-50b50f | exclusive | Detent:96be7b26 | Detent:e119516b | S1000: C3, C2 |
| 261208-080539-104a2d | exclusive | Detent:0e5fc329 | Detent:e119516b | Python, Rust, `detent get`, spawn references |

`src/`, `include/` and `bindings/` are identical at Detent:96be7b26, Detent:0e5fc329 and
Detent:d5347372 (the profiles' commit), so the four jobs and the profiles measure one reader.

## Every cell

Samples are nanoseconds per read (`steady_clock` around the call; Python `perf_counter_ns`). W cells
pool 100,000 timed calls per run; C1 runs are 200 fresh processes (Python 100); C3 runs are 100 fresh
clones (S4) or 6 (S1000: each clone copies 1,000 namespaces); C2 runs are 100 publishes, half read a
changed knob and half an unchanged one, each followed by a `second` read of the same key.

| Path | State | Shape | Publisher | Case | n | p50 | p99 | p99.9 | max | A/A p50 / p99 | Bar | Job |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| C, C++ | W | S4 | stopped | hot | 1,200,000 | 535 ns | 697 ns | 915 ns | 103 us | -9 ns / -110 ns | met | fe0fc1 |
| C, C++ | W | S4 | stopped | scattered | 1,200,000 | 605 ns | 960 ns | 1.2 us | 73 us | -12 ns / -23 ns | met | fe0fc1 |
| C, C++ | W | S4 | stopped | hashed | 1,200,000 | 866 ns | 1.2 us | 1.8 us | 792 us | +0 ns / -68 ns | met | fe0fc1 |
| C, C++ | W | S4 | publishing | hot | 1,200,000 | 535 ns | 750 ns | 1.1 us | 90 us | +7 ns / -139 ns | met | fe0fc1 |
| C, C++ | W | S4 | publishing | scattered | 1,200,000 | 615 ns | 1.1 us | 7.8 us | 611 us | +29 ns / +41 ns | met | fe0fc1 |
| C, C++ | W | S4 | publishing | hashed | 1,200,000 | 845 ns | 1.2 us | 3.1 us | 461 us | +96 ns / +83 ns | met | fe0fc1 |
| C, C++ | C1 | S4 | stopped | read | 2,400 | 489 us | 753 us | 867 us | 953 us | -7.7 us / -46 us | met | fe0fc1 |
| C, C++ | C1 | S4 | publishing | read | 2,400 | 545 us | 796 us | 1.11 ms | 1.17 ms | +14 us / +94 us | met | fe0fc1 |
| C, C++ | C3 | S4 | - | read | 1,200 | 2.27 ms | 4.42 ms | 5.97 ms | 6.13 ms | +74 us / -51 us | **over** | fe0fc1 |
| C, C++ | C2 | S4 | - | changed | 600 | 404 us | 870 us | 20.64 ms | 20.64 ms | +69 us / -81 us | met | fe0fc1 |
| C, C++ | C2 | S4 | - | unchanged | 600 | 477 us | 1.06 ms | 1.09 ms | 1.09 ms | -3.6 us / +14 us | **over** | fe0fc1 |
| C, C++ | C2 | S4 | - | second | 1,200 | 4.1 us | 24 us | 32 us | 33 us | +160 ns / -2.6 us | met | fe0fc1 |
| C, C++ | C4 | S4 | - | first_touch | 4,800 | 20 us | 37 us | 45 us | 68 us | +936 ns / +141 ns | met | fe0fc1 |
| C, C++ | W | S1000 | stopped | hot | 1,200,000 | 322 ns | 357 ns | 488 ns | 67 us | -4 ns / -2 ns | met | 0a601b |
| C, C++ | W | S1000 | stopped | scattered | 1,200,000 | 456 ns | 750 ns | 1.5 us | 109 us | +0 ns / +69 ns | met | 0a601b |
| C, C++ | W | S1000 | stopped | hashed | 1,200,000 | 637 ns | 777 ns | 15 us | 118 us | +0 ns / -22 ns | met | 0a601b |
| C, C++ | W | S1000 | publishing | hot | 1,200,000 | 350 ns | 421 ns | 521 ns | 82 us | +51 ns / +13 ns | met | 0a601b |
| C, C++ | W | S1000 | publishing | scattered | 1,200,000 | 477 ns | 780 ns | 1.2 us | 1.35 ms | +63 ns / +60 ns | met | 0a601b |
| C, C++ | W | S1000 | publishing | hashed | 1,200,000 | 660 ns | 1.0 us | 15 us | 117 us | +77 ns / +280 ns | met | 0a601b |
| C, C++ | C1 | S1000 | stopped | read | 2,400 | 406 us | 725 us | 1.00 ms | 1.23 ms | +2.0 us / -7.8 us | met | 0a601b |
| C, C++ | C1 | S1000 | publishing | read | 2,400 | 464 us | 775 us | 9.51 ms | 12.73 ms | -15 us / +89 us | met | 0a601b |
| C, C++ | C3 | S1000 | - | read | 72 | 2.82 ms | 5.39 ms | 5.39 ms | 5.39 ms | -107 us / +687 us | **over** | 50b50f |
| C, C++ | C2 | S1000 | - | changed | 600 | 1.07 ms | 1.56 ms | 1.96 ms | 1.96 ms | -18 us / +12 us | **over** | 50b50f |
| C, C++ | C2 | S1000 | - | unchanged | 600 | 1.06 ms | 1.82 ms | 2.11 ms | 2.11 ms | -19 us / +27 us | **over** | 50b50f |
| C, C++ | C2 | S1000 | - | second | 1,200 | 3.1 us | 5.8 us | 18 us | 19 us | -19 ns / -77 ns | met | 50b50f |
| Python | W | S4 | - | hot | 1,200,000 | 665 ns | 876 ns | 1.0 us | 65 us | +13 ns / +154 ns | met | 104a2d |
| Python | W | S4 | - | scattered | 1,200,000 | 749 ns | 1.1 us | 1.3 us | 97 us | +41 ns / +92 ns | met | 104a2d |
| Python | C1 | S4 | - | read | 1,200 | 473 us | 703 us | 1.22 ms | 8.47 ms | +5.9 us / -2.9 us | met | 104a2d |
| Rust | W | S4 | - | hot | 1,200,000 | 456 ns | 568 ns | 15 us | 105 us | -15 ns / -41 ns | met | 104a2d |
| Rust | W | S4 | - | scattered | 1,200,000 | 508 ns | 810 ns | 15 us | 73 us | +22 ns / +136 ns | met | 104a2d |
| Rust | C1 | S4 | - | read | 2,400 | 481 us | 715 us | 827 us | 864 us | +3.5 us / -101 us | met | 104a2d |
| `detent get` | C1 (process) | S4 | - | process | 2,400 | 5.19 ms | 6.11 ms | 7.85 ms | 8.91 ms | +56 us / -356 us | **over** | 104a2d |
| `detent get` | C3 (process) | S4 | - | process | 600 | 7.06 ms | 9.61 ms | 11.48 ms | 11.48 ms | +24 us / -1.15 ms | **over** | 104a2d |
| reference | `detent --help` | S4 | - | process | 2,400 | 3.92 ms | 6.26 ms | 6.87 ms | 7.06 ms | -40 us / +314 us | - | 104a2d |
| reference | `/usr/bin/true` | S4 | - | process | 2,400 | 1.93 ms | 2.90 ms | 3.81 ms | 4.32 ms | +53 us / +121 us | - | 104a2d |

Every A/A difference is far inside the 1 ms bar; no cell's verdict depends on its arm. C3 S1000 has 72
samples, so its p99 is its maximum. C2 S4's `changed` p99.9 is one 20.6 ms read (run a5).

## Where the time goes

### C1 for reference (met)

The resident first read's phases (fe0fc1, medians of 2,400): `detent_open` 265 us (86 us user, 183 us
system, 39 minor faults), the first `detent_get` 221 us (91 us user, 130 us system, 31 minor faults). A
marked light run (smoke 261208-080523-734423, loaded host) puts `trust_walk` (the directory trust walk in
`detent_open`, `x::open_publisher_directory`) first at 182 us of the open, then `store_table` 64 us and
`change_open` 45 us; the get spends `select_entry` 41 us, `attach.lease` 28 us, `attach.metadata`
33 us, `seg.open_fstat` and `seg.mmap` 24 us each and `page.verify` 41 us.

### C3, after eviction

Phases (fe0fc1, S4, medians of each run): `detent_open` 0.93 to 1.14 ms with 2 major faults, the first
`detent_get` 1.18 to 1.54 ms with 5 major faults. CPU grows by about 190 us over C1 (user 103 + system
352 us in open, 125 + 450 us in get), so about 1.6 ms of the 2.27 ms is waiting for the device: seven
page-ins of mapped pages and the reads of the files the open and attach read with `read`. S1000
(50b50f): open 1.08 to 1.85 ms and get 1.07 to 2.13 ms, 3 major faults each.

Marked profile: pending (261208-101905-28056a).

### C2, after a republish

S4's first read after a publish touches 3 minor faults; S1000's touches 36 (50b50f), and its median is
2.3 times S4's. Marked profile, per changed and unchanged knob, with the slowest reads: pending
(261208-101905-28056a, 261208-101910-3c4120).

### `detent get`

Spawn to exit: `/usr/bin/true` 1.93 ms, `detent --help` 3.92 ms, `detent get` 5.19 ms resident and 7.06
ms evicted. `detent --help` prints a constant string: its 2.0 ms over `true` is exec and loading of the
817 KB binary (it links only `libc++` and `libSystem`). The read adds 1.27 ms over `--help`; the core's own
C1 is 0.49 ms of it. Hooked profile (exec, `main`, configuration, open, lookup, exit, reap on one clock):
pending (261208-101910-3c4120); a C client process for comparison (spawn-first): pending
(261208-101916-731a64).

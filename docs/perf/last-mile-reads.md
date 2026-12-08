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

### How the profiles were taken

Four jobs at `main` Detent:d5347372 with the probes at Detent:12d3801d, every one exit 0:

| Job | Level | Cells |
|---|---|---|
| 261208-101859-127c8e | light | smoke of every profiled cell (loaded host; checks the instrument only) |
| 261208-101905-28056a | strict | marked: C3 S4, C2 S4, C3 S1000 |
| 261208-101910-3c4120 | strict | marked: C2 S1000; hooked `detent get` resident and evicted, `detent --help`, spawn-first |
| 261208-101916-731a64 | exclusive | spawn-first S4, unmarked, unhooked |

The marked build inserts first-read-probe.py's wall-clock marks into `src/detent_reader/core.cc`,
`src/detent_local/prepared_reader.cc` and `src/detent_local/lazy_page_access.cc` (and five into
`src/detent_agent/main.cc`); each mark names the span that ends at it. Tables give the median over the 12
runs of each run's median, in microseconds, and its share of the sum of the marks. Marks cost a few
microseconds each and the jobs were strict, so the totals sit near, not on, the exclusive baselines.
The hook (`DYLD_INSERT_LIBRARIES`) makes dyld load an extra image: hooked `exec` spans (6.6 ms) are far
above the unhooked process totals (3.92 ms for `--help`), so only the spans after `main` are read from
the hooked runs.

### C3, after eviction: serial cold reads of six files

The first read after eviction reads, one after another, `change`, `selected`, the generation's
`.image`, `.lease` and `.read`, and its segment page; each cold file costs its name lookup and its data
read. CPU is about 1.0 ms of it (fe0fc1: user 103 + system 352 us in the open, 125 + 450 us in the
get, against C1's 490 us in all), and the rest, about 1.6 ms at S4, is device wait (2 major faults in
the open, 5 in the get).

| Span (S4, 28056a) | Where | us | Share |
|---|---|---|---|
| `page.verify` | `lazy_page_access.cc`, the first 64 KB page faulted in (5 major faults) and hashed | 486 | 24% |
| `select_entry` | `generation.cc` `select_entry`: open `.image`, read its 320 bytes | 349 | 17% |
| `store_table` | `generation.cc` `read_table`: open `selected`, map it, hash header and index | 299 | 15% |
| `attach.metadata` | `prepared_reader.cc` `attach`: open `.read`, read its 192 bytes | 243 | 12% |
| `sequences` | `core.cc` `read_table`: the first loads from the `change` mapping (major fault) | 221 | 11% |
| `trust_walk` | `core.cc` `open_store`, `x::open_publisher_directory` (as in C1) | 141 | 7% |
| segment open | `lazy_page_access.cc`: open, checks, `mmap`, `fstatat`, bitmap | 92 | 5% |
| `attach.lease` | `prepared_reader.cc` `attach`: open `.lease`, `flock`, `fstatat` | 68 | 3% |
| `change_open` | `core.cc` `open_store`, `ChangeMapping::open` | 61 | 3% |
| the rest | | 68 | 3% |
| sum of the marks | | 2,028 | |

S1000 (28056a, sum 2,954 us) has the same files with different weights: `sequences` 867 us (29%; its
`change` holds 1,000 sequences, 8,008 bytes, so the loads fault two pages), `store_table` 576 us (20%;
`selected` is 143 KB), `get.to_attach` 441 us (15%: `PagedTable::find` in `store_table.cc` reaching the
namespace's table page, a major fault and its check), `select_entry` 277 us (9%), `attach.metadata`
225 us (8%), `page.verify` 178 us (6%: a 100-knob namespace's page is small), `trust_walk` 123 us (4%).

### C2, after a republish: S1000 walks every attached namespace

`refresh_locked` (`core.cc`) builds the new view by walking every installed entry: for each,
`table->store.find(name)` on the new table and the `attach` lambda's generation check, then a
`std::sort` of the entries. The probe attaches all namespaces first, so at S1000 the walk visits 1,000
entries and reaches all 36 pages of the new 143 KB `selected` (36 minor faults per read); each page's
first reach hashes it (SHA-256 of 4 KB) and checks every entry on it (`PagedTable::check`). The marks
split the walk at the changed namespace (`get.to_attach` before it, `get.refreshed` after it), so the
two together are the walk.

| Span (S1000, 3c4120) | Where | changed us | unchanged us | Share |
|---|---|---|---|---|
| the walk (`get.to_attach` + `get.refreshed`) | `core.cc` `refresh_locked`; `store_table.cc` `find`, `check` | 815 | 801 | 71% |
| `store_table` | `generation.cc` `read_table`: the new `selected` | 97 | 97 | 9% |
| the new generation's records | `select_entry` 52, `attach.lease` 44, `attach.metadata` 35 | 133 | 133 | 12% |
| the segment and page | `lazy_page_access.cc` | 81 | 80 | 7% |
| sum of the marks | | 1,139 | 1,125 | |

The tail is the same walk: the 60 slow reads the job keeps (five per run, 1.39 to 2.15 ms and one
17.2 ms outlier in `get.refreshed`) spend 0.84 to 1.6 ms in it, with about 1.0 ms user CPU and no
major fault. The marks do not split the walk between page hashing, entry checks, the 1,000 finds and
the sort.

S4's walk is four entries. Its unchanged knob's median read (28056a, sum 546 us) spends `store_table`
84 us (15%), the segment's open, checks and map 143 us (26%), `page.verify` and the first touch 69 us
(13%), `select_entry` 63 us (11%), `attach.lease` 63 us (12%), `attach.metadata` 47 us (9%) and
`get.refreshed` 54 us (10%). Its p99 (1.06 ms) is a slow mode, not a phase: of the 33 reads at or over
1 ms the job keeps (five per run at most), 32 are unchanged reads, CPU-bound (user about 280 + system
about 770 us, wall equal to CPU, 0 major faults), and every phase in them runs about 2.2 times its median (`store_table` 188 against 84 us,
`seg.open_fstat` 130 against 76, `attach.lease` 102 against 63). Unmeasured candidates: the core's clock
after the probe's 2 ms sleep, and the probe's `collect` every 16th publish, which always precedes an
unchanged read. The exclusive baseline shows the mode in every run (each run's maximum 1.03 to 1.09 ms).

### `detent get`

Spawn to exit, exclusive and unhooked (104a2d): `/usr/bin/true` 1.93 ms, `detent --help` 3.92 ms,
`detent get` 5.19 ms resident and 7.06 ms evicted. The hooked runs (3c4120, strict) split the process:

| Span | Resident us | Evicted us |
|---|---|---|
| spawn to the hook's constructor (exec, dyld; inflated by the hook) | 6,642 | 8,439 |
| to `main` (static initialisers) | 74 | 94 |
| `main` to the print: the read in process | 430 | 2,337 |
| - configuration (`cli.config`) | 52 | 81 |
| - the core's `detent_open` | 200 | 947 |
| - the core's first `detent_get` | 156 | 1,269 |
| - the print | 19 | 35 |
| the print to the exit handler (teardown) | 99 | 106 |
| exit to reap | 150 | 186 |

In process, `detent get` reads in 0.43 ms resident, under the bar; evicted it pays C3 (2.34 ms, with
the same spans: `page.verify` 618, `store_table` 388, `sequences` 332, `select_entry` 231,
`attach.metadata` 204 us). Spawn to exit, the process costs the rest: `true` alone is 1.93 ms, and
`--help` (no read) 3.92 ms, so 2.0 ms of `detent get` is exec and loading of the 817 KB binary
(`libc++` and `libSystem` only). A C client process is no faster here: spawn-first (`lmr_probe first`,
exclusive 731a64) is 6.54 ms p50 (A/A -0.80 ms), and `lmr_probe` also loads Homebrew's `liblz4` and
`libzstd`, outside the shared cache.

Whether the 1 ms bar for `detent get` includes spawn and exec is the owner's question; the numbers
above keep spawn to exit and the in-process read apart.

## Plan

Ranked by what each step closes. Gains are estimates from the marks until an exclusive A/A before and
after measures them; each step lands with its own.

1. C2 S1000 (changed and unchanged, p50 and p99): refresh only what moved. `refresh_locked` carries
   each installed entry whose slot sequence has not moved into the new view as it is (no `find`, so no
   table page reached or hashed), finds and attaches only the moved ones and `want`, and merges into
   the sorted entries instead of sorting. The walk's 0.80 ms becomes a copy of 1,000 entries (tens of
   microseconds): C2 S1000 from 1.13 ms to about 0.35 ms p50, its p99 under 1 ms. It also removes
   S4's sort. It changes the reader's refresh mechanism, so it starts with its lifecycle table in
   `docs/mechanisms/reader-core.md` and a design check; the rule to prove there is that every publish
   that changes, removes or reassigns a namespace moves its slot's sequence, as lookups already trust
   (`core.cc`, the entry's `sequence` check). Files: `src/detent_reader/core.cc`,
   `docs/mechanisms/reader-core.md`.
2. C3 S4 and S1000: overlap the cold reads, no format change. Advise `change` and `selected` together
   at open (`F_RDADVISE` or `MADV_WILLNEED` on both before the first load; at S1000 the whole 8 KB of
   `change`), and in `attach` open `.image`, `.lease` and `.read` and advise them together before
   reading any, then advise the segment page as soon as the root names it. Expected: two to three of
   the five serial waits overlap, 0.5 to 0.9 ms. Name lookups stay serial, so the step starts with one
   more probe mark between each `openat` and its read to split lookup from data. Files:
   `src/detent_reader/core.cc` (`open_store`, `read_table`), `src/detent_local/generation.cc`
   (`read_table`, `select_entry`), `src/detent_local/prepared_reader.cc` (`attach`),
   `src/detent_local/lazy_page_access.cc`, `src/detent_local/store_table.cc` (`PagedTable::map`).
3. C3: fewer cold files, a format change (design review first, per the quest's contract): the
   192-byte reader metadata (`.read`) in the 320-byte `.image` record, so attach opens one record, not
   two. Expected 0.2 to 0.25 ms (`attach.metadata`). Files: `src/detent_local/generation.cc`,
   `src/detent_local/generation_file_access.hh`, `src/detent_local/prepared_reader.cc` and the
   publisher's writer of the records. With 2 and 3, C3 S4 is about 1.2 to 1.4 ms p50: its CPU alone
   is about 1.0 ms, so C3 is the likely A4 gap unless the cold CPU (system 0.80 ms against C1's
   0.31 ms) also falls.
4. C2 S4 unchanged, p99: first find the slow mode's cause, probe only: tag each C2 record with its
   publish index and whether `collect` preceded it, and time a fixed calibration loop just before the
   read. If it is the clock, the lever is the per-publish fixed path of about 0.45 ms (`store_table`
   84, the three record opens 173, the segment 143 us): cutting 100 to 150 us puts the slow mode
   under 1 ms; step 1 removes `get.refreshed`'s sort, step 3 one record open. Files:
   `docs/perf/last-mile-reads-probe.cc`, then as steps 1 and 3.
5. `detent get`: in process it meets the bar resident (0.43 ms) and follows C3 evicted. If the owner's
   bar includes spawn, no step reaches it (`true` alone is 1.93 ms); what remains is the 2.0 ms the
   binary adds over `true` and the 0.1 ms teardown: leave without teardown after the print, then
   split exec with a minimal binary of the same link line before choosing between dead-stripping, a
   smaller text and fewer initialisers. Files: `src/detent_agent/main.cc` and the `detent` target in
   `src/CMakeLists.txt`.

### Step 3, proposed for a design review: the reader metadata in the image record

Not built; a change to bytes on disk, so it waits for a design review (the quest's contract).

- **Today.** A generation's first attach reads two records after its lease: `.image` (the 320-byte
  paged root, whose SHA-256 the table entry carries) in `select_entry`, then `.read` (the 192-byte
  reader metadata: generation id, root checksum, counts, physical bytes) in `PreparedReader::attach`.
  Each is its own name lookup, open, owner, link and ACL check, and data read: `attach.metadata` is
  243 us of C3 S4's 2,028 us (12%), 225 us at S1000, and 35 to 47 us of every C2 read.
- **Proposed.** One record: `.image` holds the root, then the reader metadata (512 bytes). The table
  entry's root checksum still covers the root's 320 bytes alone; the reader checks the metadata
  against the root exactly as now (`metadata.root_checksum == descriptor.checksum`, the counts against
  the root's). The `.read` file goes away; the publisher writes and syncs one file fewer per
  generation, and collection and recovery count one name fewer.
- **Expected.** C3 0.20 to 0.25 ms p50 less (one cold lookup, open and read gone); C2 35 to 47 us.
- **Touches.** The writer (`paged_publication_artifacts.cc`, `agent_store.cc`), the store's census and
  recovery (`disk_store.cc`, `trusted_restart.cc`), the names (`names.hh`), the readers
  (`generation.cc` `select_entry`, `prepared_reader.cc` `attach` and `metadata_ready`), and the image
  extent the record check requires. Greenfield: no reader of the two-file layout remains.
- **Without it.** Plan step 2 can overlap the two reads (advise `.read` before reading `.image`), which
  keeps the second lookup and check but hides most of its device wait.

# First-read repeatability on main (RC-2, reader.md T2)

Measures whether main's fresh-process first read with resident data repeats below 1 ms, with no code
change. Driver: `docs/perf/first-read-repeat.py`. It reuses the first-read gate's programs, stores
and toolchain checks (`docs/perf/first-read-gate.md`) and times main's reader core alone.

## What it times

Each sample is one process, `first_read_core --core DIR NAME EXPECTED`
(`tests/detent_system/first_read_phases.cc`), timed with `steady_clock` from `detent_open` entry to
the first checked value. Process launch and dynamic loading are excluded. Each sample prints its
phases (open, lookup) with wall time, user and system CPU and minor faults.

A run does the following:

1. It clones the cell's store with `cp -c`.
2. For a running cell, it starts the test writer's publisher over the clone: a one-knob delta every
   20 ms, collected every 16 publications, to `n0` (`first_read_phases --publish`) or to the 5M
   store's `primary` (`--publish-into`). The run records the publisher's CPU time.
3. It reads every store file into the page cache, so the data is resident.
4. It starts five warmup processes, then takes 200 samples over 40 keys in turn.

Per run, it reports the count below 1 ms (strictly), the median, the nearest-rank p99 (the 198th of
200), the maximum, each phase's median, and the five slowest samples with their phases (every
sample at or over 1 ms when more miss). `first-read-repeat.py selftest` checks that counting rule
on fixed numbers.

Each job is one cell, two runs back to back: an A/A pair at one commit, whose difference (second
minus first) is the cell's noise floor. Five jobs per cell give ten runs.

## The stores

`first-read-repeat.py prepare OUT 10k 5m` builds the tree with Homebrew LLVM 23.1.2, Release,
`DETENT_READ_COUNTERS=OFF` and the SDK named by LLVM's config file, checks the CMake cache for each,
and adds its targets through `CMAKE_PROJECT_detent_INCLUDE`, so no tree file is edited.

- 10k: the gate's stores, 10,000 int knobs `n<i % N>:k<i>` = 3i + 1 plus `n0:tick`, for N = 1 and
  1,000, written by `first_read_phases --generate`.
- 5m: the `5000000-restore-r12` records. The r12 store directory no longer exists; its records are
  the pinned corpus `.scratch/dense/corpus-5m.bin` (SHA-256 `bb87ae5d...52bc835`), extracted from
  `5000000-restore-r12/agent-0/generations` by `docs/design/dense-pages-model.py`. prepare checks
  the hash, converts the bodies to main's varint body (`docs/perf/one-knob-type-corpus.py`) and
  exports one namespace, `primary`, with main's `first_read_export`. The 40 keys are integer knobs
  without overrides, sampled from the corpus with seed `0x524541444552`.

## How to run it

```sh
campaign job submit --quest rc2-first-read-repeat --for A1,A3 --level strict --minutes 10 --env REPEAT=1 \
  --build '/usr/local/bin/python3 -I docs/perf/first-read-repeat.py prepare .scratch/first-read-repeat 10k' \
  -- /usr/local/bin/python3 -I docs/perf/first-read-repeat.py measure .scratch/first-read-repeat stopped:1
```

`REPEAT` only separates the five jobs of a cell. `first-read-repeat.py report LOG...` turns the
jobs' `REPEAT cell` lines into the table's rows.

## Results

Ten runs per 10K cell (five jobs, an A/A pair each), at 6ce44687, strict. Times in us; ranges over the
ten runs; the A/A column is the absolute difference between the two runs of a job (median, max over
the five pairs).

| Cell | Runs | Below 1 ms (min/max of 200) | p50 | p99 | max | A/A p50 | A/A p99 |
|---|---|---|---|---|---|---|---|
| stopped:1 | 10 | 200/200 | 352-472 | 509-712 | 605-804 | 49 (max 113) | 62 (max 113) |
| running:1 | 10 | 200/200 | 338-494 | 496-763 | 510-927 | 83 (max 115) | 101 (max 239) |
| stopped:1000 | 10 | 199/200 | 340-431 | 476-873 | 509-1,128 | 11 (max 37) | 59 (max 353) |
| running:1000 | 10 | 200/200 | 340-446 | 513-700 | 559-899 | 70 (max 101) | 78 (max 155) |

One of 2,000 samples per cell misses 1 ms: stopped:1000 job 261229-200355-c8de18 run 2 (1,128 us).
Its slowest sample: open 788 us (user 275, system 514, 41 faults) and lookup 341 us (24 faults), against
the cell's medians of open 232 us and lookup 132 us at the same fault counts: the same work with 2-3x
the system time, a scheduling or syscall stall, not extra work. Jobs: stopped:1 b7a531 f675e0 0f86d1
6b8bbc 5f16d0; running:1 97c3d6 6a02cb 45c986 5f2fd2 bdf343; stopped:1000 76387f 2f4a12 48dae7 c8de18
a3b1c8; running:1000 059420 37d047 0a1d64 389938 e1db53 (all 261229-2002..2004, prefix 261229-20xxxx).
The 5M cells are blocked (A2).

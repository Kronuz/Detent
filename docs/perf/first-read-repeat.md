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

Pending.

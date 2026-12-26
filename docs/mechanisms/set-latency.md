# Where one `detent set` spends its time

One `detent set` to a durable commit is serialized device flushes: on macOS each `F_FULLFSYNC`
drains the drive's cache, about 21 ms on this host (p50 20.75 ms, p10-p90 20.2-21.9 ms over 800
calls), and nothing else in a set costs more than 27 ms. There is no timer, poll interval or
batching window behind the fixed cost: it is the flushes, and it does not grow with the store.

## The probe

`benchmarks/set_latency/` builds a release tree and `libsetprobe.dylib` (`build.sh`), then
`probe.py KNOBS STORES OUT REPS` founds a store of KNOBS knobs and runs REPS x 40 sequential
`detent set`s twice: plain (nothing loaded, the benchmark's row) and probed, with the interposer in
the CLI and the authority timestamping flushes, socket I/O and blocking waits on one clock
(`CLOCK_UPTIME_RAW`). It joins both processes' logs per set and writes the phase table,
per-repetition p50s and typical timelines to `OUT/result.json`. The interposer adds about 18 ms to
a set (probed against plain); the phases are the probed arm's.

## The phases

Medians of 200 probed sets at 100,000 knobs, `quiet exclusive`, 5 repetitions. Before: Detent:f6bc2ece,
job 261226-151231-52aefd. After: the fix below, Detent:1ba43cc9, job 261226-152224-c2f887.

| Phase | Boundaries | Before (ms) | After (ms) | Device flushes |
|---|---|---:|---:|---|
| CLI start | spawn to `detent`'s exec of `detent-agent` | 12.8 | 13.4 | |
| Agent hand-off | exec to the first state-file sync | 26.6 | 26.4 | |
| State save before send | the request's save, to the connect | 46.8 | 26.8 | before 2 full; after 1 barrier, 1 full |
| HTTP request | connect, TLS, request read by the authority | 0.8 | 2.3 | |
| Authority admit | request read to its first journal flush | 6.9 | 7.1 | |
| Consensus commit, durable flush | first flush to the end of the last before the answer | 44.2 | 44.9 | 2 full (Batch turn, HardState turn) |
| Answer | last flush to the response write | 1.9 | 1.9 | |
| Answer to CLI | response write to the settle save | 0.5 | 0.6 | |
| Settle save and exit | the answer's save, to exit | 43.3 | 23.6 | before 2 full; after 1 barrier, 1 full |
| Total (probed) | | 186.8 | 148.9 | 6 full -> 4 full, 2 barriers |

After's HTTP request and admit medians leave out one set of 200 whose request read the probe did
not find. The authority's flushes are 41.5 ms of its 44.2 ms; the CLI's are 83.4 ms of the set.

The phase that held the fixed cost was the CLI's own: `StateFile::save` (`src/detent_agent/producer.cc`,
the `synchronize` calls at line 226 at Detent:f6bc2ece) ran twice per set, before the send and after
the answer, each a full flush of the staged file and another of `S/producer`: 4 of the set's 6
flushes, 83 ms. The other 2 are the authority's journal turns, the Batch turn (24+340 B) and the
HardState turn (24+34 B): consensus applies an entry only through `durable_.commit_index` (consensus `core.h`, lines
2056-2062 at Detent's pin), so the answer waits for both.

## The fix

On macOS a save now orders the staged file with `F_BARRIERFSYNC` (0.78 ms p50, 0.58-1.30 ms
p10-p90 over 400 calls) ahead of the rename and issues the one full flush on `S/producer` after it,
which drains the file's data with the directory's: each save stays durable at return and leaves the
old or new file whole (docs/mechanisms/producer-state.md, "The state file"). Linux keeps `fsync`
on both.

| Arm | Before p50 (ms), median [range] of 5 | After p50 (ms) | Change |
|---|---:|---:|---:|
| plain (the benchmark's row) | 168.2 [166.8, 169.1] | 131.3 [129.3, 145.4] | -36.9 ms, -22% |
| probed | 186.8 [185.7, 188.9] | 148.8 [146.4, 157.8] | -38.0 ms, -20% |

The two full flushes removed are 41.5 ms at p50, less two barriers (1.6 ms): the plain arm's
-36.9 ms is that, within the range. The remaining 131 ms is 4 full flushes (about 85 ms with the
two barriers), the process start and hand-off (40 ms) and about 12 ms of request, admit and answer.

## What remains

1. The authority's second flush per commit, the HardState turn (about 21 ms), is a consensus
   durability change and its own quest.
2. The settle save's full flush stays: it is the state file's durability rule (the answer's
   sequence is durable when `detent set` exits).
3. Start and hand-off (about 40 ms) are two process images, `detent` then `detent-agent`.

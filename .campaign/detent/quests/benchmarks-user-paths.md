# benchmarks-user-paths: Benchmarks page: set at scale, cold and warm reads per API and detent get

Risk: low (a benchmark harness and one docs page; no product code). The lead writes this quest;
contributors read it and never edit it. Its machine state is in `state.json`:
`campaign status benchmarks-user-paths`.

## Outcome

The site's Benchmarks page (`site/src/content/docs/benchmarks.md`) shows what a user's own
operations cost, measured on one named machine at named commits, in factual present tense:

1. Set: how long one `detent set` takes, end to end from the command to a durable commit at the
   authority, and the update throughput, with 100,000, 500,000 and 5,000,000 knobs in the store.
2. Read: how long one read takes through each API a user calls: the C/C++ reader
   (`libdetent_reader`), the Python binding, the Rust binding, and `detent get`. Each is given
   cold (the first read in a fresh process: open, map and look up) and warm (steady-state
   lookups, p50 and p99), at the same store sizes.

The page carries no before/after of a fix and no history. A table belongs on it only when it
measures a user path; the whole-snapshot-versus-authority comparison and the hash-alone row go
(a mechanism note may keep them). Footprint may stay. Each table names its command, the
benchmark source and the raw artifact. A reader can rerun every number from the page.

## Acceptance criteria

- A1 [artifact] The harness under `benchmarks/user_paths/` (and `bindings/rust/benches/` for Rust)
  builds one store per size and runs every case above; a raw artifact
  `benchmarks/user-paths-<date>.json` records machine, OS, build type, commit, store size, cold
  and warm cases per API, repetitions, medians and ranges.
- A2 [artifact] Every published number comes from `quiet exclusive` jobs (each under 30 minutes;
  split by size), at least five repetitions per case, medians with ranges, at one named commit;
  the jobs' ids are in the artifact (`benchmarks/user-paths-<date>.json`) and the journal.
- A3 [artifact] "Cold" is defined on the page by what it includes and by the file-cache state.
  If this machine cannot drop the page cache unprivileged, the page says the file cache was warm
  and cold means a fresh process. Never call a warm-cache run cold-cache.
- A4 [artifact] `site/src/content/docs/benchmarks.md` holds the set table and the read table (API
  by size, cold and warm) in present tense, with no before/after or history, and keeps "What
  Hasn't Been Measured" true.
- A5 The suite passes at the landed commit (the docs rules included).

## Contracts

None: benchmarks and a docs page. The harness uses the public C reader API, the bindings' public
APIs and the `detent` CLI as a user would.

## Decisions

Lead, 2026-12-26: A2 is an artifact criterion. Published numbers are measured at one named commit
(Detent:1514a971) and cited with their job ids; a merge of main before landing does not rerun them.


Owner, 2026-12-26: the page shows set-at-scale and per-API cold and warm read costs, `detent get`
included, factual and present tense.
Lead, 2026-12-26: its own quest. `benchmarks.md` moves out of docs-site-start's file set; that quest
never edited it.

## May land early

Not applicable.

## Tasks

None.

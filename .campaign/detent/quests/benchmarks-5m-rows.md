# benchmarks-5m-rows: The Benchmarks page carries the 5,000,000-knob rows

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status benchmarks-5m-rows`.

## Outcome

The site's Benchmarks page (site/src/content/docs/benchmarks.md) shows every table at 5,000,000 knobs beside 100,000 and 500,000: `detent set` at scale, the HTTP update API with 1 and 64 producers, cold first reads (cached and uncached) through C, Rust, Python and `detent get`, warm hot and scattered lookups, and the footprint. The paragraph saying the 5M rows are missing is gone. Owner's request (2026-12-26): set at scale, reads through each API and `detent get`, cold and warm, factual, present tense. agent-start-at-scale (landed Detent:33955ced) made the 5M agent start in about 12.7 s, which unblocks the case.

## Acceptance criteria

- A1 The user_paths harness runs at 5,000,000 knobs with the same method as the 100k and 500k rows (one `quiet exclusive` job per case and size, 5 repetitions, every read checked against the value written): exclusive jobs at main, each within the 30-minute cap (split cases across jobs as needed).
- A2 [artifact] The raw artifact holds the 5M results with host, commit and job ids: `benchmarks/user-paths-2026-12-26.json` or a new dated file the page links.
- A3 [artifact] The page carries the 5M rows in every table and no "not on this page" paragraph: `site/src/content/docs/benchmarks.md`: "5,000,000"
- A4 The site builds (the Docs workflow on the pushed branch) and the suite passes.

## Contracts

None.

## Decisions

Lead, 2026-12-26: if a 5M case cannot finish inside one 30-minute exclusive job even split by case, the page states that case's limit with its measured cause instead of a number, and the journal names the job.

## May land early

None.

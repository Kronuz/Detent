# last-mile-reads: journal

State: waiting on jobs 261208-101859-127c8e 261208-101905-28056a 261208-101910-3c4120 261208-101916-731a64
Quest: .campaign/detent/quests/last-mile-reads.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

T1, A2's baseline: done. The four exclusive baselines (fe0fc1, 0a601b, 50b50f, 104a2d) are tabulated
in docs/perf/last-mile-reads.md: 27 of 34 cases meet the bar, 7 over (C3 S4 and S1000, C2 S1000
changed and unchanged, C2 S4 unchanged at p99, `detent get` resident and evicted).

Profiles of the over-bar cells, at main d5347372 with probes 12d3801d (session 2 resumed here):
- 261208-101859-127c8e (light): smoke of the hook, the marked `detent`, C2 per kind, spawn-first
- 261208-101905-28056a (strict, after it): marks for C3 S4, C2 S4, C3 S1000
- 261208-101910-3c4120 (strict, after it): marks for C2 S1000; hooked `detent get` resident and evicted,
  `--help`, spawn-first
- 261208-101916-731a64 (exclusive, after it): spawn-first S4 baseline (a C client process, spawn to exit)
Cancelled, superseded by these: 261208-101739-aeda72, 101753-60f460, 101759-862100, 101804-b884e5.

## Next

1. Read the profiles whole; fill "Where the time goes" in docs/perf/last-mile-reads.md with the file
   and function per over-bar cell.
2. Write the ranked plan per over-bar cell here; name the files it needs under Blocked on.

Hypotheses the profiles test (from the baseline phases and src/detent_reader/core.cc, unmeasured):
- C2 S1000: the probe's `replace` attaches all 1,000 namespaces first, and refresh_locked
  (core.cc) walks every installed entry on any publish (table->store.find + attach per entry, then a
  sort): O(attached namespaces) per refresh, plus the new table's 36 minor faults.
- C3: ~1.6 ms of 2.27 ms is device wait (CPU only +190 us over C1; 7 major faults); the marks place
  it among trust_walk, change_open, store_table, attach and page.verify.
- `detent get`: exec of the 817 KB binary is ~2 ms over /usr/bin/true (--help 3.92 vs 1.93 ms); the
  read adds 1.27 ms over --help, 0.49 ms of it the core's C1.

## Blocked on

Nothing.

## Evidence

msg (lead, smoke 2's rpath failure): fixed at e119516b (RUSTFLAGS rpath); smoke 3 and the four
baselines resubmitted behind it.

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- Release workload: 100K int64 knobs in two shapes, S4 (4 x 25,000, the pinned 100K corpus's shape)
  and S1000 (1,000 x 100); 5M is after release (D193). Written by GenerationWriter, the agent's own
  paged publication.
- The agent serves no local read socket in the release (no listener in src/detent_agent); that path
  is recorded as absent, not measured.
- C3 (eviction) uses a fresh APFS clone per sample: `purge` needs root, and a clone's data is not in
  the page cache under its new vnodes.
- Probes live beside the perf note as docs/perf/last-mile-reads{.sh,.py,-probe.cc,-python.py,-rust.rs}
  (the quest allows probes that change no behaviour to land early); they are outside the named file
  set, which the lead may widen to them. Jobs run at main with the probes from this branch.
- Profile instrument: the marked build also marks `detent get`'s main.cc (main, config, args, open,
  lookup, print) in the job's checkout, restored after the build like first-read-probe.py's marks, and
  dumps marks with absolute times; a hook library (the probe built with LMR_HOOK, inserted with
  DYLD_INSERT_LIBRARIES) gives exec and exit times on the same clock. /usr/bin/true is a platform
  binary (dyld ignores the hook), so it stays an unhooked reference.
- design note: Python is 3.15.2 (what /usr/local/bin/python3 is and the binding was built for), not 3.14.
- Reused: first-read-probe.py's marks (the core's phase profile) and the first-read gate's toolchain
  and build settings. reader_bench and first_read_core do not cover p99.9, C2-C4, the bindings or
  `detent get`, so the probe is new.

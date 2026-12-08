# last-mile-reads: journal

State: waiting on jobs 261208-080523-734423 261208-080528-fe0fc1 261208-080531-0a601b 261208-080535-50b50f 261208-080539-104a2d
Quest: .campaign/detent/quests/last-mile-reads.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

T1, A2's baseline. Smoke 1 (261208-075030-dc2f7a, light) ran every core cell; it failed on the Python
probe's module path (fixed at 74948f10). Smoke 2 (261208-080243-06d0e4) failed: lmr_rust had no
rpath (a dependency's rustc-link-arg does not reach the binary; install_name_tool cannot fit it),
fixed at e119516b with RUSTFLAGS; its four baselines were skipped behind it. Smoke 3
(261208-080523-734423, light): Rust, `detent get`, S1000 eviction, one profile cell. Baseline,
exclusive, at main with the probes from e119516b (`--ref PROBE`), each after smoke 3:
- 261208-080528-fe0fc1: S4 core cells (W stopped/publishing, C1 stopped/publishing, C3, C2, C4)
- 261208-080531-0a601b: S1000 W and C1
- 261208-080535-50b50f: S1000 C3 and C2
- 261208-080539-104a2d: Python, Rust, `detent get`, spawn baselines

Smoke 1 numbers (light, loaded host, one pair; not evidence): C1 S4 p50 0.93 ms, C3 S4 2.8 ms (2+5
major faults: the clone is cold), C2 S4 0.55-0.63 ms, C2 S1000 2.0 ms, C4 42 us, W 1-2 us.

## Next

1. Profile job (profile-prepare, then `profile` on every cell over 1 ms) once the baseline names them.
2. Write docs/perf/last-mile-reads.md; State ready for review.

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
- Reused: first-read-probe.py's marks (the core's phase profile) and the first-read gate's toolchain
  and build settings. reader_bench and first_read_core do not cover p99.9, C2-C4, the bindings or
  `detent get`, so the probe is new.

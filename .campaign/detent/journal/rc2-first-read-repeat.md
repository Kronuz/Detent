# rc2-first-read-repeat: journal

State: ready for review (lead: reruns at f350c503 recorded in docs/results/first-read-repeat.md)
Quest: .campaign/detent/quests/rc2-first-read-repeat.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Driver `docs/perf/first-read-repeat.py` (prepare 10k|5m, measure CELL, selftest, report) at
  b4e5b051. Branch code equals main 67c9f765 (only `.campaign/` differs). Smoke job
  261229-192211-263ab2 (light, prepare 10k+5m, one run stopped:1, probes the test writer on the
  5M store).
- Round at 6ce44687: selftest passed (261229-200241-0d8694); 20 10K cell jobs and the A4 profile
  queued with `--inputs` (src, include, first_read_phases.cc, the driver), so a later change to
  the exporter does not void them. 10K build and stores verified in 261229-200247-b7a531's log.
- 5M store: the r12 store directory is gone; its records survive as the pinned corpus
  `.scratch/dense/corpus-5m.bin` (SHA-256 bb87ae5d...c835, dense-pages-model's extract of
  `5000000-restore-r12/agent-0/generations`). prepare converts it to the varint body
  (`one-knob-type-corpus.py`) and exports it with main's `first_read_export` (1 namespace).

## Next

0. Round 2 (f77b8617, 20 jobs): 7,995 of 8,000 below 1 ms; the one miss is f6340c stopped:1 run 1
   (195/200, five samples 2.1-16.7 ms): CPU per phase at the median, wall 8-64x: a stall, not work.
   Both rounds: 15,994 of 16,000, p99 under 1 ms in 79 of 80 runs. A4 profile 261230-014826-21b4ed passed: every mark's p90 under 160 us, p99 636/696 us; no slow phase,
   so f6340c's slow samples are stalls (see docs/results/first-read-repeat.md).

1. A4: profile job (stopped, 1 and 1,000 namespaces) at ba0fb43f; read its phase medians/p90 against
   the slowest sample above. The stall shows as system time with equal faults.
2. A6 (the lead's): the numbers support: a first read (open plus lookup, 40 integer keys, 10K
   knobs, 1 or 1,000 namespaces, stopped or running publisher) is below 1 ms in 7,999 of 8,000 timed
   samples over 40 runs (p50 340-494 us, p99 476-873 us); every run's p99 is below 1 ms and 39 of 40
   runs hit 200/200; the one miss is a 1,128 us system-time stall. 5M cells (A2) are not measured.
3. A2 after the lead rules on Blocked on.

## Blocked on

A2 (the 5M cell) only, on the lead: a file outside my set. Main has no writer of a 5M store that
the reader core reads. `first_read_export` writes the pre-D8 one-entry table (one entry named
`namespace`, `disk_store_entry`, through `tests/detent_local/trusted_records.hh` `select`), so
`detent_get` on `primary:*` answers `unavailable` (jobs 261229-193500-f37cf1, 261229-195627-7e0531:
"first value differs: unavailable"). The test writer opens that store, but its limits (64 MiB
heap ledger, default view records) cannot publish 5M records itself.

1. Recommended: add `tests/detent_system/first_read_export.cc` and
   `tests/detent_local/trusted_records.hh` to this quest's set. The export writes one table
   entry per namespace, named after it, as the agent writes them (D8); `select` takes the entry
   name and keeps `disk_store_entry` as its default for the store-level tests. Small, and it
   also gives reader-get-identity's A4 a 5M store the core reads.
2. Add `src/detent_testing/generation_writer.cc`: writer limits sized from the store, publishing
   the corpus through `Snapshot`. Larger and slower (5M knobs through one snapshot).
3. Move A2 to a follow-up quest.

The 10K cells (A1, A3, A4, A5) do not wait on this: their jobs build neither file.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | docs/results/first-read-repeat.md (both rounds' tables and every job id); rerun jobs at f77b8617: 261229-224410-60482a, 261229-224430-1e2fb1, 261229-224433-f6340c, 261229-224437-1b5237, 261229-224441-7a32cf, 261229-224445-3c71ed, 261229-224449-9242e6, 261229-224452-0eeee6, 261229-224455-42a770, 261229-224458-a94e16, 261229-224503-0dcd72, 261229-224507-286734, 261229-224513-0ba190, 261229-224516-d80de2, 261229-224518-970d1e, 261229-224521-5f954a, 261229-224523-469e54, 261229-224526-e7b16f, 261229-224528-6fded5, 261229-224531-018edd |
| A2 | moved to rc2-first-read-5m by the lead; not this quest's (quest file on main) |
| A3 | the same 20 rerun jobs (A/A pair each, differences in docs/results/first-read-repeat.md): 261229-224410-60482a, 261229-224430-1e2fb1, 261229-224433-f6340c, 261229-224437-1b5237, 261229-224441-7a32cf, 261229-224445-3c71ed, 261229-224449-9242e6, 261229-224452-0eeee6, 261229-224455-42a770, 261229-224458-a94e16, 261229-224503-0dcd72, 261229-224507-286734, 261229-224513-0ba190, 261229-224516-d80de2, 261229-224518-970d1e, 261229-224521-5f954a, 261229-224523-469e54, 261229-224526-e7b16f, 261229-224528-6fded5, 261229-224531-018edd |
| A4 | 261230-014826-21b4ed (profile at the head), 261229-213659-ac254b (profile before) |
| A5 | 261229-224427-542c41 selftest at f77b8617 |
| A6 | D276 |

`campaign brief` at ba0fb43f marks A1, A3 and A5's jobs "ran other code": the only code change since
6ce44687 is `docs/perf/first-read-probe.py` (the profile patch), which they do not use. The lead may
accept them or ask `campaign verify`; A4's failed 261229-200432-f8da80 and 261229-195722-944d4b
(cancelled) are superseded by 261229-213659-ac254b.

Other jobs: 261229-192211-263ab2 and 261229-195611-d15051 (smokes, cancelled before they ran); 261229-193445-736b96 (selftest, passed at ccad24ec); 261229-193500-f37cf1 (5m-stopped at ccad24ec, superseded by the publisher change: its build showed the test writer opens the 5M store and refused only the `n0` delta target); the 22 round-1 jobs at ccad24ec and the 25 of the 5717162e round cancelled before they ran, superseded by the exporter decoupling; 261229-195627-7e0531 (5m-stopped at 5717162e, failed: unavailable); 261229-195629-ed5fab (cancelled while running, same store).

## Result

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

Profile patch: `first-read-probe.py` anchored `attach.decode_root` on `metadata_name(`, which left
`attach()`; it now follows the `root.cursor` check (ba0fb43f). All other anchors verified against main.
The patch file is outside the quest's set (the lead asked for it); the profile also runs 1 namespace.

Round-1 jobs (the 20 at 6ce44687, ids in docs/results/first-read-repeat.md) are superseded in the rows by
the rerun but stand as round 1.

## Rulings I made

- R1 The 5M `5000000-restore-r12` store is the pinned r12 corpus (`.scratch/dense/corpus-5m.bin`,
  SHA-256 bb87ae5d...c835) converted to main's varint body and exported by main's
  `first_read_export` as one namespace: the r12 store directory is gone and main reads only the
  current format. 40 integer keys without overrides, sampled with seed 0x524541444552.
- R2 A1 is an [artifact] criterion, so the 10K cell jobs are tagged A3; the A1 row cites them.
- R3 Each job is one cell, two runs back to back (an A/A pair, A3); five jobs per 10K cell, two per
  5M cell. Strict jobs are capped at 10 minutes by the tool (D135's 30 is the outer bound).
- R4 A run below 200/200 still passes its job: the job fails only on a failed read or publisher.
- R5 `first_read_phases --publish-into DIR NAMESPACE`: the gate's publisher over the 5M store's
  `primary` namespace; `--publish DIR N` is unchanged, both one function.

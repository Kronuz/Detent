# rc2-first-read-5m: The 5M first-read cell: an export that writes one entry per namespace, and 200 fresh reads at 5M (RC-2)

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status rc2-first-read-5m`.

## Outcome

`first_read_export` writes the pinned 5M corpus (`.scratch/dense/corpus-5m.bin`) as one table entry per namespace (D8), so the reader core reads it, and the 5M first-read cell is measured with the publisher stopped and running. The `trusted_records.hh` change is additive: every existing caller builds and behaves as before.

## Acceptance criteria

- A1 The exported 5M store answers `detent_get` for sampled keys in every namespace by value (no `unavailable`): a light job tagged `--for A1`.
- A2 200 fresh first reads of the exported store, publisher running and stopped, measured from `detent_open` entry to the first checked value (reader.md T2): strict jobs tagged `--for A2`, results in `docs/results/first-read-repeat.md` with every job id (outside the script directory, so the jobs stay docs-apart).
- A3 Every run that misses 200/200 has the phases of its slowest samples recorded: strict jobs.
- A4 The suite check passes at the landed code (every `trusted_records.hh` caller).

## Contracts

None.

## Decisions

Lead, 2026-12-29: split from rc2-first-read-repeat (its former A2), option 1 of its contributor's report: the export writes one entry per namespace. reader-get-identity's A4 may use this store once it lands.

Lead, 2026-12-30: the write-up lives in `docs/results/` (a doc beside `first-read-repeat.py` is an input of every job that runs it, msg-1692). First, before any evidence job: delete the stale `docs/perf/first-read-repeat.md` and point the script's docstring at `docs/results/first-read-repeat.md`.

Lead, 2026-12-30: the publisher cannot open the 5M export because `GenerationWriter` recovers with `ViewLimits` defaults (500,000 records; `generation_writer.cc:120-122`, `paged_layout.cc:33-37`). `GenerationWriter` takes an optional limits value, default unchanged, and that one value sets both `options.limits` and `recovery_limits`' records and bytes; `--publish-into` passes the export's sizes. The probe script's publisher teardown uses `kill`, `wait` and child rusage, not `wait4` after Popen reaped it.

## May land early

None.

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

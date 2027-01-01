# reader-get-identity: detent get matches the pre-reader-core binary on a 2,000-knob identity table, and the core matches ReadView at 5M (reader T5)

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status reader-get-identity`.

## Outcome

`detent get` gives the same stdout and exit status as the last binary before it moved onto the reader core. The comparison covers a fixed 2,000-knob store, every key across the hash, switch and `--default` combinations, and missing and invalid names. The table is committed and replayed on every build. At 5M, the core and `ReadView::try_get` agree on 1M sampled keys.

## Acceptance criteria

- A1 The identity table is recorded once, from the head binary, and agrees with the pre-S7 binary wherever that binary answers. The pre-S7 binary (`Detent:e7f56ae7`, the parent of `Detent:f0306167`) reads a store its own tree's `libdetent_testing` wrote from the committed knob JSON (reader.md T5's inputs: 0/1 and integer defaults, global rollouts, forced and rollout switch overrides, `INT64_MIN` and `INT64_MAX`); each tree writes its own store, as `docs/perf/first-read-gate.sh prepare` does. Every row the pre-S7 binary answers (exit 0) matches the head's row byte for byte; every row it cannot answer is listed with its cause (pre-S7 get asks for a per-namespace entry its own writer never publishes: job 261229-214150-c8ec9e, 6,052 of 12,136 rows). Evidence: a light job with `--ref BASE=e7f56ae7` comparing both records, tagged `--for A1`, and [artifact] `tests/detent_reader/get_identity.tsv` recorded by the head.
- A2 `test_get_identity` replays every row through the landed `detent` binary (`$<TARGET_FILE:detent-reader>`) and matches stdout and exit status byte for byte: the suite check.
- A3 The replay fails when `get` changes. Three `--fails-without` jobs at `refs/mutants/reader-get-identity/`: `--default` printed on `DETENT_UNTRUSTED`, `--hash` ignored, and exit 0 on a missing name.
- A4 At 5M, the core and `ReadView::try_get` return the same value, or both refuse, on 1M keys sampled with seed `0x524541444552` from reader_bench's 5M-shaped corpus (2.5M integer and 2.5M rollout knobs over 64 namespaces; the preserved `5000000-restore-r12` store is gone). Evidence: a light job tagged `--for A4`. It checks correctness, not time.
- A5 [decision] A PLAN.md row closes S7, S8 and S9 as delivered by legacy-h (A3, A4, A18; D148) and leaves T5 as this quest.
- A6 [ci] CI is green at the landed commit.

## Contracts

None.

## Decisions

Lead, 2026-12-29: first step of reader-s7-s9 (S7-S9 delivered by legacy-h, Detent:f0306167; T5 remains). Split plan .scratch/detent/held-quest-splits/plan.md.

Owner decisions this step flags, not decided here:
None. A narrower option: if T5 is judged already covered by the 41 scenario rows run through the CLI, the lead can retire the quest by a decision row.

## May land early

None.

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

# detent-faultlab: Detent's tests onto faultfs and the recorder (faultlab step 7)

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status detent-faultlab`.

## Outcome

Faultlab's step 7 (cpp-libraries `docs/design/faultlab.md:357`; D117, D119) finishes in Detent. The
authority harness and its four tests already run on faultfs (Detent:8a182163, 2026-11-24) and
nothing includes `memory_io.h`. What is left: one power-cut model, built on faultlab's recorder,
serves both `tests/detent_local/test_paged_publication_artifacts.cc` and
`tests/detent_agent/test_agent_store_crash.cc` (each has its own today); and every Detent test target
that links faultlab builds with `FAULTLAB_CHECK_COUNTS=1`, set once where Detent makes faultlab
available (root `CMakeLists.txt`), not per target. The pinned faultlab (faultlab:0b7a0b0) has the
recorder and the switch; no pin moves.

## Acceptance criteria

- A1 Nothing in Detent includes `memory_io.h` or names `MemoryIO` outside docs and the CHANGELOG: a
  grep job (already true at main; the job keeps it).
- A2 One shared power-cut model drives both power-cut tests, and each still fails at its durability
  mutant (--fails-without): jobs.
- A3 Every Detent test target that links faultlab builds with `FAULTLAB_CHECK_COUNTS=1`, from one
  place: a job that builds the faultlab-linked targets and shows the definition in their compile
  commands, and the suites.
- A4 Detent's suite and CI pass: jobs.

## Notes

Starts after pin-wave (2026-11-20): faultlab:a3b71d1's faultfs needs completion past Detent's pin 560c288 (preallocate, map_shared, link), and a consistent move also takes journal and consensus forward, which is pin-wave's job.

Filed 2026-11-19 from the untracked-commitment audit (U3, J8).
- 2026-11-21, msg-194: faultlab:e3fcfe3 (faultlab-journal-oracle) removes faultlab's fetch of journal; the sector test checks recorded MemoryIO states (journal:a412175). Deleting memory_io.h from journal no longer breaks faultlab, so this quest can delete it once pin-wave moves faultlab to e3fcfe3 or later.
- 2026-12-07: unblocked. Its old block (pins moved together at the M2 boundary, D178) no longer holds: pin-wave, multi-voter-idle-wake, dense-power-cut-cycles and journal-drop-memory-io landed, the harness moved to faultfs at Detent:8a182163, and faultlab:0b7a0b0 has the recorder and FAULTLAB_CHECK_COUNTS. Files narrowed to what is left.

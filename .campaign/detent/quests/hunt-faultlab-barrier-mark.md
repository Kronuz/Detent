# hunt-faultlab-barrier-mark: faultfs drop_last_mark never pops another barrier's mark, and barrier's order_pushed is tested

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-faultlab-barrier-mark`.

## Outcome

faultfs's `drop_last_mark` can pop a mark another, concurrent barrier pushed, so a crash model can lose an ordering point it should keep (hunt.md row 25, faultlab-plain-data-barrier durability review N2, N4 at faultlab:1e9cf69), and no test fails if `barrier()` stops calling `order_pushed`. Row 21 in the same seam: faultlab_memory_io_gen (FAULTLAB_REGENERATE_MEMORY_IO=ON) does not compile against faultlab's current IO seam (memory_io_gen.cc:24).

## Acceptance criteria

- A1 A test with two barriers in flight drops one barrier's mark and checks by value that the other's mark and its ordering survive; a `--fails-without` job at main's drop_last_mark fails it.
- A2 A test fails when `barrier()` stops calling `order_pushed`: a `--fails-without` job at that mutant (refs/mutants/hunt-faultlab-barrier-mark/<name>) fails.
- A3 A job configures with FAULTLAB_REGENERATE_MEMORY_IO=ON, builds faultlab_memory_io_gen and regenerates the fixture; the regenerated fixture equals the checked-in one, or the change is committed with sector_test passing on it.
- A4 [artifact] CHANGELOG.md names the drop_last_mark fix.
- A5 The suite check passes at the landed code.

## Contracts

None.

## Decisions

Lead, 2026-12-29: hunt.md rows 25 and 21, one seam. Rows were "after release (D193)": v1.0.0 has shipped.

Lead, 2026-12-30 (converge): ruling: Class: a dropped point leaves the crash model as if it never happened (round 1 F1-F4, round 2 F8-F9). It ends by one oracle, not more instance tests: the suite's drop_oracle becomes the reviewer's extended oracle (ext_oracle in .scratch/detent/review-hunt-faultlab-barrier-mark-r2/), every interleaving of open, stage, push, write, check and drop for up to three points, with points opening after drops, an op after each check and kept points staging a file, compared with the reference that runs only the kept points. Every branch of drop_mark, inode::forget (next_point, the pushed-bytes fallback) and file::stage's lookup has a mutant that this oracle kills, each a fails-without job. The F7 skip is narrowed to exactly F7's condition (F10).; the count resets after a design-lens APPROVE reviewed after it.

## May land early

None.

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

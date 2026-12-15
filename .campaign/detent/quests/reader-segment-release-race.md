# reader-segment-release-race: A reader's segment is never freed while another thread resolves through it

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status reader-segment-release-race`.

## Outcome

A mapped segment of a reader's local generation (`PageTable::State::Segment`, its `VerifiedPages`
and mapping) is destroyed only after every thread that can still resolve through it has finished:
no reader thread reads `VerifiedPages` or the mapping of a segment `release` freed. Main's
linux-tsan `test_reader_core` failure (run 49488791503 at Detent:0522d865, hunt row: TSan write in
`release` via `~VerifiedPages` (`lazy_page_access.cc:68`, `verified_pages.hh:11`) against an atomic
read in `VerifiedPages::test` (`verified_pages.hh:20`) from `PageTable::resolve` under `detent_get`,
`core.cc:835`) is an ordering defect: the fork child freed what the parent's finished lookups
read with nothing ordering those lookups first (the review found the reading thread had exited
before the fork).

## Acceptance criteria

- A1 [manual] The cause is named in the journal with the interleaving (who drops the last holder while
  whom resolves) and every path that can reach `release` or a slot's retirement while a resolve
  holds a raw `Segment*` or a span into its mapping is tabled (site, its guard, the test per
  site); the class is closed, not the instance.
- A2 A deterministic test drives the interleaving (a hook or barrier holds a resolve while the
  generation retires or adopts) and fails without the fix (--fails-without), and
  `test_reader_core` passes 50 of 50 under TSan (macOS Apple clang TSan jobs, which reproduce the
  defect without the fix) and CI's linux-tsan leg is green at the head.
- A3 The suite passes; CI's linux-tsan is green at the head.

## Contracts

None changed: the reader C API (`detent_get`) and the file formats are untouched.

## Decisions

- Lead (2026-12-15): opened from the hunt row because main's CI is red on it (linux-tsan at
  Detent:0522d865); Release milestone.

## May land early

None.

## Tasks

None.

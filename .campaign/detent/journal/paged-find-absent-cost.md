# paged-find-absent-cost: journal

State: waiting on jobs 261201-082404-b37b4b 261201-082406-e5a68e 261201-082409-b4cb81 261201-082412-790763 261201-082414-4abcda 261201-082419-e0fe6d
Quest: .campaign/detent/quests/paged-find-absent-cost.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

A1 profile (job 261201-065335-1792b5, light, 50 single-stepped lookups each, base=main facd3dfc and head
9f011896 identical): random-16 absent, decoded 556 instructions / 13.0 lines / 162 memory ops / 11.0
calls; paged 646 / 24.5 / 233 / 11.2. memcmp (_platform_memcmp) is 216 (decoded) and 204 (paged)
instructions a find over ~11 calls; the paged glue outside memcmp is 442 vs 340 (+102): tail(), the
page lower_bound over Page (wrap_iter, lower_bound.h), string_view compare. Lines: the page search
touches each probe's Page and its name in the index (2 lines a probe), then the offsets index and the
entry. Branch columns of that run were wrong (relative branches re-encoded with fixups gave short
lengths, so every branch counted taken): fixed in table_find_profile.py, with a length_errors check.

Fix (E1, store_table.cc only): every comparison decides on the names' first 8 bytes past the shared
prefix as one big-endian word, memcmp only on a tie; the page search runs over a dense vector of the
pages' last-name words (State::words) and touches names only where words tie.

## Next

Round 2 at Detent:b9cc8985 (word_edges tests, E2 word_of, profiler names mis-sized instructions); jobs:
b37b4b pages test Release; e5a68e pages test ASan (Debug -O1); b4cb81 mutant le and 790763 mutant tie
(`word_edges` only, --for A3 --fails-without, commits refs/mutants/paged-find-absent-cost/{le,tie});
4abcda A1 profile main vs head; e0fe6d A2 exclusive: main, E1 ab885148 (before), head, head A/A.
Superseded at 46b2699a (the test did not compile: vexing parse, fixed in b9cc8985): 5a06de and
mutant 7131fe, e35114 failed at the build; 0f3102, 6e0e21 cancelled; 5d9ce5 skipped.

1. Read them whole; record numbers in docs/perf/first-read-1ms.md.
2. `campaign verify paged-find-absent-cost --for A3`, push, CI (`gh run watch -i 120`), ready for review.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When ready for review: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Messages

msg-1 (lead: test cases for the word compare's edges): done in Detent:b9cc8985,
tests/detent_local/test_table_pages.cc. `shared_prefixes` adds `name + '\0'` keys. New `word_edges`,
on a table without a prefix and one with `namespace/`: every tail of 1-7 bytes over {a,b} (prefixes
of each other both ways), names that differ only past their first 8 bytes (100 `zzzzzzzz` + 3
digits over several pages; `mqqqqqqqq` + 1, 2, 0x80), bytes above 0x7f; keys: each name, its every
prefix, name + `\0`/0x01/a/c/0xff and + 8 `\0`, the last byte and the 8th byte past the prefix
moved by one; and each page's last entry read from its index record, with last + `\0` and + 0x01.
Each key checks find's answer against the listed entry (value) or not listed, marked and unmarked.
Jobs: ASan e5a68e; mutants (little-endian words; no tie fallback) b4cb81, 790763.

## Rulings I made

- E2 (in scope, store_table.cc): `word_of` reads a key of 8+ bytes in place and builds a shorter
  one byte by byte. The E1 profile (741c0f) showed its variable-size copy calling memmove twice a
  find (38 instructions of 428.5 on random-16 absent).
- The test binary runs only the cases named on its command line (none: all), so a mutant job proves
  the new `word_edges` cases alone fail.
- Mutants are commits off the head, kept under refs/mutants/paged-find-absent-cost/ (not branches).

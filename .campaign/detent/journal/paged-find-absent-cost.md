# paged-find-absent-cost: journal

State: ready for review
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

Round 2 code at Detent:b9cc8985 (E2 word_of, word_edges); profiler fix at Detent:07fdadf6. Done:
b37b4b pages test Release (ok, 20,900 mutation cases); e5a68e the same under ASan, Debug -O1 (ok);
mutants b4cb81 (little-endian words: key "b" answers nothing) and 790763 (no tie fallback:
"zzzzzzzz" answers zzzzzzzz001) fail `word_edges`; 4abcda A1 profile main vs b9cc8985.
Pending: e0fe6d A2 exclusive (main, E1 ab885148 as before, head, A/A; waiting on the machine's
light holds, load 34); e29bbc profile rerun with long nops sized (expects length_errors 0).

1. Read e0fe6d whole; write the before/after table in docs/perf/first-read-1ms.md.
2. `campaign verify paged-find-absent-cost --for A3`, push, CI (`gh run watch -i 120`), ready for review.

length_errors (lead's question on 741c0f): the one error a find is `0f 1f 40 00`, a 4-byte
`nopl 0x0(%rax)` padding the inlined lower_bound over page words; llvm-mc re-encodes it as the
3-byte `nopl (%rax)`, so the profiler sized it 3 (4abcda prints it). A nop is no branch and has no
memory operand: no column but length_errors changes. 07fdadf6 sizes long nops by ModRM.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261201-084510-e29bbc (head 07fdadf6, length_errors 0: random-16 absent 374.5 instructions, 18.8 lines, 84.7 memory ops, 1 call); main's 646.3 / 24.5 / 233.4 / 11.2 from 261201-065335-1792b5; superseded: 261201-071945-741c0f (E1), 261201-082414-4abcda (length_errors 1) |
| A2 | 261201-082419-e0fe6d (exclusive, b9cc8985 vs main 0f001263; src identical to the head); E1-only 261201-071959-dd7709; table in docs/perf/first-read-1ms.md |
| A3 | tests 261201-082404-b37b4b (Release), 261201-082406-e5a68e (ASan); mutants 261201-082409-b4cb81, 261201-082412-790763 (fails-without, word_edges); CI run 46716826166 (attempt 2 green; attempt 1's macos-arm64 cancelled with no failed step), Docs run 46716825458 at d3b99caf |

Examined and superseded: 261201-081858-5a06de, -081907-7131fe, -081912-e35114 (failed at the build,
vexing parse at 46b2699a); -081902-0f3102, -081933-6e0e21 cancelled; -081948-5d9ce5 skipped.

## Result

Absent and present `find` on the paged table cost 43-60 ns at the head against main paged's 87-114 ns, 0.27-0.46 (present) and 0.27-0.64 (absent) of main decoded (job 261201-082419-e0fe6d); random-16 absent: 374.5 instructions against 646.3 (261201-084510-e29bbc). Table and mechanism: docs/perf/first-read-1ms.md, section "Absent names".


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

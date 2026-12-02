# paged-find-absent-cost review: correctness

Commit: Detent:2ce79aaa35ef (code identical to Detent:b9cc8985 in src/, include/ and tests/)
Verdict: APPROVE
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261201-082404-b37b4b (pages suite, Release) and 261201-082406-e5a68e (same, ASan Debug -O1), both at
  b9cc8985, whose src/include/tests equal the head's (`git diff --stat b9cc8985 2ce79aaa -- src tests
  include` is empty).
- Mutants 261201-082409-b4cb81 (little-endian words) and 261201-082412-790763 (no tie fallback): both
  fail `word_edges`, which checks values (`got == table.entries[i]`, not counts).
- Not re-run: A2's timing (e0fe6d, rerun 7ca2d0 still running) is not this lens's question.

## What I checked myself

Scripts in `.scratch/detent/review-paged-find-absent-cost-correctness/` (`run.sh MODE`, probe
`probe_word_order.cc`), each a `--fresh` job at 2ce79aaa.

1. Ordering (Q1), by argument and by run. Words compare as memcmp does whenever they differ: the first
   differing byte of the two zero-padded 8-byte prefixes is either two real unsigned bytes (big-endian
   compare is lexicographic) or a real byte against padding, where the padded name ended first and is a
   proper prefix of the other (so it is smaller, and the real byte is nonzero because a real 0x00 equals
   the padding and is no difference). Equal words fall to `string_view::compare`. So a padded short key
   never misorders against a longer name whose next bytes are 0x00: it ties and memcmp decides. Table
   names cannot hold 0x00 (`valid_name`); keys can. The page search returns main's page: pages with a
   smaller word have smaller last names, larger words larger ones, and ties are resolved by the full
   compare over `[low, upper_bound)` (store_table.cc:385).
   Probe 261201-113626-c44666 (Release): 200 random tables (1 to 12,000 names; prefixes none, 1-4,
   5-16, `namespace/` and 200-240 bytes; tails of 1-7, 6-10, 1-20 and up to 255 bytes; alphabets
   {01,a,b}, {01,02,7f,80,81,fe,ff,a} and 01-ff; families equal for 8 bytes past the prefix; chains of
   names that are prefixes of each other), keys = every name, its prefixes, name + 00/01/7f/80/ff/random,
   name + 1-9 zero bytes, name + "\0a", bytes moved by one or zeroed in the last 12, random suffixes with
   zeros, and 2,000 random keys a table; marked and unmarked tables; std::map oracle plus main's
   `StoreTable::find`: 5,676,170 finds (714,245 listed), 0 mismatches.
2. Memory (Q2). Every 8-byte read is in bounds by construction: a key is read in place only at 8+ bytes
   (store_table.cc:47); an index-record name is followed by at least 32 bytes, refused otherwise before
   the words are built (store_table.cc:297, 307); an entry name is followed by its 136 field bytes, and
   only entries `check` admitted are searched. Probe 261201-113632-622b20 (ASan): owned buffers of exact
   size, every key copied into an exact-size heap buffer, 737,838 finds, clean. Both probe jobs also map
   a 4,096-byte table through `PagedTable::map` into a hole followed by a PROT_NONE page (placement
   verified from the returned entry's address); the last name ends 136 bytes before the guard; every
   find answered correctly with no fault.
3. State::words (Q3). `pages_`, `shared_` and `words` are written only in the one constructor
   (store_table.cc:301-307, grep finds no other writer); `PagedTable` has no mutator; a generation swap
   or mutation builds a new `PagedTable`; a refused page read throws from `check` without touching them;
   the defaulted move (store_table.cc:325) carries `state_` with `pages_`. No path can leave them stale.
4. Tests (Q4). Four page-level-only mutants, each passing iff the pages suite, `word_edges` alone and my
   probe all fail: no tie fallback at the page level (261201-113643-fd5485), `upper_bound` for
   `lower_bound` over words (261201-113648-fdea05), words not masked past a short last name
   (261201-113653-d1d7a8), words built without skipping `shared_` (261201-113658-9c235a). All four killed
   by all three; `word_edges` alone fails on each with a wrong answer for a listed key.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| N1 | no | gap | A2 and A3 have no evidence at 2ce79aaa yet (`campaign status`: 7ca2d0 running; suite last run at b9cc8985, code-identical); a landing check for the lead, not a code question. | `campaign brief paged-find-absent-cost` | Let 7ca2d0 finish; `campaign verify --for A3`. |
| N2 | no | nit | The in-bounds guarantee for `word_at` on table names rests on the format (fields after an entry name, 32 bytes after an index name); the comment at store_table.cc:55-56 states it, and the `length + 32` refusal at :297 enforces it before the words are built. Worth keeping in mind if the entry layout ever moves the name last. | store_table.cc:55-57, 297 | None needed. |

## Not run

- Big-endian hosts (the `if constexpr` swap is skipped there; CI has no such platform).
- Crafted (non-encoder) tables beyond what the existing 20,900-case `mutations` test covers.
- Timing and the profile (A1, A2): not this lens.
- Session title: I ran as a subagent, not a titled session.

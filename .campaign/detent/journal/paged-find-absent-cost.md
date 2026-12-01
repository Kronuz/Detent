# paged-find-absent-cost: journal

State: waiting on jobs 261201-072027-8ef3ad 261201-071945-741c0f 261201-071959-dd7709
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

Jobs at ab885148: 8ef3ad test_local_table_pages (light; b7e8e6, its first submit, was cancelled: tagged A2 by a slip,
a test is not A2 evidence), 741c0f A1 profile main vs E1 (light), dd7709 A2 exclusive A/B (after 741c0f).


1. Light job at the E1 head: test_table_pages + profile (base=main): counts and length_errors 0.
2. Exclusive A2: `table_find_ab.sh find` base=main vs head, 10 rounds.
3. Record A1/A2 in docs/perf/first-read-1ms.md.
4. Ask lead: add `name + '\\0'` keys to tests/detent_local/test_table_pages.cc shared_prefixes (outside set).
3. A2 exclusive A/B with A/A across D166 shapes; A3 verify.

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

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

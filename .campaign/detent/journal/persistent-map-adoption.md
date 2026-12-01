# persistent-map-adoption: journal

State: ready for review
Quest: .campaign/detent/quests/persistent-map-adoption.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Final round at da1d9ba0: A6 attributed, A7 written, main merged (campaign files only); A9 and pins queued, native reruns at ready for review, asan/tsan from CI on the pushed branch.

## Next

1. Lead: review (durability lens) once the queued jobs pass; take the two pre-existing test
   races below (outside this quest's files).

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261130-083705-da65b6: grep for the tree body, public-pin fetch check, map tests; full configure. 261125-055718-b49932 failed at configure (job bug, Rulings 6) |
| A2 | [manual] persistent-map:4045cbb, CI run 45624822026: linux x86-64 gcc and clang, linux arm64 gcc, macOS arm64 and x86-64, FreeBSD, ASan+UBSan all green (TSan off by the library's single-executor design); main fast-forwarded to it |
| A3 | pins 261130-103246-65e308 at da1d9ba0 (queued); native reruns at ready for review (passed 261125-063523-9cc50d, 219/219 at 233499bb) |
| A4 | 261125-063523-9cc50d; asan/tsan from CI at the final head. CI 45628872757 (69cb849) failures attributed, both pre-existing (see CI attribution) |
| A5 | 261130-083702-8b9256: baseline a8bf087 vs head, checkpoint 155317 B and exports 8900/83809 B, sha256 equal; full configure. 261125-055647-e5334d failed at configure (Rulings 6) |
| A6 | Attributed to code placement, not the library. 261130-082910-580d15 (exclusive, one binary, 15 rotating rounds of six arms, `.scratch/pm/arms.py`): at 100K/200 B/1024 turns the library's update is -2.46% vs the two identical private controls (paired -3.90%, p=0.66); cb -4.19% (p=0.42), cmp -1.14% (p=0.50). private2, the private code at other addresses, moves -3.50% here and +8.71% at 34 B (paired range -25%..+103%), the size of the earlier +6.90% (261125-055021-ea057c, p=0.025 over 5 cases, so about 0.12 family-wise). Node counts, turns and sums identical across arms. Nothing to fix |
| A7 | [artifact] `docs/EXTRACTION_CHECKLIST.md` EX-4 row: removal, pin, byte identity, cost tables link, A6 attribution |
| A8 | [manual] persistent-map:2685cf8 (erase_range; oracle with erase_range, lower-bound walks, held part-advanced cursors on 16 versions, invariants after every op, exact drain turns, failure injection at every allocation/comparison/copy of set/erase/erase_range), f70aa6b (bench), 4045cbb (implicit default ctor); CI run 45624822026. Inverted-range guard removed: test fails (invariant at line 111), run locally |
| A9 | 261130-103242-50a3ef at da1d9ba0 (rerun of 261125-055028-de0f76, exclusive, 3 rounds, bench at 4045cbb): persistent-map:7817334 `docs/perf/costs.md` (pushed to its main), README links it |

## restart_wake attribution

Pre-existing, not this quest's. test_authority_restart_wake fails when a restart's start reaches
1000 ms. 261130-082925-9f712c (40 runs each at main 00d2a765 and the head, 4 at once): main 27/40
failed, head 25/40 (Fisher p=0.81); restart start median 957 vs 936 ms, p90 1116 vs 1128 ms. The
test's 1000 ms limit sits at the median under 4-way load. It also failed in 8 jobs of other quests
before this branch (loop-idle-waits x7, split-detent x1).

## CI attribution (run 45628872757 at 69cb849)

1. linux-arm64-gcc test_authority_daemon_ready: every assertion passed (its final "readiness waits
   for a leader ... passed" line printed); the exit came from the EXIT trap's `rm -rf`: "cannot
   remove .../daemon-data.history: Directory not empty". The script TERMs the daemonized authority
   without waiting, so it may still write its history while rm runs. The script is unchanged from
   main (`git diff main -- tests/detent_authority/test_daemon_ready.sh` empty): a test race,
   outside this quest's files. Fix for the lead: wait for the daemon's exit before removing.
2. macos-x86_64: the Test step never reported; annotation "The hosted runner lost communication
   with the server". Runner loss, no test result; macOS x86 hangs are
   consensus-macos-x86-loop-kernel-wait's.

## Result

The authority's private AVL is gone; `src/detent_authority/persistent_map.hh` forwards the
three-parameter alias to `persistent_map::PersistentMap` at the public pin persistent-map:4045cbb
(cmake/dependencies.json), keeping the owner-driven queue and default allocation. The library took
`erase_range` (2685cf8) and an implicit default constructor (4045cbb). Checkpoint and two exports
byte-identical (A5). Costs: persistent-map `docs/perf/costs.md` (A9); the short-update outlier is
code placement (A6). EX-4 row in `docs/EXTRACTION_CHECKLIST.md`. Open: the two pre-existing test
races above, and main's hashes link (lead, after relay-mirror lands).

## Rulings I made

1. main's private tree grew `erase_range` (Detent:53abd637) after persistent-map:938d65e, so the
   library takes it (persistent-map:2685cf8). An empty or inverted range returns the same
   version; the private tree corrupted the tree on an inverted range (no caller passes one).
2. persistent-map's `explicit PersistentMap(Compare = {}, Alloc = {})` made `map = {}` (state.cc
   seal maps) fail to compile; the library gets an implicit default constructor (4045cbb) instead
   of editing state.cc, which is outside this quest's files.
3. `erase_range_matches_map` moves from test_namespace_positions.cc to the library's oracle.
4. A5 compares a seeded state's checkpoint and two exports built at the baseline commit (the test
   copied into it) and at the head, by cmp, rather than the 2026-10-28 fixtures, whose format main
   has since changed.
5. A6 builds both trees into one binary (the private header from the baseline commit), so the
   A/A arms run identical code; the 2026-10-28 runs used two binaries.
6. A1 and A5 configure with the native gate's flags (authority, relay and managed agent ON):
   with them OFF, completion is never fetched, so hashes::hashes is never made available
   (src/detent_local/CMakeLists.txt:26-27), yet tests/detent_relay/CMakeLists.txt:73 links
   test_page_window to it unconditionally. main has the same lines (not run there); the
   CMake files are outside this quest's set, so the lead decides whether to guard it.
7. A6 attribution adds one-change arms to the cost bench (Detent:55cd3cd5), built with
   -Wl,-no_deduplicate so private2 keeps its own code: private2 measures code placement alone;
   cb and cmp each revert one library difference on the update path.

- Lead ruling (2026-11-30), re Rulings 6: main's CMake is wrong. test_page_window links hashes::hashes unconditionally, but hashes is fetched only with completion. relay-mirror-idle-wake holds the file, so the lead adds the guard after it lands. Keep the native-configure jobs; do not touch the file.

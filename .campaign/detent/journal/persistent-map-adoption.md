# persistent-map-adoption: journal

State: waiting on jobs 261130-082910-580d15 261130-082925-9f712c 261130-083702-8b9256 261130-083705-da65b6
Quest: .campaign/detent/quests/persistent-map-adoption.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

A6 attribution: one binary, 15 rotating rounds of six arms (private-a, private-b, library, and
one-change arms private2 = the private tree again at other addresses, cb = library control block
made without its allocator, cmp = library comparing with Compare{}), 100K x 200 B and 100K x 34 B
at 1024 turns; analyse with `.scratch/pm/arms.py`.

## Next

1. A6: read 261130-082910-580d15 with `.scratch/pm/arms.py`; attribute (fix in the library) or
   bring the gap with numbers.
2. restart_wake: read 261130-082925-9f712c (40 runs each at main and the head, 2+2 at once).
3. EX-4 row (A7) with the A6 outcome; then `campaign verify --for A1` at that final head
   (native, pins, asan, tsan); push; ready for review. A1 and A5 are scoped by --inputs
   (src, include, tests, cmake), so a docs-only head keeps them.

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261130-083705-da65b6 (queued): grep for the tree body, public-pin fetch check, map tests; full configure. 261125-055718-b49932 failed at configure (job bug, Rulings 6) |
| A2 | [manual] persistent-map:4045cbb, CI run 45624822026: linux x86-64 gcc and clang, linux arm64 gcc, macOS arm64 and x86-64, FreeBSD, ASan+UBSan all green (TSan off by the library's single-executor design); main fast-forwarded to it |
| A3 | 261125-063523-9cc50d (native 219/219 at 233499bb), 261125-055734-d461d7 (pins); rerun at the final head |
| A4 | 261125-063523-9cc50d; asan/tsan from CI at the final head. CI 45628872757 (69cb849): linux-arm64-gcc test_authority_daemon_ready (readiness/cleanup race), macos-x86_64 (log unavailable); not yet attributed |
| A5 | 261130-083702-8b9256 (queued): baseline a8bf087 vs head, cmp of checkpoint.bin, export-0.bin, export-1.bin; full configure. 261125-055647-e5334d failed at configure (Rulings 6) |
| A6 | 261125-055021-ea057c (9 rounds, `.scratch/pm/ab.py`): only 100K/200 B/1024 turns stands out, update +6.90% vs pooled control median (paired +7.18%, range -12.1%..+23.9%; A/A +2.72%), permutation p=0.025 over 5 cases; the same work at 16384 turns +3.29% (p=0.23); 34 B and 1K cases within +-1.5%. Attribution 261130-082910-580d15 (queued, exclusive) |
| A7 | <after A6> |
| A8 | [manual] persistent-map:2685cf8 (erase_range; oracle with erase_range, lower-bound walks, held part-advanced cursors on 16 versions, invariants after every op, exact drain turns, failure injection at every allocation/comparison/copy of set/erase/erase_range), f70aa6b (bench), 4045cbb (implicit default ctor); CI run 45624822026. Inverted-range guard removed: test fails (invariant at line 111), run locally |
| A9 | 261125-055028-de0f76 (exclusive, 3 rounds, bench at 4045cbb): persistent-map:7817334 `docs/perf/costs.md` (pushed to its main), README links it |

## restart_wake attribution

test_authority_restart_wake fails when a restart's start reaches 1000 ms (native 055733-bfba29:
round 2 took 1184 ms, under ctest -j4). It failed in 8 earlier jobs of other quests before this
quest branched (loop-idle-waits x7, split-detent x1, 2026-11-20..24) and passed in native
063523-9cc50d at this quest's 233499bb: pre-existing on that evidence. 261130-082925-9f712c
gives the rate at main and the head under the same load.

## Result

<When ready for review: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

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

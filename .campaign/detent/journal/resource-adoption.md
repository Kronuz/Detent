# resource-adoption: journal

State: waiting on jobs 261130-185515-fe6450 261130-185519-0e359b 261130-185521-441267 261130-185523-5de6b3 261130-185529-e8fcb3 261130-185531-3e1b1c (final head ff814541)
Quest: .campaign/detent/quests/resource-adoption.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Restart per D162 on `quest/detent/resource-adoption` (worktree added by hand; state.json records no
branch, so every job passes `--commit`). Code head: Detent:7fb1663e (review round 1 fixes over the
merge of main 553d5b90).

Decision 3 (D162, as written): not taken; the template bodies stay. Exclusive halves at
allocators:1567b18 against allocators:73baa46: 261130-082035-e00abc "AB FAIL: 2 of 29" (admit+release
root 1.0854 against A/A noise 0.0291; allocate_shared int 1.0471 against 0.0114) and
261130-082037-55c841 "AB FAIL: 1 of 9", the drain row only (below its own A/A resolution; lead ruling
below). Table: `docs/perf/resource-adoption.md`.

Review round 1 (correctness CHANGES at Detent:4b6dca63, `.campaign/detent/reviews/resource-adoption-correctness.md`):
- R1 fixed: allocators:51da477 makes `ReservationBook::recount` assign the census before it raises,
  main's `DiskLedger::observe` order (status doc Ruling 3). Class: every DiskLedger transition that
  takes a census, `observe` and `settle(permit, census)`, both through `recount`; `initialize` takes the
  census at construction and cannot overflow (the book holds no reservation), `reserve` refuses before
  mutating, as main. Tests: allocators `test/resources.cc` (used is the census, peak unchanged, the next
  reservation refused); the reviewer's differential exercises observe and settle. Confirming jobs:
  261130-115642-29e0f5 (allocators ctest at 51da477), 261130-115657-9bed8c (that test at 73baa46,
  fails-without), 261130-115634-543eda (reviewer probe at the fix over 51da477),
  261130-115638-bc34a5 (the probe at 4b6dca63 over 73baa46, fails-without).
- R2 in progress: second cascade at allocators:51da477: completion:834bbbd -> faultlab:0b7a0b0 ->
  journal:e860d7b -> consensus:00207af, quest branches pushed, CI runs 46500245810 (allocators),
  46500251143, 46500258807, 46500266461, 46500272234 queued. Detent pins them (Detent:db8eebae);
  check_pins 0 mismatches. Mains are not pushed yet: each fast-forwards once its run is green.
- R3: interim A7 table (Detent:c38ce077) and A13/A14 tables (Detent:964750c7, from 2ea935) in the perf
  doc; both are refilled from the final-head runs 261130-134428-134b7b and 261130-134431-65b2ea
  (Ruling 4, priority 1, queued at Detent:7fb1663e before journal and consensus CI ended, since
  neither failure can move a pin; cancel them if a pin moves). 2ea935 finished, nothing to cancel.
  Losing cases for the lead: account construction 1.44 to 62.95 ns (the shared state is one heap
  allocation; A/A 1.05), root admission +10.7 ns, depth-eight +12.5 ns, single-page arena +30.6 ns,
  one extra block and 48 B per account. Ack timing and retirement unchanged.

Round 1 follow-up (lead msg, 2026-11-30):
- R1 probe 261130-115634-543eda exit 1 is the reviewer script, not a divergence: its log reads "DISK
  classes+stats identical"; the 1,108 message-only lines are registry-vs-admission pressure (both
  DiskPressure; status Ruling 1, review N6) and one logic_error message; `set -o pipefail` then exits 1
  on `diff | grep | ... | sed`, the message histogram, before the end. A copy that guards those
  pipelines and adds a 20-run "facade gone" histogram per arm (`.scratch/resource-adoption-mutants/r1-probe.sh`):
  261130-134406-ad3428 at the fix, 261130-134412-b08381 at 4b6dca63 (fails-without). Its trace also
  showed "facade gone" at root 640/child 352 on the branch where 4b6dca63's run read 288/0: the
  retirement worker drops its domain reference on its own pass, so that line is timing; allocators'
  retirement.cc is unchanged from 73baa46 to 51da477, and "after shutdown" and "final" agree.
- Native 261130-115529-49f5ed: 217 of 218; test_authority_history_ranges "timed out: a history file
  several times the reply bound", the same line 13 times at main 00d2a765 (261130-103503-4a2a16);
  authority-test-reliability A4 owns it. Not fixed here.
- journal CI 46500266461: only macos-arm64, cancelled after 1 h 21 min with no steps and no runner (no
  runner came, as allocators' 45622927366 before); rerun. consensus CI 46500272234: linux-x86_64-gcc
  `consensus_transport_groups_fetch-alongside-leader-sync` aborted in 0.32 s, "create journal file: No
  such file or directory". Cause on consensus main: fetch-alongside-consensus and -leader-sync both use
  `Cluster("fetch-alongside")`, one directory `groups-fetch-alongside`, and ctest -j ran them together;
  #149 finished (its destructor `remove_all`s the root) 0.05 s after #150 started. Registered by
  consensus:80540ca (main deb12f7), not by the pin bump; consensus main's own runs at deb12f7 failed 2 of
  3 (45650726768, 45662192244). Rerun; the fix belongs to consensus (a quest for the lead).
- Mains pushed (fast-forward): allocators:51da477, completion:834bbbd, faultlab:0b7a0b0 (CI green).
- A1 requeued: 261130-134415-260fba passed.
- R1 confirmed: 261130-134406-ad3428 exit 0, "DISK classes+stats identical", both traces CONSERVED,
  and "facade gone" root 288/child 0 in 20 of 20 runs of each arm (the 640/352 line was one timing
  outlier). Fails-without 261130-134412-b08381 at 4b6dca63: "DISK classes+stats differ: 17992 lines", exit 1.
- journal CI rerun green (macos-arm64 got a runner); journal main pushed (journal:e860d7b). consensus
  rerun 46500272234 green; consensus main pushed (consensus:00207af). Every pinned library's main now
  equals Detent's pin.
- Lead rulings (2026-11-30): the early final-head A7/A13/A14 queueing stands (requeue only if a pin
  moves); the consensus directory clash is fixed by consensus:56cdb5d on
  consensus-macos-x86-loop-kernel-wait, not here; the four losing cost rows go to the follow-up quest
  resource-admission-cost (Detent:cdec781f), named in the perf doc (Detent:940dcffd).
- Detent CI at 21a06afc (run 46502850472): `ci:linux-asan-ubsan` and `ci:linux-tsan` green, every
  job green but macos-x86_64 still running; docs run green. Local journal and doc commits are not
  pushed so they do not cancel it.
- N2 fixed (drain paragraph states the ruling); N4 fixed (Detent:7fb1663e: bytes fails on a part main
  does not repeat); N5 recorded in the EX-1 row; N3 footprint goes in A13's table; N1, N6 need nothing.

Mutants (local only): Detent `mutant/detent/resource-adoption-settle` (Detent:0e695537, on the head);
allocators `mutant/detent/resource-adoption-two-load` (allocators:4f1f2f1).

## Next

1. Final head Detent:ff814541 (merge of main 847c0b30: persistent-map adoption EX-4 and the authority
   test fixes; clean, check_pins 32 libraries, 0 mismatches). Main touched quest files
   (`cmake/dependencies.json`, `docs/EXTRACTION_CHECKLIST.md`), so every criterion is requeued there:
   native 261130-185515-fe6450, pins 261130-185516-2293a0, A1 261130-185517-de92b0, A5
   261130-185519-0e359b, A12 261130-185521-441267, A6 261130-185523-5de6b3, settle mutant
   261130-185525-cefb82 (Detent:3b71d832, fails-without), R1 probe 261130-185527-ed6b4c, A7
   261130-185529-e8fcb3 and A13/A14 261130-185531-3e1b1c (exclusive, --force, priority 1,
   thermal-gated: agent-campaign:e2de589, pmset 100). A 124 exit ran throttled: rerun, not counted.
   Done at the final head: pins 2293a0 (0), A1 de92b0 (0), settle mutant cefb82 (exit 8, killed), R1
   probe ed6b4c (0). Pending: native, A5, A12, A6, A7 (running), A13/A14.
2. When A7 and A13/A14 end: replace the perf doc's interim A7 and A13/A14 tables from them; then
   "ready for review".

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261130-185517-de92b0 (final head); 261130-103610-274ce2 (same grep at main 5725e42d, fails-without) |
| A2 | pins gate 261130-185516-2293a0 |
| A3 [manual] | allocators run 46500245810 at allocators:51da477 (green) |
| A4 | native gate 261130-185515-fe6450 at the final head (49f5ed at 7fb1663e: 217 of 218, history_ranges pre-existing); CI at ff814541: `ci:linux-asan-ubsan`, `ci:linux-tsan` at the pushed head |
| A5, A14 bytes | 261130-185519-0e359b (final head; cad699 passed at 7fb1663e) |
| A6 | 261130-185523-5de6b3 (disk ledger, retirement, storage, pmr tests, 20 repeats); 261130-185525-cefb82 (settle mutant, fails-without); allocators 261130-115642-29e0f5 (ctest, retirement 20 repeats) and 261130-103701-a00117 (two-load mutant, fails-without); R1: 261130-185527-ed6b4c (final head), 261130-134406-ad3428 (passed at 7fb1663e), 261130-134412-b08381 (fails-without, exit 1), 261130-115657-9bed8c (fails-without) |
| A7 | 261130-185529-e8fcb3 (final head, thermal-gated); 261130-134428-134b7b passed throttled, not counted |
| A8 [artifact] | `docs/perf/resource-adoption.md` (D162, A7, A13/A14 tables) |
| A9 [manual] | test file gone on main (Ruling 2); the race's fix is allocators:6850f04, fails-without 261130-103701-a00117 |
| A10 [artifact] | `docs/EXTRACTION_CHECKLIST.md` EX-1 row |
| A12 | 261130-185521-441267 (final head; 6b85cf passed at 7fb1663e) |
| A13, A14 timing | 261130-185531-3e1b1c (final head, thermal-gated); 261130-134431-65b2ea throttled and 261130-103624-2ea935 interim, not counted |
| D162 | 261130-082035-e00abc, 261130-082037-55c841 (exclusive A/B halves) |

## Result

## Rulings I made

0. Worktree: added by hand at `../Detent-wt/detent/resource-adoption` because state.json had no
   branch and `campaign start` refuses an active quest; the lead accepted it and reports the tool
   gap. A job submitted without `--commit` ran at the home's main (261125-051912-c12324, cancelled).

1. Merge strategy: main's code wins every conflict; the 2026-11-02 adoption is redone on main's
   code, not replayed (D162 "restart from current main").
2. A9: main deleted the paged segment collector and `test_paged_segment_collection.cc`
   (Detent:44e8d0c9, "Wire DiskStore through the agent store, delete the old layout"), so variant
   13's test and the fix Detent:febdef6 have no file to apply to. The tests left on main that admit
   `limit - used` hold the ticket only across one expected refusal or one operation that charges
   nothing (`test_paged_disk_store.cc` scenarios 7 and the recovery confirm), never across a retry
   that needs freed headroom, so the race's shape does not recur.

- Lead ruling (2026-11-30), Blocked on 1: the drain row does not decide D162. The two allocators rows already send it to "otherwise", so the outcome is the same either way. The row stays in docs/perf/resource-adoption.md, marked as below its own A/A resolution (median 0.62, noise 0.46). Scaling the drain to more owners is a follow-up, not this quest.
3. R1 fix in allocators, not in Detent: `DiskLedger` cannot set `used` past `ReservationBook`, and
   `recount` is new in this quest (allocators:6850f04, not on allocators main), so no other consumer
   sees the order change. It costs a second cascade.
4. Lead ruling (2026-11-30), replaces my Ruling 4: landing checks evidence at the landed code, so A7
   and A13/A14 must name jobs at the final head; 4b6dca63 does not count. Not rerun now: 2ea935 runs to
   its end for the doc table. Once every library's CI is green and the pins are final, A7 and
   A13/A14 are queued once, exclusive, at that head, and the doc is filled from those runs; 2ea935 is
   cancelled only if it is still queued then.

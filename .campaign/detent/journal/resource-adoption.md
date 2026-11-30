# resource-adoption: journal

State: waiting on jobs 261130-103624-2ea935 and library CI runs 46500245810 46500251143 46500258807 46500266461 46500272234 (then the final-head A7 and A13/A14, Ruling 4)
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
- R3: interim A7 table in the perf doc (Detent:c38ce077) and A13/A14 from 261130-103624-2ea935; both are refilled from the final-head runs (Ruling 4).
- N2 fixed (drain paragraph states the ruling); N4 fixed (Detent:7fb1663e: bytes fails on a part main
  does not repeat); N5 recorded in the EX-1 row; N3 footprint goes in A13's table; N1, N6 need nothing.

Mutants (local only): Detent `mutant/detent/resource-adoption-settle` (Detent:0e695537, on the head);
allocators `mutant/detent/resource-adoption-two-load` (allocators:4f1f2f1).

## Next

0. When 261130-103624-2ea935 ends (exclusive, queued behind light holds after one 420 s wait): add the
   A13/A14 table and N3's footprint (PagedStorage 72 to 80 B, OwnedBuffer 120 to 128 B, a charge 16 to
   24 B, an account two heap blocks) to the perf doc, commit (docs only), push once Detent's CI run at
   the pushed head has ended, set "ready for review".
1. Push each library main (allocators, completion, faultlab, journal, consensus) once its quest-branch
   run above is green; the pins stay on exactly those revisions (Detent re-pins only if a main differs).
2. At that final head: queue A7 (`first-read`) and A13/A14 (`costs`) once, exclusive (Ruling 4); fill
   the perf doc's A7 and A13/A14 tables from them; rerun what the head change invalidates.
3. A9 [manual], A3/A11 [manual]: the lead names the hosted runs (allocators 46500245810; Detent CI at
   the pushed head).

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261130-115553-1872aa (grep at the head, after native); 261130-103610-274ce2 (same grep at main 5725e42d, fails-without) |
| A2 | pins gate 261130-115530-cf70bb |
| A3 [manual] | allocators run 46500245810 at allocators:51da477 (queued) |
| A4 | native gate 261130-115529-49f5ed; `ci:linux-asan-ubsan`, `ci:linux-tsan` at the pushed head |
| A5, A14 bytes | 261130-115556-cad699 (`bytes`, every part must repeat on main) |
| A6 | 261130-115604-8d36c8 (disk ledger, retirement, storage, pmr tests, 20 repeats); 261130-115608-645ad3 (settle mutant, fails-without); allocators 261130-115642-29e0f5 (ctest, retirement 20 repeats) and 261130-103701-a00117 (two-load mutant, fails-without); R1: 261130-115634-543eda, 261130-115638-bc34a5, 261130-115657-9bed8c |
| A7 | pending: one exclusive `first-read` at the final head (Ruling 4); 261130-103622-f7694b at 4b6dca63 is not landing evidence |
| A8 [artifact] | `docs/perf/resource-adoption.md` (D162, A7, A13/A14 tables) |
| A9 [manual] | test file gone on main (Ruling 2); the race's fix is allocators:6850f04, fails-without 261130-103701-a00117 |
| A10 [artifact] | `docs/EXTRACTION_CHECKLIST.md` EX-1 row |
| A12 | 261130-115600-6b85cf (`targets`) |
| A13, A14 timing | pending: one exclusive `costs` at the final head (Ruling 4); 261130-103624-2ea935 at 4b6dca63 feeds the interim table |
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

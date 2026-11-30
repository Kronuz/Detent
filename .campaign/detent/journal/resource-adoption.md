# resource-adoption: journal

State: ready for review
Quest: .campaign/detent/quests/resource-adoption.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Restart per D162 on `quest/detent/resource-adoption` (worktree added by hand; state.json records no
branch, so every job passes `--commit`). Head code: Detent:4b6dca63 (merge of main 553d5b90, campaign
files only, onto the pins Detent:d650f2b0 and the D162 record Detent:32d46936).

Decision 3 (D162, as written): not taken. Exclusive halves at allocators:1567b18 against
allocators:73baa46: allocators' benches 261130-082035-e00abc "AB FAIL: 2 of 29" (admit+release root
1.0854 against A/A noise 0.0291; allocate_shared int 1.0471 against 0.0114); Detent's
261130-082037-55c841 "AB FAIL: 1 of 9", only the drain row (0.136 against 0.115 ns, A/A median 0.62,
noise 0.46). The template bodies stay; allocators' head is allocators:73baa46. Table and the drain
row's A/A: `docs/perf/resource-adoption.md`. The drain row is for the lead (Blocked on 1).

allocators CI: run 45622927366's macos-arm64 job rerun 2026-11-30 18:31 (it had been cancelled with no
runner); every other job green at allocators:73baa46.

Cascade (once, lead ruling 2): completion:7df657d (allocators 73baa46) -> faultlab:15f3cfa
(completion) -> journal:a9c2dc4 (completion, allocators, faultlab) -> consensus:8b7f6ab (completion,
journal, faultlab; on consensus main deb12f7). Quest branches pushed; mains not pushed (each fast-
forwards once its CI is green; the lead or the next session pushes them). Detent pins all five
(Detent:d650f2b0); local `tools/check_pins.py`: 31 libraries, 43 shared declarations, 0 mismatches.

Mutants: Detent `mutant/detent/resource-adoption-settle` (Detent:236f5e3a, 3ed99815 rebuilt on the
head); allocators `mutant/detent/resource-adoption-two-load` (allocators:4f1f2f1, the step decides
pending from fresh loads after `worker_admitted`). Both local only.

## Next

1. When the jobs end: fill the A7, A13 and A14 tables in `docs/perf/resource-adoption.md` from
   261130-103622-f7694b and 261130-103624-2ea935 (A8), and the Evidence rows below.
2. Push the four library mains once their quest-branch CI is green; name allocators' run for A3/A11.
3. A9 [manual]: the lead names the hosted macos-arm64 runs (allocators run 45622927366's rerun;
   Detent CI at the pushed head).

## Blocked on

1. The drain row (lead's call, D162 unchanged): `retirement drain per owner` measures about 0.1 ns per
   owner, a few timer ticks per run; its own A/A median is 0.62 with noise 0.46, and B's median time is
   lower than A's while the per-round ratio median is 1.48. The rule's verdict for that row carries no
   information. It does not change Decision 3 (the two allocators rows decide it). Options: (a) keep
   the row as is; (b) count it only when A's time is above a floor (say 10 ns per row) or scale the
   drain to more owners so it measures microseconds. Recommendation: (b), scaling the drain, in
   `benchmarks/resource_retirement_bench.cc` for the next A/B. Not dropped; it stays in the table.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261130-103608-96bb6b (grep at the head, after native); 261130-103610-274ce2 (same grep at main 5725e42d, fails-without) |
| A2 | pins gate 261130-103559-440777 |
| A3 [manual] | allocators run 45622927366 at allocators:73baa46 (macos-arm64 rerun queued) |
| A4 | native gate 261130-103558-794e31; `ci:linux-asan-ubsan`, `ci:linux-tsan` at the pushed head |
| A5, A14 bytes | 261130-103619-ac28a7 (`resource_qualification.sh bytes`, BASELINE main 5725e42d) |
| A6 | 261130-103635-720e16 (disk ledger, retirement, storage, pmr tests, 20 repeats); 261130-103649-136ad9 (settle mutant, fails-without); allocators 261130-103659-1ff671 (allocators_retirement at 73baa46, 20 repeats) and 261130-103701-a00117 (two-load mutant, fails-without) |
| A7 | 261130-103622-f7694b (`first-read`, exclusive) |
| A8 [artifact] | `docs/perf/resource-adoption.md` (D162 table; costs tables from A7/A13 jobs) |
| A9 [manual] | test file gone on main (Ruling 2); the race's fix is allocators:6850f04, fails-without 261130-103701-a00117 |
| A10 [artifact] | `docs/EXTRACTION_CHECKLIST.md` EX-1 row |
| A12 | 261130-103621-46f2f7 (`targets`) |
| A13, A14 timing | 261130-103624-2ea935 (`costs`, exclusive) |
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

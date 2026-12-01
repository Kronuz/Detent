# resource-adoption review: correctness

Commit: Detent:4b6dca6398a4c8552c071b9cb583a51a9bc6dc27 (code; Detent:9f66079f and 8e4ffe1c touch only the checklist row and the journal), allocators:73baa46
Verdict: CHANGES
Date: 2026-11-30

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261130-103559-440777: `check_pins` at the head, 31 libraries, 43 shared declarations, 0 mismatches.
- 261130-103610-274ce2: A1 grep fails at main (fails-without).
- 261130-103622-f7694b: A7 PASS. All four cells are inside the A/A band; the 1-namespace cells keep p99 under 1 ms in both arms (see N1).
- 261130-103649-136ad9: the `DiskLedger::settle` mutant is killed (`test_local_disk_ledger` fails).
- 261130-103659-1ff671: `allocators_retirement` passes 20 repeats at 73baa46. 261130-103701-a00117: the two-load step loses the rollback wakeup (fails-without).
- 261130-082035-e00abc and 261130-082037-55c841 (D162 A/B): every number in `docs/perf/resource-adoption.md` matches the logs, and the rule `B/A - 1 > max|A'/A - 1|` is the one `resource_ab.sh` applies.
- Library CI from the GitHub check runs: allocators:73baa46 is green except macos-arm64 (queued); completion:7df657d is green except linux-arm64-gcc (queued); faultlab:15f3cfa is all green; journal:a9c2dc4 and consensus:8b7f6ab are mostly queued.

## What I checked myself

Scripts are in `.scratch/detent/review-resource-adoption-correctness/`. `run.sh` takes BASELINE and ALLOCATORS; `mutant.sh` takes `retire-leak` or `pmr-leak`.

- Static: allocators' `retirement.cc` at 73baa46 is byte-identical to Detent's deleted `retirement.cc` once names are normalized; only the include line differs. Retirement drain order, handoffs and the shutdown path are therefore unchanged. The ByteAccount/ByteCharge, PagedStorage, charged allocator, PMR resource and OwnedBuffer bodies are Detent's, with one change: a charge and a PagedStorage share the account state instead of pointing at a ledger that must outlive them. The `DiskLedger` arithmetic is ReservationBook's.
- 261130-104531-f13bd8 (ASan+UBSan, main vs branch, same scenario). The conservation trace covers parent refusal, child refusal, admit overflow, allocator count overflow, PMR overflow and bad alignment, upstream allocation failure in the allocator, paged storage and PMR, constructor failure, paged capacity limit, dispose-then-allocate, OwnedBuffer, cross-owner release, absorb (same and foreign account), weak shared control, and retirement: a failed node constructor, owner pressure, closed admission, stepped and retry-later owners, a pinned copy, drain, and shutdown with a live owner. Both arms show identical outcomes and used/peak on every line and end CONSERVED. The only differences are `sizeof` and one OwnedBuffer charge (N3). The DiskLedger differential (2000 seeds x 200 ops) diverges in 297 seeds, every one starting at an `overflow_error` (R1). Its exit 141 was a `| head` SIGPIPE in my script, since fixed; the divergence is real.
- 261130-104615-e57f03 (retirement destroy leaks its charge) and 261130-104619-1eba2c (PMR dispose leaks its charge): both mutants are killed, so allocators' final conservation checks are real, not tautological. Detent's `test_memory_resource` also checks the account against an independent upstream byte count (`live_bytes`).
- Cascade: each new pin descends from Detent's old pin and from that library's origin/main (fast-forward). Each library declares allocators 73baa46, completion 7df657d, faultlab 15f3cfa and journal a9c2dc4 consistently.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| R1 | yes | defect | `DiskLedger::observe`/`settle` with a census whose sum with `reserved` overflows: main raised `overflow_error` after assigning `used = census` (peak not raised), so later reservations were refused against the new census. The branch (`ReservationBook::recount`) raises before assigning, keeps the old `used`, and later admits reservations against the stale census (seed 6: main refuses at turn 38, branch admits). This is a failure-behavior change the Outcome rules out, and it is undocumented and untested. | 261130-104531-f13bd8 (`disk-*.txt`, 297 of 2000 seeds, all rooted at op 5-8 overflow); include/detent_local/disk_ledger.hh:96 | Option (a), recommended: keep the atomic recount, record it as Ruling 3 in `docs/status/resource-adoption.md`, and add a `test_disk_ledger` case: an overflowing census leaves `used` unchanged and a following reservation is refused or handled explicitly. Option (b): restore main's order. Either way the test must fail at the other behavior. |
| R2 | yes | gap | Q4 is not settled. CI for journal:a9c2dc4 and consensus:8b7f6ab is mostly queued, allocators:73baa46 macos-arm64 and completion:7df657d linux-arm64-gcc are queued, and Detent CI (asan/tsan, A4) is queued. allocators:73baa46 and the other four pins sit on quest branches, not on main. | GitHub check runs, 2026-11-30 | Land when every pinned library's CI is green, then fast-forward each main; the lead names the runs for A3/A11. |
| R3 | yes | gap | At this commit, A8/A10 point at tables that do not exist: the EX-1 row says first reads, costs and acknowledgment timing are in `docs/perf/resource-adoption.md`, but the A7/A13/A14 tables are not there. The native, A1, bytes, targets, costs and A6 Detent jobs had not finished when I wrote this. | docs/EXTRACTION_CHECKLIST.md EX-1; jobs 794e31, 96bb6b, ac28a7, 46f2f7, 2ea935, 720e16 | Fill the tables from f7694b and 2ea935; the gates must pass. |
| N1 | no | gap | A7's second clause, sub-millisecond first reads, fails in both arms for 1000 namespaces: core median 1.19 ms main against 1.24 ms branch, 0 of 1200 under 1 ms in either; phases 26 against 7 under 1 ms. The gap is on main too, so this quest did not introduce it. The script never checks the clause. | 261130-103622-f7694b | Lead's call: state the target's scope (1 namespace) or carry it as a known miss. |
| N2 | no | nit | The perf doc's drain paragraph still ends "whether D162 should count it is the lead's call"; the lead has ruled. | docs/perf/resource-adoption.md | Replace with the ruling: the row does not decide D162 and is below its own A/A resolution. |
| N3 | no | gap | Footprint moved: `sizeof(PagedStorage)` 72 to 80 and `OwnedBuffer` 120 to 128, so each owned buffer admits 8 B more (1256 to 1264). An account is now two uncharged heap blocks (the 16 B handle and the shared state), and a charge grew from 16 to 24 B; page and allocator headers are unchanged (48 and 32). Admitted heap stays apart from RSS, mappings and allocator overhead. | 261130-104531-f13bd8 SIZE line | Record it in A13's table. |
| N4 | no | gap | `resource_qualification.sh bytes` passes any part whose main arm is not repeatable (`same or not stable`), so A5 needs each part's `main_repeatable: true` in its log. | benchmarks/resource_qualification.sh (bytes) | Read ac28a7's lines; fail on a non-repeatable part. |
| N5 | no | nit | The consensus pin brings 22 unrelated commits into Detent (72cc58d to deb12f7), including b6a604a, which changes driver behavior: recover refuses a log that retains no accepted boundary. The native suite and CI are its only evidence. | consensus log | Name it in the EX-1 row or the journal. |
| N6 | no | nit | `reserve` now checks serial exhaustion before the fit, so at serial 2^64-1 with no fit the error is `overflow_error` instead of DiskPressure. | disk_ledger.hh:85-90 | None needed. |

## Not run

The native suite, A1 at the head, bytes (A5/A14), targets (A12), costs (A13/A14) and Detent's A6 tests were still queued, and I did not reuse their results. I ran no sanitizer gates on Detent (they are CI's) and no hosted macos-arm64 runs (A9). Of A9's ruling 2 I only spot-checked other `limit - used` tests: they hold pressure across expected refusals or compute headroom from current usage. I did not measure performance. This session is a subagent, not titled `detent · reviewer resource-adoption correctness`.
